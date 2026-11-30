#pragma once
#include <iostream>
#include <cstdint>
#include <filesystem>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
    #include <psapi.h>
#elif defined(__linux__)
    #include <fstream>
    #include <unistd.h>
    #include <limits.h>
    #include <pwd.h>
    #include <grp.h>
    #include <unistd.h>
    #include <sys/types.h>
    #include <cstdlib>
#else
    #error "this OS is not supported!"
#endif

namespace NLSystem {
inline uint64_t GetProcessVirtualMemory() {
#if defined(_WIN32) || defined(_WIN64)
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        return static_cast<uint32_t>(pmc.PrivateUsage / 1024 / 1024);
    }
    return 0;
#elif defined(__linux__)
    std::ifstream statm("/proc/self/statm");
    if (statm.is_open()) {
        uint64_t virtual_pages = 0;
        statm >> virtual_pages;
        
        long page_size = sysconf(_SC_PAGESIZE); 
        if (page_size > 0) {
            uint64_t totalBytes = virtual_pages * static_cast<uint64_t>(page_size);
            return totalBytes / 1024 / 1024;
        }
    }
    return 0;
#endif
}


inline uint64_t GetTotalSystemMemory() {
#if defined(_WIN32) || defined(_WIN64)
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    
    if (GlobalMemoryStatusEx(&status)) {
        return static_cast<uint64_t>(status.ullTotalPhys / 1024 / 1024);
    }
    return 0;
#elif defined(__linux__)
    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGESIZE); 
    
    if (pages > 0 && page_size > 0) {
        uint64_t totalBytes = static_cast<uint64_t>(pages) * static_cast<uint64_t>(page_size);
        return totalBytes / 1024 / 1024; 
    }
    return 0;
#endif
}




inline std::filesystem::path GetExecutablePath() {
#if defined(_WIN32) || defined(_WIN64)
    std::vector<wchar_t> buffer(MAX_PATH);
    while (true) {
        DWORD size = GetModuleFileNameW(NULL, buffer.data(), buffer.size());
        if (size == 0) return "";
        if (size < buffer.size()) {
            return std::filesystem::path(buffer.data());
        }
        buffer.resize(buffer.size() * 2);
    }
#elif defined(__linux__)
    std::string buffer(PATH_MAX, '\0');
    while (true) {
        ssize_t len = readlink("/proc/self/exe", buffer.data(), buffer.size());
        if (len == -1) return ""; 
        if (static_cast<size_t>(len) < buffer.size()) {
            buffer.resize(len); 
            return std::filesystem::path(buffer);
        }
        buffer.resize(buffer.size() * 2);
    }
#endif
    return "";
}

#if defined(__linux__)
namespace Linux {
    inline uid_t GetUID() noexcept { return getuid(); }
    inline uid_t GetEffectiveUID() noexcept { return geteuid(); }

    inline gid_t GetGID() noexcept { return getgid(); }
    inline gid_t GetEffectiveGID() noexcept { return getegid(); }

    inline bool IsRoot() noexcept {
        return geteuid() == 0;
    }


    inline uid_t GetCallerUID() noexcept {
        if (geteuid() == 0) {
            if (const char* sudo_uid = std::getenv("SUDO_UID")) {
                char* end = nullptr;
                unsigned long val = std::strtoul(sudo_uid, &end, 10);
                if (end != sudo_uid && *end == '\0') {
                    return static_cast<uid_t>(val);
                }
            }
        }
        return getuid();
    }

    inline std::string GetUserName(uid_t uid) {
        long bufSize = sysconf(_SC_GETPW_R_SIZE_MAX);
        if (bufSize <= 0) bufSize = 16384;

        std::string buffer(static_cast<size_t>(bufSize), '\0');
        struct passwd pwd{};
        struct passwd* result = nullptr;

        if (getpwuid_r(uid, &pwd, buffer.data(), buffer.size(), &result) == 0 && result != nullptr) {
            return std::string(pwd.pw_name);
        }
        return "";
    }

    inline std::string GetGroupName(gid_t gid) {
        long bufSize = sysconf(_SC_GETGR_R_SIZE_MAX);
        if (bufSize <= 0) bufSize = 16384;

        std::string buffer(static_cast<size_t>(bufSize), '\0');
        struct group grp{};
        struct group* result = nullptr;

        if (getgrgid_r(gid, &grp, buffer.data(), buffer.size(), &result) == 0 && result != nullptr) {
            return std::string(grp.gr_name);
        }
        return "";
    }

} 
#elif defined(_WIN32) || defined(_WIN64)
namespace Windows {

}
#endif
}