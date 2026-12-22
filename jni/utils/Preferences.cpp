#include "Preferences.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

bool Preferences::save() {
    std::string data;
    try {
        data = preferences.dump(4);
    } catch (const json::exception&) {
        return false;
    }

    // Keep the old profile intact until the entire replacement is closed.
    std::string temp = FILE_NAME + ".tmp.XXXXXX";
    const int fd = mkstemp(temp.data());
    if (fd < 0) return false;
    size_t written = 0;
    while (written < data.size()) {
        const ssize_t n = write(fd, data.data() + written, data.size() - written);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        written += static_cast<size_t>(n);
    }
    const bool closed = close(fd) == 0;
    if (closed && written == data.size() && rename(temp.c_str(), FILE_NAME.c_str()) == 0)
        return true;
    unlink(temp.c_str());
    return false;
}
