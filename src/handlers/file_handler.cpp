#include "handlers/file_handler.h"
#include <fstream>
#include <sys/stat.h>
#include <dirent.h>
#include <sstream>
#include <algorithm>

namespace fastserve {

FileHandler::FileHandler(const std::string& root_dir) 
    : root_dir_(root_dir) {
    // Ensure root_dir ends without trailing slash
    if (!root_dir_.empty() && root_dir_.back() == '/') {
        root_dir_.pop_back();
    }
}

bool FileHandler::is_safe_path(const std::string& path) const {
    // Check for directory traversal attempts
    if (path.find("..") != std::string::npos) {
        return false;
    }
    
    // Path must start with /
    if (path.empty() || path[0] != '/') {
        return false;
    }
    
    return true;
}

std::string FileHandler::get_full_path(const std::string& request_path) const {
    return root_dir_ + request_path;
}

bool FileHandler::file_exists(const std::string& path) const {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool FileHandler::is_directory(const std::string& path) const {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        return false;
    }
    return S_ISDIR(st.st_mode);
}

std::string FileHandler::get_index_file(const std::string& dir_path) const {
    // Try common index files
    std::vector<std::string> index_files = {"index.html", "index.htm"};
    
    for (const auto& index : index_files) {
        std::string full_path = dir_path + "/" + index;
        if (file_exists(full_path) && !is_directory(full_path)) {
            return full_path;
        }
    }
    
    return "";
}

std::optional<std::vector<char>> FileHandler::read_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return std::nullopt;
    }
    
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<char> buffer(size);
    if (!file.read(buffer.data(), size)) {
        return std::nullopt;
    }
    
    return buffer;
}

HttpResponse FileHandler::serve_file(const std::string& path) {
    auto content = read_file(path);
    if (!content) {
        return HttpResponse::internal_error("Failed to read file");
    }
    
    HttpResponse response = HttpResponse::ok(get_content_type(path));
    response.set_body(*content);
    response.set_header("Cache-Control", "public, max-age=3600");
    
    return response;
}

HttpResponse FileHandler::serve_directory_listing(const std::string& path) {
    DIR* dir = opendir(path.c_str());
    if (!dir) {
        return HttpResponse::internal_error("Failed to open directory");
    }
    
    std::ostringstream html;
    html << "<!DOCTYPE html>\n";
    html << "<html>\n<head>\n";
    html << "<title>Directory Listing</title>\n";
    html << "<style>\n";
    html << "body { font-family: Arial, sans-serif; margin: 40px; }\n";
    html << "h1 { color: #333; }\n";
    html << "ul { list-style: none; padding: 0; }\n";
    html << "li { padding: 8px; border-bottom: 1px solid #eee; }\n";
    html << "a { text-decoration: none; color: #0066cc; }\n";
    html << "a:hover { text-decoration: underline; }\n";
    html << ".dir { font-weight: bold; }\n";
    html << "</style>\n";
    html << "</head>\n<body>\n";
    html << "<h1>Directory Listing</h1>\n<ul>\n";
    
    // Add parent directory link
    html << "<li><a href=\"..\">..</a></li>\n";
    
    struct dirent* entry;
    std::vector<std::string> entries;
    
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;
        
        // Skip . and ..
        if (name == "." || name == "..") {
            continue;
        }
        
        entries.push_back(name);
    }
    closedir(dir);
    
    // Sort entries
    std::sort(entries.begin(), entries.end());
    
    // Display entries
    for (const auto& name : entries) {
        std::string full_path = path + "/" + name;
        bool is_dir = is_directory(full_path);
        
        html << "<li>";
        if (is_dir) {
            html << "<a href=\"" << name << "/\" class=\"dir\">" << name << "/</a>";
        } else {
            html << "<a href=\"" << name << "\">" << name << "</a>";
        }
        html << "</li>\n";
    }
    
    html << "</ul>\n</body>\n</html>";
    
    HttpResponse response = HttpResponse::ok("text/html");
    response.set_body(html.str());
    
    return response;
}

HttpResponse FileHandler::handle(const HttpRequest& request) {
    // Only support GET and HEAD
    if (request.method != HttpMethod::GET && request.method != HttpMethod::HEAD) {
        return HttpResponse::method_not_allowed();
    }
    
    // Check path safety
    if (!is_safe_path(request.path)) {
        return HttpResponse::bad_request("Invalid path");
    }
    
    // Get full filesystem path
    std::string full_path = get_full_path(request.path);
    
    // Check if file/directory exists
    if (!file_exists(full_path)) {
        return HttpResponse::not_found();
    }
    
    // Handle directory
    if (is_directory(full_path)) {
        // Try to serve index file
        std::string index_path = get_index_file(full_path);
        if (!index_path.empty()) {
            return serve_file(index_path);
        }
        
        // Serve directory listing
        return serve_directory_listing(full_path);
    }
    
    // Serve regular file
    HttpResponse response = serve_file(full_path);
    
    // For HEAD requests, clear the body
    if (request.method == HttpMethod::HEAD) {
        response.body.clear();
    }
    
    return response;
}

} // namespace fastserve
