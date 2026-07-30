#pragma once

#if defined(_WIN32) || defined(_WIN64)

    using PlatformHandle = void*; // Windows HANDLE is a void*

#elif defined(__linux__) || defined(__gnu_linux__)

    using PlatformHandle = int;   // Linux file descriptor is an int

#else
    #error "Unknown or unsupported Operating System"
#endif

namespace FileSystem
{
    class Path
    {
    public:
        Path() = default;
        Path(const std::string& path_str);
        Path(const char* path_str);

        // Path modifiers & observers
        Path& append(const Path& p);
        Path& operator/=(const Path& p);

        std::string string() const { return m_path; }
        const char* c_str() const { return m_path.c_str(); }
        bool empty() const { return m_path.empty(); }

        // Common observers
        Path filename() const;
        Path extension() const;

    private:
        std::string m_path;
        void Normalize();
    }

    // Inline operator for syntax like: path1 / path2
    inline Path operator/(Path lhs, const Path& rhs) {
        return lhs /= rhs;
    }

    // Common Filesystem Operations (similar to std::filesystem)
    bool exists(const Path& p);
    bool create_directory(const Path& p);
    bool remove(const Path& p);
    uintmax_t file_size(const Path& p);
}

#include "filesystem_wrapper.h"

#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #include <sys/stat.h>
#elif defined(__linux__)
    #include <sys/stat.h>
    #include <sys/types.h>
    #include <unistd.h>
#endif

namespace FileSystem {

// ==========================================
// Path Class Implementation
// ==========================================

Path::Path(const std::string& path_str) : m_path(path_str) { Normalize(); }
Path::Path(const char* path_str) : m_path(path_str) { Normalize(); }

void Path::Normalize() {
    // Unify all separators to the platform's preferred choice
    char target = PREFERRED_SEPARATOR;
    char wrong = (target == '/') ? '\\' : '/';
    for (char& c : m_path) {
        if (c == wrong) c = target;
    }
}

Path& Path::append(const Path& p) {
    if (p.empty()) return *this;
    
    if (!m_path.empty() && m_path.back() != PREFERRED_SEPARATOR) {
        m_path += PREFERRED_SEPARATOR;
    }
    m_path += p.string();
    Normalize();
    return *this;
}

Path& Path::operator/=(const Path& p) {
    return append(p);
}

Path Path::filename() const {
    size_t idx = m_path.find_last_of(PREFERRED_SEPARATOR);
    if (idx == std::string::npos) return *this;
    return Path(m_path.substr(idx + 1));
}

Path Path::extension() const {
    Path name = filename();
    size_t idx = name.string().find_last_of('.');
    if (idx == std::string::npos || idx == 0) return Path("");
    return Path(name.string().substr(idx));
}

// ==========================================
// Operations Implementation
// ==========================================

bool exists(const Path& p) {
    #if defined(_WIN32)
        DWORD attr = GetFileAttributesA(p.c_str());
        return (attr != INVALID_FILE_ATTRIBUTES);
    #elif defined(__linux__)
        return (access(p.c_str(), F_OK) == 0);
    #endif
}

bool create_directory(const Path& p) {
    #if defined(_WIN32)
        // Returns non-zero on success
        return CreateDirectoryA(p.c_str(), NULL) != 0;
    #elif defined(__linux__)
        // Returns 0 on success. 0777 is default permissions masked by umask
        return mkdir(p.c_str(), 0777) == 0;
    #endif
}

bool remove(const Path& p) {
    #if defined(_WIN32)
        // Try deleting as a file first, then as a directory
        if (DeleteFileA(p.c_str())) return true;
        return RemoveDirectoryA(p.c_str()) != 0;
    #elif defined(__linux__)
        return ::remove(p.c_str()) == 0;
    #endif
}

uintmax_t file_size(const Path& p) {
    #if defined(_WIN32)
        struct _stat64 stat_buf;
        if (_stat64(p.c_str(), &stat_buf) == 0) {
            return stat_buf.st_size;
        }
    #elif defined(__linux__)
        struct stat stat_buf;
        if (stat(p.c_str(), &stat_buf) == 0) {
            return stat_buf.st_size;
        }
    #endif
    return 0; // Return 0 or throw error if file doesn't exist
}

} // namespace fs