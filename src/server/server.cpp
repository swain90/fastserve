#include "server/server.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace fastserve {

Server::Server(const ServerConfig& config)
    : config_(config)
    , listen_fd_(-1)
    , running_(false)
    , file_handler_(std::make_shared<FileHandler>(config.root_dir)) {
}

Server::~Server() {
    stop();
}

void Server::set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        throw std::runtime_error("fcntl F_GETFL failed");
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        throw std::runtime_error("fcntl F_SETFL failed");
    }
}

void Server::setup_socket() {
    // Create socket
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) {
        throw std::runtime_error("Failed to create socket");
    }
    
    // Set socket options
    int opt = 1;
    if (setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(listen_fd_);
        throw std::runtime_error("Failed to set SO_REUSEADDR");
    }
    
    // Bind to port
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(config_.port);
    
    if (bind(listen_fd_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(listen_fd_);
        throw std::runtime_error("Failed to bind to port " + std::to_string(config_.port));
    }
    
    // Listen
    if (listen(listen_fd_, SOMAXCONN) < 0) {
        close(listen_fd_);
        throw std::runtime_error("Failed to listen");
    }
    
    set_nonblocking(listen_fd_);
    
    std::cout << "FastServe listening on http://localhost:" << config_.port << std::endl;
    std::cout << "Serving files from: " << config_.root_dir << std::endl;
}

void Server::accept_connection() {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(listen_fd_, (struct sockaddr*)&client_addr, &client_len);
    if (client_fd < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            std::cerr << "Accept failed: " << strerror(errno) << std::endl;
        }
        return;
    }
    
    // Check max connections
    if (connections_.size() >= static_cast<size_t>(config_.max_connections)) {
        std::cerr << "Max connections reached, rejecting connection" << std::endl;
        close(client_fd);
        return;
    }
    
    set_nonblocking(client_fd);
    
    auto conn = std::make_unique<Connection>(client_fd, file_handler_);
    connections_[client_fd] = std::move(conn);
}

void Server::handle_client(int client_fd) {
    auto it = connections_.find(client_fd);
    if (it == connections_.end()) {
        return;
    }
    
    Connection& conn = *it->second;
    
    // Try to read
    conn.handle_read();
    
    // Try to write pending responses
    if (conn.has_pending_write()) {
        conn.handle_write();
    }
}

void Server::cleanup_closed_connections() {
    for (auto it = connections_.begin(); it != connections_.end(); ) {
        if (it->second->should_close()) {
            it = connections_.erase(it);
        } else {
            ++it;
        }
    }
}

void Server::run_event_loop() {
    std::cout << "Event loop started" << std::endl;
    
    while (running_) {
        fd_set read_fds, write_fds;
        FD_ZERO(&read_fds);
        FD_ZERO(&write_fds);
        
        // Add listen socket
        FD_SET(listen_fd_, &read_fds);
        int max_fd = listen_fd_;
        
        // Add client sockets
        for (const auto& [fd, conn] : connections_) {
            FD_SET(fd, &read_fds);
            if (conn->has_pending_write()) {
                FD_SET(fd, &write_fds);
            }
            max_fd = std::max(max_fd, fd);
        }
        
        // Wait for activity
        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        
        int activity = select(max_fd + 1, &read_fds, &write_fds, nullptr, &timeout);
        
        if (activity < 0) {
            if (errno == EINTR) {
                continue;  // Interrupted by signal, try again
            }
            std::cerr << "Select error: " << strerror(errno) << std::endl;
            break;
        }
        
        if (activity == 0) {
            // Timeout - can do periodic tasks here
            continue;
        }
        
        // Check for new connections
        if (FD_ISSET(listen_fd_, &read_fds)) {
            accept_connection();
        }
        
        // Handle client activity
        std::vector<int> active_fds;
        for (const auto& [fd, _] : connections_) {
            if (FD_ISSET(fd, &read_fds) || FD_ISSET(fd, &write_fds)) {
                active_fds.push_back(fd);
            }
        }
        
        for (int fd : active_fds) {
            handle_client(fd);
        }
        
        cleanup_closed_connections();
    }
}

void Server::start() {
    if (running_) {
        return;
    }
    
    setup_socket();
    running_ = true;
    run_event_loop();
}

void Server::stop() {
    if (!running_) {
        return;
    }
    
    std::cout << "Shutting down server..." << std::endl;
    running_ = false;
    
    connections_.clear();
    
    if (listen_fd_ >= 0) {
        close(listen_fd_);
        listen_fd_ = -1;
    }
}

} // namespace fastserve
