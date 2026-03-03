#ifndef FASTSERVE_CONNECTION_H
#define FASTSERVE_CONNECTION_H

#include <string>
#include <memory>
#include "http/parser.h"
#include "http/types.h"
#include "handlers/file_handler.h"

namespace fastserve {

// Represents a single client connection
class Connection {
public:
    Connection(int socket_fd, std::shared_ptr<FileHandler> file_handler);
    ~Connection();
    
    // Disable copy, enable move
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
    Connection(Connection&&) noexcept;
    Connection& operator=(Connection&&) noexcept;
    
    // Process incoming data and generate responses
    void handle_read();
    void handle_write();
    
    // Accessors
    int socket_fd() const { return socket_fd_; }
    bool should_close() const { return should_close_; }
    bool has_pending_write() const { return !write_buffer_.empty(); }
    bool keep_alive() const { return keep_alive_; }

private:
    int socket_fd_;
    std::shared_ptr<FileHandler> file_handler_;
    std::string read_buffer_;
    std::string write_buffer_;
    HttpParser parser_;
    bool should_close_;
    bool keep_alive_;
    
    // Helper methods
    void process_request();
    void handle_request(const HttpRequest& request);
    void send_response(const HttpResponse& response);
    bool should_keep_alive(const HttpRequest& request) const;
};

} // namespace fastserve

#endif // FASTSERVE_CONNECTION_H
