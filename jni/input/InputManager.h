#ifndef NAZG_MOD_INPUTMANAGER_H
#define NAZG_MOD_INPUTMANAGER_H

#include <atomic>
#include <thread>
#include <chrono>
#include <functional>
#include <vector>
#include <string>
#include <cstdint>

class InputManager {
public:
    using KeyCallback = std::function<void()>;

    static InputManager& Get();

    bool Initialize();
    void Shutdown();
    bool IsRunning() const { return m_Running.load(std::memory_order_relaxed); }
    bool IsInitialized() const { return m_Initialized.load(std::memory_order_relaxed); }

    void SetVolumeUpCallback(KeyCallback cb) { m_VolUpCallback = std::move(cb); }
    void SetVolumeDownCallback(KeyCallback cb) { m_VolDownCallback = std::move(cb); }

    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;

private:
    InputManager() = default;
    ~InputManager();

    struct DeviceInfo {
        int fd = -1;
        std::string path;
        bool hasVolUp = false;
        bool hasVolDown = false;
    };

    void ScanDevices();
    void EventLoop();

    std::vector<DeviceInfo> m_Devices;
    int m_EpollFd = -1;
    std::thread m_Thread;
    std::atomic<bool> m_Running{false};
    std::atomic<bool> m_Initialized{false};

    KeyCallback m_VolUpCallback;
    KeyCallback m_VolDownCallback;

    std::chrono::steady_clock::time_point m_LastVolUpTime;
    std::chrono::steady_clock::time_point m_LastVolDownTime;

    static constexpr int DEBOUNCE_MS = 300;
    static constexpr int EPOLL_TIMEOUT_MS = 200;
    static constexpr int MAX_EVENTS = 16;
    static constexpr int KEY_SCANCODE_VOLUMEUP = 115;
    static constexpr int KEY_SCANCODE_VOLUMEDOWN = 114;
};

#endif
