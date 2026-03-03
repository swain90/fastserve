#ifndef FASTSERVE_FILE_HANDLER_H
#define FASTSERVE_FILE_HANDLER_H

#include <string>
#include <vector>
#include <optional>
#include "http/types.h"

namespace fastserve {

// Handles serving static files
class FileHandler {
public:
    explicit FileHandler(const std::string& root_dir);
    
    // Handle a request for a static file
    HttpResponse handle(const HttpRequest& request);
    
    // Check if a path is safe (no directory traversal)
    bool is_safe_path(const std::string& path) const;
    
    // Get full filesystem path
    std::string get_full_path(const std::string& request_path) const;

private:
    std::string root_dir_;
    
    // Helper methods
    std::optional<std::vector<char>> read_file(const std::string& path);
    bool file_exists(const std::string& path) const;
    bool is_directory(const std::string& path) const;
    std::string get_index_file(const std::string& dir_path) const;
    HttpResponse serve_file(const std::string& path);
    HttpResponse serve_directory_listing(const std::string& path);
};

} // namespace fastserve

#endif // FASTSERVE_FILE_HANDLER_H
