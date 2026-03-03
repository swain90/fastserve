#!/bin/bash

# FastServe Build Script
# Usage: ./build.sh [debug|release|clean]

set -e

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

print_header() {
    echo -e "${GREEN}================================${NC}"
    echo -e "${GREEN}$1${NC}"
    echo -e "${GREEN}================================${NC}"
}

print_info() {
    echo -e "${YELLOW}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

clean_build() {
    print_header "Cleaning Build Directory"
    if [ -d "$BUILD_DIR" ]; then
        rm -rf "$BUILD_DIR"
        print_success "Build directory cleaned"
    else
        print_info "Build directory does not exist"
    fi
}

build_project() {
    local build_type=$1
    
    print_header "Building FastServe ($build_type)"
    
    # Create build directory
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    
    # Configure
    print_info "Configuring with CMake..."
    cmake -DCMAKE_BUILD_TYPE="$build_type" .. 2>&1 | grep -v "^--" || true
    
    # Build
    print_info "Compiling..."
    cmake --build . -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
    
    print_success "Build complete!"
    echo ""
    print_info "Binary location: $BUILD_DIR/bin/fastserve"
    echo ""
    print_info "To run the server:"
    echo "  cd $BUILD_DIR"
    echo "  ./bin/fastserve"
    echo ""
    print_info "Or from project root:"
    echo "  ./build/bin/fastserve --root ./public"
}

build_manual() {
    print_header "Building FastServe (Manual)"
    
    cd "$PROJECT_ROOT"
    
    print_info "Compiling with g++..."
    g++ -std=c++17 -Wall -Wextra -pthread -I./src \
        src/main.cpp \
        src/http/*.cpp \
        src/handlers/*.cpp \
        src/server/*.cpp \
        -o fastserve
    
    print_success "Build complete!"
    echo ""
    print_info "Binary location: $PROJECT_ROOT/fastserve"
    echo ""
    print_info "To run the server:"
    echo "  ./fastserve"
}

show_usage() {
    cat << EOF
FastServe Build Script

Usage: ./build.sh [OPTION]

Options:
  debug     Build with debug symbols (default)
  release   Build with optimizations
  manual    Build without CMake (using g++ directly)
  clean     Remove build directory
  help      Show this help message

Examples:
  ./build.sh          # Debug build
  ./build.sh release  # Release build
  ./build.sh manual   # Manual build without CMake
  ./build.sh clean    # Clean build directory

EOF
}

# Main script logic
case "${1:-debug}" in
    debug)
        build_project "Debug"
        ;;
    release)
        build_project "Release"
        ;;
    manual)
        build_manual
        ;;
    clean)
        clean_build
        ;;
    help|--help|-h)
        show_usage
        ;;
    *)
        print_error "Unknown option: $1"
        show_usage
        exit 1
        ;;
esac
