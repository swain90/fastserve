# FastServe Architecture

## Overview

FastServe implements a simplified HTTP/1.1 server with a focus on correctness, performance, and clean code architecture. This document describes the system design and implementation details.

## System Architecture

### Layered Design

```
┌─────────────────────────────────────────┐
│      Client (Browser, curl, etc)       │
└────────────────┬────────────────────────┘
                 │
                 │ HTTP/1.1 over TCP
                 │
┌────────────────▼────────────────────────┐
│         Network Layer (Server)          │
│  • Socket management                    │
│  • Non-blocking I/O                     │
│  • Event loop (select)                  │
│  • Connection lifecycle                 │
└────────────────┬────────────────────────┘
                 │
┌────────────────▼────────────────────────┐
│     Protocol Layer (HttpParser)         │
│  • Parse HTTP requests                  │
│  • Validate headers                     │
│  • Handle partial requests              │
│  • Extract method, URI, body            │
└────────────────┬────────────────────────┘
                 │
┌────────────────▼────────────────────────┐
│   Application Layer (FileHandler)       │
│  • Route requests                       │
│  • Serve static files                   │
│  • Generate responses                   │
│  • MIME type detection                  │
└────────────────┬────────────────────────┘
                 │
┌────────────────▼────────────────────────┐
│         Filesystem Layer                │
│  • Read files                           │
│  • Directory traversal                  │
│  • Path validation                      │
└─────────────────────────────────────────┘
```

## Core Components

### 1. Server (Network Layer)

**Purpose**: Manage TCP connections and event loop.

**Key Features**:
- Non-blocking socket I/O
- `select()` for I/O multiplexing
- Connection pool management
- Configurable port and root directory

**Event Loop Flow**:
```
1. Setup listening socket (bind + listen)
2. Set non-blocking mode
3. Loop:
   a. Build fd_set for select()
   b. Wait for activity (with timeout)
   c. Accept new connections
   d. Read from ready sockets
   e. Write to sockets with pending data
   f. Clean up closed connections
```

**Design Decisions**:
- Single-threaded for Phase 1 (easier debugging)
- Will scale to multi-threaded in Phase 4
- `select()` for portability (works on macOS and Linux)

### 2. Connection (Session Management)

**Purpose**: Represent individual client connections with state.

**State Management**:
```cpp
class Connection {
    int socket_fd_;              // Socket descriptor
    HttpParser parser_;          // Stateful parser
    string read_buffer_;         // Accumulates incoming data
    string write_buffer_;        // Queues responses
    bool should_close_;          // Close after response?
    bool keep_alive_;            // HTTP keep-alive enabled?
};
```

**Lifecycle**:
1. Accept connection → Create Connection object
2. Read data → Buffer in `read_buffer_`
3. Parse complete → Process request
4. Generate response → Queue in `write_buffer_`
5. Write response → Send to client
6. Keep-alive? → Reset parser, continue
7. Otherwise → Mark for cleanup

### 3. HttpParser (Protocol Layer)

**Purpose**: Parse HTTP/1.1 requests incrementally.

**State Machine**:
```
REQUEST_LINE → Parse "GET /path HTTP/1.1"
     ↓
HEADERS → Parse "Host: example.com\r\n..."
     ↓
BODY → Read Content-Length bytes (if present)
     ↓
COMPLETE → Request ready for processing
```

**Incremental Parsing**:
- Handles partial data gracefully
- Returns `false` when more data needed
- Returns `true` when request complete or error
- No blocking - integrates with event loop

**Example Flow**:
```cpp
parser.parse("GET / HTTP/1.1\r\n");  // false (incomplete)
parser.parse("Host: localhost\r\n");  // false (incomplete)
parser.parse("\r\n");                 // true (complete!)
```

### 4. HttpRequest & HttpResponse (Data Types)

**HttpRequest Structure**:
```cpp
struct HttpRequest {
    HttpMethod method;                        // GET, POST, etc
    string uri;                               // Full URI
    string path;                              // Path component
    string query;                             // Query string
    HttpVersion version;                      // HTTP/1.0, 1.1
    unordered_map<string, string> headers;    // Headers (lowercase keys)
    string body;                              // Request body
};
```

