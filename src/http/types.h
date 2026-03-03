#ifndef FASTSERVE_HTTP_TYPES_H
#define FASTSERVE_HTTP_TYPES_H

#include <string>
#include <unordered_map>
#include <vector>
#include <optional>

namespace fastserve {

// HTTP Methods
enum class HttpMethod {
    GET,
    POST,
    PUT,
    DELETE,
    HEAD,
    OPTIONS,
    PATCH,
    UNKNOWN
};

// HTTP Version
enum class HttpVersion {
    HTTP_1_0,
    HTTP_1_1,
    HTTP_2_0,
    UNKNOWN
};

// HTTP Status Codes
enum class HttpStatus {
    OK = 200,
    CREATED = 201,
    NO_CONTENT = 204,
    MOVED_PERMANENTLY = 301,
    FOUND = 302,
    NOT_MODIFIED = 304,
    BAD_REQUEST = 400,
    UNAUTHORIZED = 401,
    FORBIDDEN = 403,
    NOT_FOUND = 404,
    METHOD_NOT_ALLOWED = 405,
    INTERNAL_SERVER_ERROR = 500,
    NOT_IMPLEMENTED = 501,
    SERVICE_UNAVAILABLE = 503
};

// HTTP Request
struct HttpRequest {
    HttpMethod method;
    std::string uri;
    std::string path;  // URI without query string
    std::string query; // Query string
    HttpVersion version;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
    
    // Helper methods
    std::optional<std::string> get_header(const std::string& name) const;
    bool has_header(const std::string& name) const;
    std::string get_header_or(const std::string& name, const std::string& default_val) const;
};

// HTTP Response
struct HttpResponse {
    HttpStatus status;
    HttpVersion version;
    std::unordered_map<std::string, std::string> headers;
    std::vector<char> body;  // Use vector<char> for binary data
    
    HttpResponse();
    explicit HttpResponse(HttpStatus status);
    
    // Helper methods
    void set_header(const std::string& name, const std::string& value);
    void set_body(const std::string& content);
    void set_body(const std::vector<char>& content);
    std::string serialize() const;
    
    // Common response builders
    static HttpResponse ok(const std::string& content_type = "text/html");
    static HttpResponse not_found();
    static HttpResponse bad_request(const std::string& message = "Bad Request");
    static HttpResponse internal_error(const std::string& message = "Internal Server Error");
    static HttpResponse method_not_allowed();
};

// Utility functions
std::string method_to_string(HttpMethod method);
HttpMethod string_to_method(const std::string& str);
std::string version_to_string(HttpVersion version);
std::string status_to_string(HttpStatus status);
int status_to_code(HttpStatus status);
std::string get_content_type(const std::string& path);

} // namespace fastserve

#endif // FASTSERVE_HTTP_TYPES_H
