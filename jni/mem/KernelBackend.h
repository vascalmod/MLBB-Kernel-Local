#pragma once
#include "Backend.h"
#include "../driver.hpp"

// Kernel engine: today's ioctl driver moved whole behind the seam.
// Phase 1 behavior is identical — only the call path changes.
class KernelBackend final : public IBackend {
public:
    const char* name() const override { return "kernel"; }
    bool openDevice() override { return m_drv.reinit(); }
    bool attach(const char* package) override {
        m_drv.initialize(const_cast<char*>(package));
        return m_drv.isInitialized();
    }
    bool isAttached() const override { return const_cast<KernelBackend*>(this)->m_drv.isInitialized(); }
    bool read(uintptr_t address, void* buffer, size_t size) override {
        return m_drv.read(address, buffer, size);
    }
    bool write(uintptr_t address, const void* buffer, size_t size) override {
        return m_drv.write(address, const_cast<void*>(buffer), size);
    }
    uintptr_t moduleBase(const char* library) override {
        return m_drv.get_module_base(const_cast<char*>(library));
    }
    void conceal() override { m_drv.hide_process(); }

private:
    c_driver m_drv;
};