**HttpResponse Structure**:
```cpp
struct HttpResponse {
    HttpStatus status;                        // 200, 404, etc
    HttpVersion version;                      // HTTP/1.1
    unordered_map<string, string> headers;    // Response headers
    vector<char> body;                        // Binary-safe body
};
```

**Why `vector<char>` for body?**
- Binary-safe (can serve images, PDFs)
- Efficient memory management
- STL compatibility

### 5. FileHandler (Application Logic)

**Purpose**: Serve static files from filesystem.

**Request Handling Flow**:
```
1. Validate method (GET or HEAD only)
2. Check path safety (no ".." traversal)
3. Get full filesystem path
4. Check if file/directory exists
5. If directory:
   - Try to serve index.html
   - Otherwise generate directory listing
6. If file:
   - Read file contents
   - Detect MIME type
   - Create response
7. For HEAD requests, remove body
```

**Path Safety**:
```cpp
bool is_safe_path(const string& path) {
    // Reject paths with ".."
    if (path.find("..") != string::npos) return false;
    // Must start with "/"
    if (path.empty() || path[0] != '/') return false;
    return true;
}
```

**MIME Type Detection**:
```cpp
get_content_type("/path/file.html") → "text/html"
get_content_type("/path/image.png") → "image/png"
get_content_type("/path/data.json") → "application/json"
```

## Request Flow (Complete Example)

### Example: `GET /index.html HTTP/1.1`

```
1. Client connects on port 8080
   └─> Server::accept_connection()
       └─> Create Connection object
       └─> Add to connections_ map

2. Client sends data
   └─> Server detects readable socket
       └─> Connection::handle_read()
           └─> recv() into read_buffer_
           └─> "GET /index.html HTTP/1.1\r\nHost: ..."

3. Parse request
   └─> HttpParser::parse(read_buffer_)
       └─> Parse request line: GET, /index.html, HTTP/1.1
       └─> Parse headers: Host, User-Agent, etc
       └─> Returns true (complete)

4. Handle request
   └─> Connection::handle_request()
       └─> FileHandler::handle(request)
           └─> Validate path: "/index.html" ✓
           └─> Get full path: "/path/to/public/index.html"
           └─> Read file contents
           └─> Detect MIME: "text/html"
           └─> Create HttpResponse (200 OK)

5. Send response
   └─> Response::serialize()
       └─> "HTTP/1.1 200 OK\r\n"
       └─> "Content-Type: text/html\r\n"
       └─> "Content-Length: 1234\r\n"
       └─> "\r\n"
       └─> [file contents]
   └─> Queue in write_buffer_

6. Write to socket
   └─> Server detects writable socket
       └─> Connection::handle_write()
           └─> send() from write_buffer_
           └─> Clear sent bytes

7. Keep-alive or close
   └─> If "Connection: keep-alive"
       └─> Reset parser, continue
   └─> Otherwise
       └─> Mark should_close_ = true
       └─> Server cleans up connection
```

## HTTP/1.1 Features

### Keep-Alive Connections

**Purpose**: Reuse TCP connection for multiple requests.

**Implementation**:
```cpp
// Default behavior:
// HTTP/1.0: close after each request
// HTTP/1.1: keep connection open

bool should_keep_alive(const HttpRequest& req) {
    string connection = req.get_header_or("connection", "");
    
    if (req.version == HTTP_1_0) {
        return connection == "keep-alive";
    } else {  // HTTP/1.1
        return connection != "close";
    }
}
```

**Benefits**:
- Reduces connection overhead
- Faster page loads (browser can request multiple resources)
- Less CPU usage

### Content-Type Detection

Automatically sets MIME type based on file extension:

| Extension | MIME Type |
|-----------|-----------|
| .html, .htm | text/html |
| .css | text/css |
| .js | application/javascript |
| .json | application/json |
| .png | image/png |
| .jpg, .jpeg | image/jpeg |
| .pdf | application/pdf |

