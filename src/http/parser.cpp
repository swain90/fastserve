#include "http/parser.h"
#include <sstream>
#include <algorithm>

namespace fastserve {

HttpParser::HttpParser() 
    : state_(ParserState::REQUEST_LINE)
    , content_length_(0)
    , bytes_read_(0) {}

void HttpParser::reset() {
    state_ = ParserState::REQUEST_LINE;
    request_ = HttpRequest();
    buffer_.clear();
    error_message_.clear();
    content_length_ = 0;
    bytes_read_ = 0;
}

std::string HttpParser::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

std::string HttpParser::to_lower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::optional<std::string> HttpParser::read_line() {
    size_t pos = buffer_.find("\r\n");
    if (pos == std::string::npos) {
        return std::nullopt;
    }
    
    std::string line = buffer_.substr(0, pos);
    buffer_.erase(0, pos + 2);  // Remove line + \r\n
    return line;
}

void HttpParser::parse_uri(const std::string& uri) {
    request_.uri = uri;
    
    // Split path and query string
    size_t query_pos = uri.find('?');
    if (query_pos != std::string::npos) {
        request_.path = uri.substr(0, query_pos);
        request_.query = uri.substr(query_pos + 1);
    } else {
        request_.path = uri;
        request_.query = "";
    }
}

bool HttpParser::parse_request_line() {
    auto line = read_line();
    if (!line) {
        return false;  // Need more data
    }
    
    // Parse: METHOD URI VERSION
    std::istringstream iss(*line);
    std::string method_str, uri, version_str;
    
    if (!(iss >> method_str >> uri >> version_str)) {
        state_ = ParserState::ERROR;
        error_message_ = "Invalid request line";
        return true;  // Error, but parsing is "complete"
    }
    
    // Parse method
    request_.method = string_to_method(method_str);
    if (request_.method == HttpMethod::UNKNOWN) {
        state_ = ParserState::ERROR;
        error_message_ = "Unknown HTTP method";
        return true;
    }
    
    // Parse URI
    parse_uri(uri);
    
    // Parse version
    if (version_str == "HTTP/1.0") {
        request_.version = HttpVersion::HTTP_1_0;
    } else if (version_str == "HTTP/1.1") {
        request_.version = HttpVersion::HTTP_1_1;
    } else if (version_str == "HTTP/2.0") {
        request_.version = HttpVersion::HTTP_2_0;
    } else {
        request_.version = HttpVersion::UNKNOWN;
    }
    
    state_ = ParserState::HEADERS;
    return false;  // Continue parsing
}

bool HttpParser::parse_headers() {
    while (true) {
        auto line = read_line();
        if (!line) {
            return false;  // Need more data
        }
        
        // Empty line signals end of headers
        if (line->empty()) {
            // Check if we need to read a body
            auto content_length_header = request_.get_header("content-length");
            if (content_length_header) {
                try {
                    content_length_ = std::stoull(*content_length_header);
                    if (content_length_ > 0) {
                        state_ = ParserState::BODY;
                        return false;  // Continue to body parsing
                    }
                } catch (...) {
                    state_ = ParserState::ERROR;
                    error_message_ = "Invalid Content-Length";
                    return true;
                }
            }
            
            // No body, request is complete
            state_ = ParserState::COMPLETE;
            return true;
        }
        
        // Parse header: Name: Value
        size_t colon_pos = line->find(':');
        if (colon_pos == std::string::npos) {
            state_ = ParserState::ERROR;
            error_message_ = "Invalid header format";
            return true;
        }
        
        std::string name = trim(line->substr(0, colon_pos));
        std::string value = trim(line->substr(colon_pos + 1));
        
        // HTTP header names are case-insensitive, store as lowercase
        request_.headers[to_lower(name)] = value;
    }
}

bool HttpParser::parse_body() {
    // Check if we have enough data
    if (buffer_.size() < content_length_) {
        return false;  // Need more data
    }
    
    // Read body
    request_.body = buffer_.substr(0, content_length_);
    buffer_.erase(0, content_length_);
    
    state_ = ParserState::COMPLETE;
    return true;
}

bool HttpParser::parse(const std::string& data) {
    buffer_ += data;
    
    while (state_ != ParserState::COMPLETE && state_ != ParserState::ERROR) {
        bool done = false;
        
        switch (state_) {
            case ParserState::REQUEST_LINE:
                done = parse_request_line();
                break;
            case ParserState::HEADERS:
                done = parse_headers();
                break;
            case ParserState::BODY:
                done = parse_body();
                break;
            default:
                break;
        }
        
        if (!done && state_ != ParserState::ERROR) {
            return false;  // Need more data
        }
        
        if (state_ == ParserState::ERROR) {
            return false;  // Error occurred
        }
    }
    
    return state_ == ParserState::COMPLETE;
}

} // namespace fastserve
