#ifndef FASTSERVE_SERVER_H
#define FASTSERVE_SERVER_H

#include <string>
#include <vector>
#include <memory>
#include <map>
#include "server/connection.h"
#include "handlers/file_handler.h"

namespace fastserve {

// Configuration for the server
struct ServerConfig {
    int port;
    std::string root_dir;
    int max_connections;
    
    ServerConfig() 
        : port(8080)
        , root_dir("./public")
        , max_connections(1000) {}
};

// Main HTTP server class
class Server {
public:
    explicit Server(const ServerConfig& config);
    ~Server();
    
    // Disable copy and move
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
    
    // Start the server
    void start();
    void stop();

private:
    ServerConfig config_;
    int listen_fd_;
    bool running_;
    
    std::shared_ptr<FileHandler> file_handler_;
    std::map<int, std::unique_ptr<Connection>> connections_;
    
    // Setup
    void setup_socket();
    void set_nonblocking(int fd);
    
    // Event loop
    void run_event_loop();
    void accept_connection();
    void handle_client(int client_fd);
    void cleanup_closed_connections();
};

} // namespace fastserve

#endif // FASTSERVE_SERVER_H