### Directory Listings

When accessing a directory without index.html, generates HTML listing:

```html
<!DOCTYPE html>
<html>
<head><title>Directory Listing</title></head>
<body>
  <h1>Directory Listing</h1>
  <ul>
    <li><a href="..">..</a></li>
    <li><a href="file1.txt">file1.txt</a></li>
    <li><a href="subdir/">subdir/</a></li>
  </ul>
</body>
</html>
```

## Performance Characteristics

### Current Implementation (Phase 1)

**Strengths**:
- Efficient non-blocking I/O
- Zero-copy where possible
- Minimal memory allocations
- No external dependencies

**Limitations**:
- Single-threaded (CPU-bound)
- No caching layer
- No compression
- Sequential request processing per connection

### Optimization Opportunities

1. **Thread Pool** (Phase 4)
   - Dedicate threads to file I/O
   - Parallel request processing
   - Keep event loop responsive

2. **Zero-Copy File Serving**
   - Use `sendfile()` system call
   - Avoid user-space buffer copies
   - Directly send from kernel page cache

3. **Memory Pools**
   - Pre-allocate buffers
   - Reduce malloc/free overhead
   - Faster connection creation

4. **Connection Pooling**
   - Reuse Connection objects
   - Avoid repeated allocation

## Security Considerations

### Path Traversal Prevention

```cpp
// Rejected paths:
"/../../etc/passwd"      // Contains ".."
"/../secret.txt"         // Starts outside root
"/path/../../../file"    // Traverses upward

// Valid paths:
"/index.html"
"/assets/style.css"
"/docs/guide.pdf"
```

### Future Security Features

- [ ] Input validation and sanitization
- [ ] Request size limits
- [ ] Rate limiting per IP
- [ ] SSL/TLS support
- [ ] Access control (authentication/authorization)

## Error Handling

### HTTP Error Responses

```cpp
400 Bad Request     → Invalid HTTP syntax
404 Not Found       → File doesn't exist
405 Method Not Allowed → Unsupported method
500 Internal Server Error → Server-side failure
```

### Graceful Degradation

- Malformed requests → 400 response
- File not found → 404 response (with styled HTML)
- System errors → Log error, send 500
- Connection drops → Clean up resources

## Future Phases

### Phase 2: Advanced HTTP Features
- Chunked transfer encoding
- Range requests (partial content)
- Compression (gzip, deflate)
- ETag and conditional requests

### Phase 3: Performance
- Multi-threading with thread pool
- epoll/kqueue for better scalability
- Zero-copy file serving
- Memory pooling

### Phase 4: Production Features
- SSL/TLS support (OpenSSL)
- Virtual hosts
- Access logging
- Configuration file
- Hot reload

### Phase 5: Advanced Features
- Reverse proxy
- Load balancing
- WebSocket support
- HTTP/2 protocol

## Comparison with Real Servers

| Feature | FastServe | nginx | Apache |
|---------|-----------|-------|---------|
| Event Loop | select | epoll/kqueue | MPM modules |
| Threading | Single | Multi-process | Multi-threaded |
| Config | Code/CLI | nginx.conf | httpd.conf |
| SSL | Planned | ✓ | ✓ |
| Compression | Planned | ✓ | ✓ |
| Reverse Proxy | Planned | ✓ | ✓ |

## Testing Strategy

### Manual Testing
```bash
# Basic GET
curl http://localhost:8080/

# Headers only
curl -I http://localhost:8080/

# Keep-alive
curl -v http://localhost:8080/file1 http://localhost:8080/file2

# Directory listing
curl http://localhost:8080/docs/
```

### Automated Testing (Planned)
- Unit tests for HttpParser
- Integration tests for request/response cycle
- Stress testing with multiple concurrent connections
- Benchmark comparisons with nginx

## References

- [RFC 7230](https://tools.ietf.org/html/rfc7230) - HTTP/1.1 Message Syntax
- [RFC 7231](https://tools.ietf.org/html/rfc7231) - HTTP/1.1 Semantics
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- nginx source code - for inspiration and patterns
