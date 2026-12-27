#pragma once

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <fcntl.h>
#include <sched.h>
#include <sys/file.h>
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace sandbox {

namespace fs = std::filesystem;

inline std::string expand_path(const std::string& p) {
    if (p.empty() || p[0] != '~') return p;
    const char* home = std::getenv("HOME");
    if (!home || *home == '\0') {
        throw std::runtime_error("HOME environment variable is not set");
    }
    std::string rest = (p.size() > 1 && p[1] == '/') ? p.substr(2) : p.substr(1);
    return (fs::path(home) / rest).lexically_normal().string();
}

namespace detail {

inline void write_proc_file(const char* path, const char* content) {
    int fd = ::open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        throw std::runtime_error(std::string("Failed to open ") + path + ": " + std::strerror(errno));
    }
    ssize_t len = static_cast<ssize_t>(std::strlen(content));
    ssize_t written = ::write(fd, content, len);
    int saved_errno = errno;
    ::close(fd);
    if (written != len) {
        throw std::runtime_error(std::string("Failed to write ") + path + ": " + std::strerror(saved_errno));
    }
}

inline int sys_pivot_root(const char* new_root, const char* put_old) {
    return static_cast<int>(::syscall(SYS_pivot_root, new_root, put_old));
}

struct LockGuard {
    int fd{-1};
    explicit LockGuard(const fs::path& lock_path) {
        fd = ::open(lock_path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
        if (fd < 0) {
            throw std::runtime_error("Failed to open sandbox lockfile: " + std::string(std::strerror(errno)));
        }
        if (::flock(fd, LOCK_EX) != 0) {
            int err = errno;
            ::close(fd);
            fd = -1;
            throw std::runtime_error("Failed to acquire sandbox lock: " + std::string(std::strerror(err)));
        }
    }
    ~LockGuard() {
        if (fd >= 0) {
            ::flock(fd, LOCK_UN);
            ::close(fd);
        }
    }
    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;
};

} // namespace detail

inline void sandbox(const std::string& raw_path, bool read_only = false) {
    const fs::path ws = fs::weakly_canonical(expand_path(raw_path));
    if (!fs::is_directory(ws)) {
        throw std::runtime_error("Workspace directory does not exist: " + ws.string());
    }

    const uid_t orig_uid = ::getuid();
    const gid_t orig_gid = ::getgid();

    // Prevent privilege escalation across the sandbox boundary.
    if (::prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
        throw std::runtime_error(std::string("prctl(PR_SET_NO_NEW_PRIVS) failed: ") + std::strerror(errno));
    }

    // Create unprivileged user + mount namespaces (no sudo required).
    if (::unshare(CLONE_NEWUSER | CLONE_NEWNS) != 0) {
        throw std::runtime_error(std::string("unshare failed: ") + std::strerror(errno));
    }

    // Map current UID/GID to root (0) inside the user namespace.
    detail::write_proc_file("/proc/self/setgroups", "deny\n");

    char map_buf[64];
    std::snprintf(map_buf, sizeof(map_buf), "0 %u 1\n", static_cast<unsigned>(orig_uid));
    detail::write_proc_file("/proc/self/uid_map", map_buf);

    std::snprintf(map_buf, sizeof(map_buf), "0 %u 1\n", static_cast<unsigned>(orig_gid));
    detail::write_proc_file("/proc/self/gid_map", map_buf);

    // Ensure mount events never propagate back to the host.
    if (::mount(nullptr, "/", nullptr, MS_REC | MS_PRIVATE, nullptr) != 0) {
        throw std::runtime_error(std::string("mount MS_PRIVATE failed: ") + std::strerror(errno));
    }

    const std::string ws_str = ws.string();

    // Serialize workspace mount setup across concurrent processes.
    detail::LockGuard lock(ws.parent_path() / ".sandbox.lock");

    // pivot_root requires new_root to be a mount point.
    if (::mount(ws_str.c_str(), ws_str.c_str(), nullptr, MS_BIND | MS_REC, nullptr) != 0) {
        throw std::runtime_error(std::string("bind mount workspace failed: ") + std::strerror(errno));
    }

    unsigned long remount_flags = MS_BIND | MS_REMOUNT | MS_REC | MS_NOSUID | MS_NODEV;
    if (read_only) {
        remount_flags |= MS_RDONLY;
    }
    if (::mount(nullptr, ws_str.c_str(), nullptr, remount_flags, nullptr) != 0) {
        throw std::runtime_error(std::string("remount flags failed: ") + std::strerror(errno));
    }

    // Per-PID directory to reduce collisions on put_old.
    const std::string old_name = ".old_root_" + std::to_string(::getpid());
    const fs::path old_root = ws / old_name;
    std::error_code ec;
    fs::create_directory(old_root, ec);

    if (::chdir(ws_str.c_str()) != 0) {
        throw std::runtime_error(std::string("chdir to workspace failed: ") + std::strerror(errno));
    }

    if (detail::sys_pivot_root(".", old_name.c_str()) != 0) {
        int err = errno;
        fs::remove(old_root, ec);
        throw std::runtime_error(std::string("pivot_root failed: ") + std::strerror(err));
    }

    if (::chdir("/") != 0) {
        throw std::runtime_error(std::string("chdir(/) failed: ") + std::strerror(errno));
    }

    const std::string put_old_abs = "/" + old_name;
    if (::umount2(put_old_abs.c_str(), MNT_DETACH) != 0) {
        throw std::runtime_error(std::string("umount2 put_old failed: ") + std::strerror(errno));
    }
    ::rmdir(put_old_abs.c_str());
}

} // namespace sandbox