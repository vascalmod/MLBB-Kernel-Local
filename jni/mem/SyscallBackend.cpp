#include "SyscallBackend.h"
#include "../driver.hpp" // getPID
#include <cstdio>
#include <cstring>
#include <cinttypes>
#include <string>
#include <unistd.h>
#include <libgen.h>
#include <sys/uio.h>
#include <sys/syscall.h>
#include <sys/prctl.h>

#ifndef PR_SET_PTRACER
#define PR_SET_PTRACER 0x59616d61
#endif

#if defined(__aarch64__)
#define PVM_READV_SYSCALL 270
#define PVM_WRITEV_SYSCALL 271
#elif defined(__arm__)
#define PVM_READV_SYSCALL 376
#define PVM_WRITEV_SYSCALL 377
#else
#define PVM_READV_SYSCALL 270
#define PVM_WRITEV_SYSCALL 271
#endif

bool SyscallBackend::openDevice() {
    return getuid() == 0; // nothing to open — root is the whole channel
}

bool SyscallBackend::attach(const char* package) {
    if (!package) return false;
    char pkg[256] = {};
    strncpy(pkg, package, sizeof(pkg) - 1);
    m_pid = getPID(pkg);
    return m_pid > 0;
}

bool SyscallBackend::read(uintptr_t address, void* buffer, size_t size) {
    if (m_pid < 10 || !buffer || !size) return false;
    struct iovec local[1];
    struct iovec remote[1];
    local[0].iov_base = buffer;
    local[0].iov_len = size;
    remote[0].iov_base = reinterpret_cast<void*>(address);
    remote[0].iov_len = size;
    ssize_t n = syscall(PVM_READV_SYSCALL, m_pid, local, 1, remote, 1, 0);
    return n == static_cast<ssize_t>(size);
}

bool SyscallBackend::write(uintptr_t address, const void* buffer, size_t size) {
    if (m_pid < 10 || !buffer || !size) return false;
    struct iovec local[1];
    struct iovec remote[1];
    local[0].iov_base = const_cast<void*>(buffer);
    local[0].iov_len = size;
    remote[0].iov_base = reinterpret_cast<void*>(address);
    remote[0].iov_len = size;
    ssize_t n = syscall(PVM_WRITEV_SYSCALL, m_pid, local, 1, remote, 1, 0);
    return n == static_cast<ssize_t>(size);
}

uintptr_t SyscallBackend::moduleBase(const char* library) {
    uintptr_t base = 0;
    if (m_pid <= 0 || !library) return base;
    char mapPath[64] = {};
    snprintf(mapPath, sizeof(mapPath), "/proc/%d/maps", m_pid);
    FILE* f = fopen(mapPath, "r");
    if (!f) return base;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        uintptr_t tmpBase = 0, tmpEnd = 0;
        char perms[5] = {};
        char name[256] = {};
        if (sscanf(line, "%" SCNxPTR "-%" SCNxPTR " %4s %*s %*s %*s %255s", &tmpBase, &tmpEnd, perms,
                   name) > 0) {
            if (strcmp(basename(name), library) != 0) continue;
            if (perms[0] != 'r' || perms[3] != 'p') continue;
            unsigned char magic[4] = {};
            if (!read(tmpBase, magic, sizeof(magic))) continue;
            if (magic[0] == 0x7F && magic[1] == 'E' && magic[2] == 'L' && magic[3] == 'F') base = tmpBase;
        }
    }
    fclose(f);
    return base;
}

void SyscallBackend::conceal() {
    prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
    prctl(PR_SET_NAME, "surfaceflinger", 0, 0, 0);
    prctl(PR_SET_PTRACER, 0, 0, 0, 0);
    // No kernel hide on this engine — CLI states it at selection.
}
