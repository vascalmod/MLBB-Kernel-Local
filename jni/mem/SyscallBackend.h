#pragma once
#include "Backend.h"
#include <sys/types.h>

// Syscall engine: root-only, no driver flash. Reads via process_vm_readv,
// module base via /proc maps + ELF check. conceal() covers prctl only —
// no kernel hide exists here, and the CLI says so.
class SyscallBackend final : public IBackend {
public:
    const char* name() const override { return "syscall"; }
    bool openDevice() override; // root check
    bool attach(const char* package) override;
    bool isAttached() const override { return m_pid > 0; }
    bool read(uintptr_t address, void* buffer, size_t size) override;
    bool write(uintptr_t address, const void* buffer, size_t size) override;
    uintptr_t moduleBase(const char* library) override;
    void conceal() override;

private:
    pid_t m_pid = -1;
};
