#include <iostream>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include "server/server.h"

// Global server pointer for signal handler
fastserve::Server* g_server = nullptr;

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\nReceived shutdown signal" << std::endl;
        if (g_server) {
            g_server->stop();
        }
        exit(0);
    }
}

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -p, --port PORT       Port to listen on (default: 8080)\n";
    std::cout << "  -r, --root DIR        Root directory to serve files from (default: ./public)\n";
    std::cout << "  -h, --help            Show this help message\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << program_name << "\n";
    std::cout << "  " << program_name << " --port 3000\n";
    std::cout << "  " << program_name << " --root /var/www/html\n";
    std::cout << "  " << program_name << " -p 8000 -r ./dist\n";
}

int main(int argc, char* argv[]) {
    std::cout << "FastServe v0.1.0 - A lightweight HTTP server in C++" << std::endl;
    std::cout << "====================================================" << std::endl;
    
    // Default configuration
    fastserve::ServerConfig config;
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "-p" || arg == "--port") {
            if (i + 1 < argc) {
                try {
                    config.port = std::stoi(argv[++i]);
                } catch (...) {
                    std::cerr << "Invalid port number" << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Missing port number" << std::endl;
                return 1;
            }
        } else if (arg == "-r" || arg == "--root") {
            if (i + 1 < argc) {
                config.root_dir = argv[++i];
            } else {
                std::cerr << "Missing root directory" << std::endl;
                return 1;
            }
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }
    
    // Validate root directory exists
    if (!std::filesystem::exists(config.root_dir)) {
        std::cerr << "Root directory does not exist: " << config.root_dir << std::endl;
        std::cout << "Creating directory..." << std::endl;
        try {
            std::filesystem::create_directories(config.root_dir);
        } catch (const std::exception& e) {
            std::cerr << "Failed to create directory: " << e.what() << std::endl;
            return 1;
        }
    }
    
    // Setup signal handlers
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);
    
    try {
        fastserve::Server server(config);
        g_server = &server;
        
        std::cout << "\nStarting server...\n" << std::endl;
        server.start();
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
