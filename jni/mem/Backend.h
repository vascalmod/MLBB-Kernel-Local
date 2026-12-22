#pragma once
#include <cstddef>
#include <cstdint>

// Memory backend seam (phase 1: kernel only; syscall engine lands in phase 2).
// Everything above here is backend-blind: ESP, auth, updater, blobs.

class IBackend {
public:
    virtual ~IBackend() = default;
    virtual const char* name() const = 0;
    virtual bool openDevice() = 0;                 // find/open the channel (driver node, ...)
    virtual bool attach(const char* package) = 0; // bind the target process
    virtual bool isAttached() const = 0;
    virtual bool read(uintptr_t address, void* buffer, size_t size) = 0;
    virtual bool write(uintptr_t address, const void* buffer, size_t size) = 0;
    virtual uintptr_t moduleBase(const char* library) = 0;
    virtual void conceal() {} // hide self; no-op where unsupported

    template <typename T>
    T read(uintptr_t addr) {
        T res{};
        if (read(addr, &res, sizeof(T))) return res;
        return {};
    }

    template <typename T>
    bool write(uintptr_t addr, const T& value) {
        return write(addr, &value, sizeof(T));
    }
};

class NullBackend final : public IBackend {
public:
    const char* name() const override { return "none"; }
    bool openDevice() override { return false; }
    bool attach(const char*) override { return false; }
    bool isAttached() const override { return false; }
    bool read(uintptr_t, void*, size_t) override { return false; }
    bool write(uintptr_t, const void*, size_t) override { return false; }
    uintptr_t moduleBase(const char*) override { return 0; }
};

inline IBackend* g_activeBackend = nullptr;

inline IBackend& activeBackend() {
    static NullBackend fallback;
    return g_activeBackend ? *g_activeBackend : fallback;
}
