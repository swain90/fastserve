#include "server/connection.h"
#include <unistd.h>
#include <sys/socket.h>
#include <iostream>

namespace fastserve {

Connection::Connection(int socket_fd, std::shared_ptr<FileHandler> file_handler)
    : socket_fd_(socket_fd)
    , file_handler_(std::move(file_handler))
    , should_close_(false)
    , keep_alive_(true) {
}

Connection::~Connection() {
    if (socket_fd_ >= 0) {
        close(socket_fd_);
    }
}

Connection::Connection(Connection&& other) noexcept
    : socket_fd_(other.socket_fd_)
    , file_handler_(std::move(other.file_handler_))
    , read_buffer_(std::move(other.read_buffer_))
    , write_buffer_(std::move(other.write_buffer_))
    , parser_()
    , should_close_(other.should_close_)
    , keep_alive_(other.keep_alive_) {
    other.socket_fd_ = -1;
}

Connection& Connection::operator=(Connection&& other) noexcept {
    if (this != &other) {
        if (socket_fd_ >= 0) {
            close(socket_fd_);
        }
        socket_fd_ = other.socket_fd_;
        file_handler_ = std::move(other.file_handler_);
        read_buffer_ = std::move(other.read_buffer_);
        write_buffer_ = std::move(other.write_buffer_);
        should_close_ = other.should_close_;
        keep_alive_ = other.keep_alive_;
        other.socket_fd_ = -1;
    }
    return *this;
}

void Connection::handle_read() {
    char buffer[8192];
    ssize_t bytes_read = recv(socket_fd_, buffer, sizeof(buffer), 0);
    
    if (bytes_read <= 0) {
        // Connection closed or error
        should_close_ = true;
        return;
    }
    
    read_buffer_.append(buffer, bytes_read);
    process_request();
}

bool Connection::should_keep_alive(const HttpRequest& request) const {
    // HTTP/1.0 defaults to close, HTTP/1.1 defaults to keep-alive
    std::string connection = request.get_header_or("connection", "");
    
    if (request.version == HttpVersion::HTTP_1_0) {
        return connection == "keep-alive" || connection == "Keep-Alive";
    } else {
        return connection != "close" && connection != "Close";
    }
}

void Connection::process_request() {
    if (parser_.parse(read_buffer_)) {
        if (parser_.has_error()) {
            // Send bad request response
            HttpResponse response = HttpResponse::bad_request(parser_.get_error());
            send_response(response);
            should_close_ = true;
            return;
        }
        
        if (parser_.is_complete()) {
            HttpRequest request = parser_.get_request();
            
            // Determine keep-alive
            keep_alive_ = should_keep_alive(request);
            
            // Handle request
            handle_request(request);
            
            // Reset parser for next request (if keep-alive)
            parser_.reset();
            
            // If not keep-alive, mark for closure after write completes
            if (!keep_alive_ && write_buffer_.empty()) {
                should_close_ = true;
            }
        }
    }
}

void Connection::handle_request(const HttpRequest& request) {
    std::cout << method_to_string(request.method) << " " << request.path;
    
    // Log query string if present
    if (!request.query.empty()) {
        std::cout << "?" << request.query;
    }
    std::cout << std::endl;
    
    // Get response from file handler
    HttpResponse response = file_handler_->handle(request);
    
    // Add connection header
    if (keep_alive_) {
        response.set_header("Connection", "keep-alive");
    } else {
        response.set_header("Connection", "close");
    }
    
    // Add server header
    response.set_header("Server", "FastServe/0.1");
    
    send_response(response);
}

void Connection::send_response(const HttpResponse& response) {
    write_buffer_ += response.serialize();
}

void Connection::handle_write() {
    if (write_buffer_.empty()) {
        return;
    }
    
    ssize_t bytes_sent = send(socket_fd_, write_buffer_.c_str(), write_buffer_.length(), 0);
    
    if (bytes_sent < 0) {
        // Error sending
        should_close_ = true;
        return;
    }
    
    write_buffer_.erase(0, bytes_sent);
    
    // If write complete and not keep-alive, close
    if (write_buffer_.empty() && !keep_alive_) {
        should_close_ = true;
    }
}

} // namespace fastserve
