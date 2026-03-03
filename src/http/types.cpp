#include "http/types.h"
#include <sstream>
#include <algorithm>

namespace fastserve {

// HttpRequest methods
std::optional<std::string> HttpRequest::get_header(const std::string& name) const {
    auto it = headers.find(name);
    if (it != headers.end()) {
        return it->second;
    }
    return std::nullopt;
}

bool HttpRequest::has_header(const std::string& name) const {
    return headers.find(name) != headers.end();
}

std::string HttpRequest::get_header_or(const std::string& name, const std::string& default_val) const {
    return get_header(name).value_or(default_val);
}

// HttpResponse methods
HttpResponse::HttpResponse() 
    : status(HttpStatus::OK), version(HttpVersion::HTTP_1_1) {}

HttpResponse::HttpResponse(HttpStatus status) 
    : status(status), version(HttpVersion::HTTP_1_1) {}

void HttpResponse::set_header(const std::string& name, const std::string& value) {
    headers[name] = value;
}

void HttpResponse::set_body(const std::string& content) {
    body.assign(content.begin(), content.end());
}

void HttpResponse::set_body(const std::vector<char>& content) {
    body = content;
}

std::string HttpResponse::serialize() const {
    std::ostringstream oss;
    
    // Status line
    oss << version_to_string(version) << " " 
        << status_to_code(status) << " " 
        << status_to_string(status) << "\r\n";
    
    // Headers
    for (const auto& [name, value] : headers) {
        oss << name << ": " << value << "\r\n";
    }
    
    // Content-Length if not already set and body exists
    if (headers.find("Content-Length") == headers.end() && !body.empty()) {
        oss << "Content-Length: " << body.size() << "\r\n";
    }
    
    // Blank line
    oss << "\r\n";
    
    // Body
    std::string result = oss.str();
    result.append(body.begin(), body.end());
    
    return result;
}

HttpResponse HttpResponse::ok(const std::string& content_type) {
    HttpResponse resp(HttpStatus::OK);
    resp.set_header("Content-Type", content_type);
    return resp;
}

HttpResponse HttpResponse::not_found() {
    HttpResponse resp(HttpStatus::NOT_FOUND);
    resp.set_header("Content-Type", "text/html");
    resp.set_body("<html><body><h1>404 Not Found</h1></body></html>");
    return resp;
}

HttpResponse HttpResponse::bad_request(const std::string& message) {
    HttpResponse resp(HttpStatus::BAD_REQUEST);
    resp.set_header("Content-Type", "text/plain");
    resp.set_body(message);
    return resp;
}

HttpResponse HttpResponse::internal_error(const std::string& message) {
    HttpResponse resp(HttpStatus::INTERNAL_SERVER_ERROR);
    resp.set_header("Content-Type", "text/plain");
    resp.set_body(message);
    return resp;
}

HttpResponse HttpResponse::method_not_allowed() {
    HttpResponse resp(HttpStatus::METHOD_NOT_ALLOWED);
    resp.set_header("Content-Type", "text/html");
    resp.set_body("<html><body><h1>405 Method Not Allowed</h1></body></html>");
    return resp;
}

// Utility functions
std::string method_to_string(HttpMethod method) {
    switch (method) {
        case HttpMethod::GET: return "GET";
        case HttpMethod::POST: return "POST";
        case HttpMethod::PUT: return "PUT";
        case HttpMethod::DELETE: return "DELETE";
        case HttpMethod::HEAD: return "HEAD";
        case HttpMethod::OPTIONS: return "OPTIONS";
        case HttpMethod::PATCH: return "PATCH";
        default: return "UNKNOWN";
    }
}

HttpMethod string_to_method(const std::string& str) {
    if (str == "GET") return HttpMethod::GET;
    if (str == "POST") return HttpMethod::POST;
    if (str == "PUT") return HttpMethod::PUT;
    if (str == "DELETE") return HttpMethod::DELETE;
    if (str == "HEAD") return HttpMethod::HEAD;
    if (str == "OPTIONS") return HttpMethod::OPTIONS;
    if (str == "PATCH") return HttpMethod::PATCH;
    return HttpMethod::UNKNOWN;
}

std::string version_to_string(HttpVersion version) {
    switch (version) {
        case HttpVersion::HTTP_1_0: return "HTTP/1.0";
        case HttpVersion::HTTP_1_1: return "HTTP/1.1";
        case HttpVersion::HTTP_2_0: return "HTTP/2.0";
        default: return "HTTP/1.1";
    }
}

std::string status_to_string(HttpStatus status) {
    switch (status) {
        case HttpStatus::OK: return "OK";
        case HttpStatus::CREATED: return "Created";
        case HttpStatus::NO_CONTENT: return "No Content";
        case HttpStatus::MOVED_PERMANENTLY: return "Moved Permanently";
        case HttpStatus::FOUND: return "Found";
        case HttpStatus::NOT_MODIFIED: return "Not Modified";
        case HttpStatus::BAD_REQUEST: return "Bad Request";
        case HttpStatus::UNAUTHORIZED: return "Unauthorized";
        case HttpStatus::FORBIDDEN: return "Forbidden";
        case HttpStatus::NOT_FOUND: return "Not Found";
        case HttpStatus::METHOD_NOT_ALLOWED: return "Method Not Allowed";
        case HttpStatus::INTERNAL_SERVER_ERROR: return "Internal Server Error";
        case HttpStatus::NOT_IMPLEMENTED: return "Not Implemented";
        case HttpStatus::SERVICE_UNAVAILABLE: return "Service Unavailable";
        default: return "Unknown";
    }
}

int status_to_code(HttpStatus status) {
    return static_cast<int>(status);
}

std::string get_content_type(const std::string& path) {
    // Find file extension
    size_t dot_pos = path.find_last_of('.');
    if (dot_pos == std::string::npos) {
        return "application/octet-stream";
    }
    
    std::string ext = path.substr(dot_pos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    // Common MIME types
    static const std::unordered_map<std::string, std::string> mime_types = {
        {"html", "text/html"},
        {"htm", "text/html"},
        {"css", "text/css"},
        {"js", "application/javascript"},
        {"json", "application/json"},
        {"xml", "application/xml"},
        {"txt", "text/plain"},
        {"png", "image/png"},
        {"jpg", "image/jpeg"},
        {"jpeg", "image/jpeg"},
        {"gif", "image/gif"},
        {"svg", "image/svg+xml"},
        {"ico", "image/x-icon"},
        {"pdf", "application/pdf"},
        {"zip", "application/zip"},
        {"mp3", "audio/mpeg"},
        {"mp4", "video/mp4"},
        {"woff", "font/woff"},
        {"woff2", "font/woff2"},
        {"ttf", "font/ttf"}
    };
    
    auto it = mime_types.find(ext);
    if (it != mime_types.end()) {
        return it->second;
    }
    
    return "application/octet-stream";
}

} // namespace fastserve
