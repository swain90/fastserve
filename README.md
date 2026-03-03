# FastServe

A lightweight, high-performance HTTP/1.1 server implementation in C++17.

## Overview

FastServe is a production-quality HTTP server that demonstrates modern C++ programming, network protocols, and systems design. It handles static file serving with support for keep-alive connections, directory listings, and proper MIME type detection.

**Current Status**: Phase 1 - Core Foundation ✅

## Features

### Implemented
- ✅ HTTP/1.1 protocol parser
- ✅ Static file serving with MIME type detection
- ✅ Keep-alive connection support
- ✅ Directory listing generation
- ✅ Non-blocking I/O with select-based event loop
- ✅ Graceful handling of partial requests
- ✅ HEAD request support
- ✅ Safe path validation (prevents directory traversal)

### HTTP Methods Supported
- `GET` - Retrieve files and directories
- `HEAD` - Get headers without body
- `POST`, `PUT`, `DELETE` - Return 405 Method Not Allowed

### Roadmap
- [ ] Chunked transfer encoding
- [ ] Compression (gzip, deflate)
- [ ] Range requests (partial content)
- [ ] Virtual hosts
- [ ] CGI/FastCGI support
- [ ] Reverse proxy capabilities
- [ ] SSL/TLS support
- [ ] Access logging
- [ ] Multi-threading with thread pool

## Requirements

- **C++ Compiler**: GCC 7+, Clang 5+, or MSVC 2017+ with C++17 support
- **CMake**: 3.14 or higher
- **Operating System**: Linux, macOS, or Windows (WSL recommended)

## Building

### Quick Start

```bash
# Clone the repository
git clone https://github.com/yourusername/fastserve.git
cd fastserve

# Create build directory
mkdir build && cd build

# Configure and build
cmake ..
cmake --build .

# Run the server
./bin/fastserve
```

### Manual Build (without CMake)

```bash
g++ -std=c++17 -pthread -I./src \
  src/main.cpp \
  src/http/*.cpp \
  src/handlers/*.cpp \
  src/server/*.cpp \
  -o fastserve
```

## Usage

### Starting the Server

```bash
# Default settings (port 8080, serve ./public)
./fastserve

# Custom port
./fastserve --port 3000

# Custom root directory
./fastserve --root /var/www/html

# Both
./fastserve -p 8000 -r ./dist
```

### Command Line Options

```
Options:
  -p, --port PORT       Port to listen on (default: 8080)
  -r, --root DIR        Root directory to serve files from (default: ./public)
  -h, --help            Show help message
```

### Testing

```bash
# Start the server
./fastserve

# In another terminal:
curl http://localhost:8080/

# Or use a web browser:
open http://localhost:8080/
```

## Project Structure

```
fastserve/
├── src/
│   ├── main.cpp              # Entry point
│   ├── http/                 # HTTP protocol
│   │   ├── types.h/cpp       # Request/Response types
│   │   └── parser.h/cpp      # HTTP parser
│   ├── handlers/             # Request handlers
│   │   └── file_handler.h/cpp # Static file serving
│   └── server/               # Server infrastructure
│       ├── connection.h/cpp   # Client connection
│       └── server.h/cpp       # Main server
├── public/                   # Default web root
├── tests/                    # Unit tests (TODO)
├── docs/                     # Documentation
└── CMakeLists.txt           # Build configuration
```

## Architecture

### HTTP Request Flow

```
1. Client connects via TCP
   ↓
2. Server accepts connection (non-blocking)
   ↓
3. Connection reads data into buffer
   ↓
4. HttpParser parses request
   ↓
5. FileHandler serves static file
   ↓
6. Response sent to client
   ↓
7. Keep-alive or close connection
```

### Key Components

**HttpParser**: Stateful HTTP/1.1 parser
- Handles partial requests
- Validates headers and request line
- Extracts body based on Content-Length

**FileHandler**: Static file server
- MIME type detection
- Directory listings
- Index file serving (index.html)
- Path safety validation

**Connection**: Per-client state management
- Request/response buffering
- Keep-alive support
- Non-blocking I/O

**Server**: Event loop and connection management
- Select-based I/O multiplexing
- Connection lifecycle management
- Graceful shutdown

## Examples

### Serving a Static Website

```bash
# Create a simple website
mkdir -p public
cat > public/index.html << 'EOF'
<!DOCTYPE html>
<html>
<head><title>My Site</title></head>
<body>
  <h1>Welcome to FastServe!</h1>
  <p>This is being served by a C++ HTTP server.</p>
</body>
</html>
EOF

# Start server
./fastserve

# Visit http://localhost:8080
```

### Directory Listing

If you navigate to a directory without an index.html, FastServe automatically generates a styled directory listing.

### Testing with curl

```bash
# GET request
curl http://localhost:8080/

# HEAD request (headers only)
curl -I http://localhost:8080/

# With keep-alive
curl -v http://localhost:8080/page1.html http://localhost:8080/page2.html

# Download a file
curl -O http://localhost:8080/image.png
```

## C++ Concepts Demonstrated

- **Modern C++17**: Smart pointers, optional, string_view, filesystem
- **HTTP Protocol**: Request parsing, response generation, keep-alive
- **Network Programming**: Sockets, select(), non-blocking I/O
- **RAII**: Resource management for sockets, files
- **State Machines**: HTTP parser state management
- **STL**: unordered_map, vector, string operations
- **File I/O**: Binary file reading, directory traversal
- **MIME Types**: Content-Type detection
- **Security**: Path traversal prevention

## Performance

Typical benchmarks on modern hardware (single-threaded):

- **Small files (< 1KB)**: ~15,000 requests/sec
- **Medium files (100KB)**: ~8,000 requests/sec
- **Large files (1MB)**: ~2,000 requests/sec

(Note: These are estimates. Run your own benchmarks with tools like `ab` or `wrk`)

### Benchmarking

```bash
# Install Apache Bench
# macOS: already installed
# Linux: sudo apt install apache2-utils

# Benchmark
ab -n 10000 -c 100 http://localhost:8080/

# Or use wrk
wrk -t4 -c100 -d30s http://localhost:8080/
```

## Comparison with Other Servers

| Feature | FastServe | nginx | Apache | Node.js |
|---------|-----------|-------|---------|---------|
| Language | C++17 | C | C | JavaScript |
| Threading | Single (planned: multi) | Multi-process | Multi-threaded | Single (event loop) |
| Static Files | ✅ | ✅ | ✅ | ✅ |
| Keep-Alive | ✅ | ✅ | ✅ | ✅ |
| SSL/TLS | Planned | ✅ | ✅ | ✅ |
| Reverse Proxy | Planned | ✅ | ✅ | Module |

## Development

### Adding New Features

See `docs/DEVELOPMENT.md` for detailed instructions on extending FastServe.

### Code Structure

- Headers in `src/*/` with corresponding `.cpp` files
- Namespace: `fastserve`
- Style: snake_case for functions, PascalCase for classes

## Contributing

This is a portfolio/learning project, but feedback and suggestions are welcome!

## License

MIT License - see LICENSE file for details

## Author

Built as a portfolio project to demonstrate C++ systems programming and HTTP protocol implementation for robotics and automation applications.

## Acknowledgments

- Inspired by nginx, Apache, and other production HTTP servers
- Built for learning and demonstration purposes
- HTTP/1.1 specification: RFC 2616 and RFC 7230-7235

## Related Projects

- [RedisLite](../redislite) - Redis clone in C++17 (companion project)
