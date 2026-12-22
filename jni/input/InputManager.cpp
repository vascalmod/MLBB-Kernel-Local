#include "InputManager.h"

#include <android/log.h>
#include <linux/input.h>
#include <sys/epoll.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <cerrno>
#include <cstring>

#define LOG_TAG "VascalLOG"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static bool DeviceHasVolumeKeys(int fd) {
    uint8_t key_bits[KEY_MAX / 8 + 1] = {};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits) < 0)
        return false;

    bool hasVolUp = (key_bits[KEY_VOLUMEUP / 8] >> (KEY_VOLUMEUP % 8)) & 1;
    bool hasVolDown = (key_bits[KEY_VOLUMEDOWN / 8] >> (KEY_VOLUMEDOWN % 8)) & 1;
    return hasVolUp || hasVolDown;
}

InputManager& InputManager::Get() {
    static InputManager instance;
    return instance;
}

InputManager::~InputManager() {
    Shutdown();
}

bool InputManager::Initialize() {
    if (m_Initialized.load(std::memory_order_relaxed))
        return true;

    m_EpollFd = epoll_create1(0);
    if (m_EpollFd < 0) {
        LOGE("InputManager: epoll_create1 failed: %s", strerror(errno));
        return false;
    }

    ScanDevices();

    if (m_Devices.empty()) {
        LOGI("InputManager: no volume key devices found");
        close(m_EpollFd);
        m_EpollFd = -1;
        return false;
    }

    m_Running.store(true, std::memory_order_release);
    m_Initialized.store(true, std::memory_order_release);

    m_LastVolUpTime = std::chrono::steady_clock::now();
    m_LastVolDownTime = std::chrono::steady_clock::now();

    m_Thread = std::thread(&InputManager::EventLoop, this);

    LOGI("InputManager: initialized with %zu device(s)", m_Devices.size());
    return true;
}

void InputManager::Shutdown() {
    m_Running.store(false, std::memory_order_release);
    if (m_Thread.joinable())
        m_Thread.join();

    for (auto& dev : m_Devices) {
        if (dev.fd >= 0) {
            close(dev.fd);
            dev.fd = -1;
        }
    }
    m_Devices.clear();

    if (m_EpollFd >= 0) {
        close(m_EpollFd);
        m_EpollFd = -1;
    }

    m_Initialized.store(false, std::memory_order_release);
}

void InputManager::ScanDevices() {
    struct stat st;
    if (stat("/dev/input", &st) != 0 || !S_ISDIR(st.st_mode)) {
        LOGE("InputManager: /dev/input does not exist");
        return;
    }

    DIR* dir = opendir("/dev/input");
    if (!dir) {
        LOGE("InputManager: failed to open /dev/input: %s", strerror(errno));
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;
        if (name.find("event") == std::string::npos)
            continue;

        std::string devicePath = "/dev/input/" + name;
        int fd = open(devicePath.c_str(), O_RDONLY | O_NONBLOCK);
        if (fd < 0)
            continue;

        if (!DeviceHasVolumeKeys(fd)) {
            close(fd);
            continue;
        }

        uint8_t key_bits[KEY_MAX / 8 + 1] = {};
        ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits);

        DeviceInfo dev;
        dev.fd = fd;
        dev.path = devicePath;
        dev.hasVolUp = (key_bits[KEY_VOLUMEUP / 8] >> (KEY_VOLUMEUP % 8)) & 1;
        dev.hasVolDown = (key_bits[KEY_VOLUMEDOWN / 8] >> (KEY_VOLUMEDOWN % 8)) & 1;

        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.ptr = nullptr;
        ev.data.fd = fd;

        if (epoll_ctl(m_EpollFd, EPOLL_CTL_ADD, fd, &ev) < 0) {
            LOGE("InputManager: epoll_ctl ADD failed for %s: %s",
                 devicePath.c_str(), strerror(errno));
            close(fd);
            continue;
        }

        m_Devices.push_back(dev);
        LOGI("InputManager: added device %s (volUp=%d volDown=%d)",
             devicePath.c_str(), dev.hasVolUp, dev.hasVolDown);
    }

    closedir(dir);
}

void InputManager::EventLoop() {
    struct epoll_event events[MAX_EVENTS];
    struct input_event ie;

    while (m_Running.load(std::memory_order_relaxed)) {
        int nfds = epoll_wait(m_EpollFd, events, MAX_EVENTS, EPOLL_TIMEOUT_MS);
        if (nfds < 0) {
            if (errno == EINTR)
                continue;
            LOGE("InputManager: epoll_wait error: %s", strerror(errno));
            break;
        }

        for (int i = 0; i < nfds; i++) {
            if (!(events[i].events & EPOLLIN))
                continue;

            int fd = events[i].data.fd;

            while (true) {
                ssize_t n = read(fd, &ie, sizeof(ie));
                if (n == (ssize_t)sizeof(ie)) {
                    if (ie.type != EV_KEY || ie.value != 1)
                        continue;

                    auto now = std::chrono::steady_clock::now();

                    if (ie.code == KEY_VOLUMEUP && m_VolUpCallback) {
                        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                            now - m_LastVolUpTime).count();
                        if (elapsed >= DEBOUNCE_MS) {
                            m_LastVolUpTime = now;
                            m_VolUpCallback();
                        }
                    }

                    if (ie.code == KEY_VOLUMEDOWN && m_VolDownCallback) {
                        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                            now - m_LastVolDownTime).count();
                        if (elapsed >= DEBOUNCE_MS) {
                            m_LastVolDownTime = now;
                            m_VolDownCallback();
                        }
                    }
                } else if (n < 0 && errno == EAGAIN) {
                    break;
                } else if (n == 0) {
                    break;
                } else {
                    if (n < 0 && errno != EINTR)
                        LOGE("InputManager: read error on fd %d: %s", fd, strerror(errno));
                    break;
                }
            }
        }
    }
}
