#ifndef FASTSERVE_HTTP_PARSER_H
#define FASTSERVE_HTTP_PARSER_H

#include <string>
#include <optional>
#include "http/types.h"

namespace fastserve {

// HTTP parser states
enum class ParserState {
    REQUEST_LINE,
    HEADERS,
    BODY,
    COMPLETE,
    ERROR
};

// HTTP Parser - stateful parser for handling partial requests
class HttpParser {
public:
    HttpParser();
    
    // Feed data to the parser
    // Returns true if a complete request was parsed
    bool parse(const std::string& data);
    
    // Get the parsed request (only valid after parse returns true)
    HttpRequest get_request() const { return request_; }
    
    // Check if parsing is complete
    bool is_complete() const { return state_ == ParserState::COMPLETE; }
    
    // Check if there was an error
    bool has_error() const { return state_ == ParserState::ERROR; }
    
    // Get error message
    std::string get_error() const { return error_message_; }
    
    // Reset parser for next request
    void reset();

private:
    ParserState state_;
    HttpRequest request_;
    std::string buffer_;
    std::string error_message_;
    size_t content_length_;
    size_t bytes_read_;
    
    // Parsing methods
    bool parse_request_line();
    bool parse_headers();
    bool parse_body();
    
    // Helper methods
    std::optional<std::string> read_line();
    void parse_uri(const std::string& uri);
    std::string trim(const std::string& str);
    std::string to_lower(const std::string& str);
};

} // namespace fastserve

#endif // FASTSERVE_HTTP_PARSER_H
