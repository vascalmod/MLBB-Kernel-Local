#ifndef GAMEHELPER_UTILS_H
#define GAMEHELPER_UTILS_H

#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <cstdlib>
#include <sys/system_properties.h>
#include <ctime>
#include <string>
#include <jni.h>
#include <random>
#include <algorithm>
#include "obfuscate.h"

inline bool isStartWith(const std::string &str, const char *check) {
    return (str.rfind(check, 0) == 0);
}

inline bool isEqual(char *s1, const char *s2) {
    return (strcmp(s1, s2) == 0);
}

inline bool isEqual(const std::string &s1, const char *check) {
    std::string s2(check);
    return (s1 == s2);
}

inline bool isEqual(const std::string &s1, const std::string &s2) {
    return (s1 == s2);
}

inline bool isContain(const std::string &str, const std::string &check) {
    size_t found = str.find(check);
    return (found != std::string::npos);
}

inline void trimStr(std::string &str) {
    str.erase(std::remove(str.begin(), str.end(), ' '), str.end());
}

inline std::string getSystemProperty(const char *name) {
    char tmp[PROP_VALUE_MAX]{0};
    __system_property_get(name, tmp);
    return tmp;
}

/*inline std::string getLanguage() {
    return getSystemProperty("persist.sys.locale");
}*/

inline bool getLocalLanguageIsCN() {
    std::string strs[] = {
            getSystemProperty("persist.sys.locale"),
            getSystemProperty("ro.product.locale"),
            getSystemProperty("persist.sys.country"),
            getSystemProperty("persist.sys.language"),
    };
    return std::any_of(std::begin(strs), std::end(strs), [](const std::string &str) {
        return isContain(str, "zh") || isContain(str, "CN");
    });
}

inline int getAndroidSDKLevel() {
    return std::stoi(getSystemProperty("ro.build.version.sdk"));
}

inline size_t ReadFile(const char *path, void *buff, size_t size) {
    int fd = open(path, O_RDONLY);
    if (fd > 0) {
        auto len = read(fd, buff, size);
        close(fd);
        return len;
    }
    return 0;
}

inline std::string ReadFile(const std::string &path) {
    std::string str;
    int fd = open(path.c_str(), O_RDONLY);
    if (fd > 0) {
        char buff[4096]{0};
        ssize_t len;
        while ((len = read(fd, buff, sizeof(buff))) > 0) {
            str.append(buff, len);
        }
        close(fd);
    }
    return str;
}

inline size_t WriteFile(const char *path, void *buff, size_t size) {
    int fd = open(path, O_WRONLY | O_CREAT, 0666);
    if (fd > 0) {
        auto len = write(fd, buff, size);
        close(fd);
        return len;
    }
    return 0;
}

inline size_t WriteFile(const std::string &path, const std::string &str) {
    return WriteFile(path.c_str(), (void *) str.c_str(), str.size());
}

inline void genRandomString(char *string, int length) {
    int flag, i;
    srand((unsigned) time(NULL) + length);
    for (i = 0; i < length - 1; i++) {
        flag = rand() % 3;
        switch (flag) {
            case 0:
                string[i] = 'A' + rand() % 26;
                break;
            case 1:
                string[i] = 'a' + rand() % 26;
                break;
            case 2:
                string[i] = '0' + rand() % 10;
                break;
            default:
                string[i] = 'x';
                break;
        }
    }
    string[length - 1] = '\0';
}

inline std::string getRandomString(int length) {
    std::string str;
    srand((unsigned) time(NULL) + length);
    for (int i = 0; i < length - 1; i++) {
        switch (rand() % 3) {
            case 0:
                str += 'A' + rand() % 26;
                break;
            case 1:
                str += 'a' + rand() % 26;
                break;
            case 2:
                str += '0' + rand() % 10;
                break;
            default:
                str += 'x';
                break;
        }
    }
    return str;
}

inline void genRandomStringLetter(char *string, int length) {
    int flag, i;
    srand((unsigned) time(NULL) + length);
    for (i = 0; i < length - 1; i++) {
        flag = rand() % 3;
        switch (flag) {
            case 0:
                string[i] = 'A' + rand() % 26;
                break;
            case 1:
                string[i] = 'a' + rand() % 26;
                break;
            default:
                string[i] = 'x';
                break;
        }
    }
    string[length - 1] = '\0';
}

inline std::string getRandomStringLetter(int length) {
    std::string str;
    int flag, i;
    srand((unsigned) time(NULL) + length);
    for (i = 0; i < length - 1; i++) {
        flag = rand() % 3;
        switch (flag) {
            case 0:
                str += 'A' + rand() % 26;
                break;
            case 1:
                str += 'a' + rand() % 26;
                break;
            default:
                str += 'x';
                break;
        }
    }
    return str;
}


inline uint8_t *FindBytes(const uint8_t *dest, size_t dest_n, const uint8_t *src, size_t src_n) {
    for (int i = 0; i < dest_n - src_n; ++i) {
        size_t j = 0;
        while (j < src_n && dest[i + j] == src[j]) {
            j++;
        }
        if (j == src_n) {
            return (uint8_t *) (dest + i);
        }
    }
    return nullptr;
}

inline bool isFileExist(const char *name) {
    if (access(name, F_OK) == 0) {
        return true;
    }
    return false;
}

inline bool isAlphaNumericString(const char *str) {
    while (*str) {
        if (!isalnum(*str)) {
            return false;
        }
        str++;
    }
    return true;
}


inline std::string getJString(JNIEnv *env, jstring jstr) {
    if (jstr == nullptr || env == nullptr) {
        return {};
    }
    const char *cstr = env->GetStringUTFChars(jstr, nullptr);
    std::string str(cstr);
    env->ReleaseStringUTFChars(jstr, cstr);
    return str;
}

inline int getRandomNumber(int minNumber, int maxNumber) {
    std::random_device rd;  // 随机设备，用于生成种子
    std::mt19937 gen(rd());  // Mersenne Twister 随机数引擎，可以替换为其他引擎
    std::uniform_int_distribution<int> distribution(minNumber, maxNumber);
    return distribution(gen);
}

inline std::vector<std::string> split(const std::string &s, const char &delim = ' ') {
    std::vector<std::string> tokens;
    size_t lastPos = s.find_first_not_of(delim, 0);
    size_t pos = s.find(delim, lastPos);
    while (lastPos != std::string::npos) {
        tokens.emplace_back(s.substr(lastPos, pos - lastPos));
        lastPos = s.find_first_not_of(delim, pos);
        pos = s.find(delim, lastPos);
    }
    return tokens;
};

/*template<typename T>
inline auto split_impl(std::string_view s, std::string_view delims) {
    std::vector<T> result;
    size_t base = 0;
    size_t found;
    while (true) {
        found = s.find_first_of(delims, base);
        result.emplace_back(s.substr(base, found - base));
        if (found == std::string::npos)
            break;
        base = found + 1;
    }
    return result;
}

inline std::vector<std::string> split(std::string_view s, std::string_view delims) {
    return split_impl<std::string>(s, delims);
}

inline std::vector<std::string_view> split_view(std::string_view s, std::string_view delims) {
    return split_impl<std::string_view>(s, delims);
}*/

/*inline char *getAppDataPath() {
    static char param[128];
    if (param[0] != 0)
        return param;
    uid_t uid = getuid();
    uint32_t userId = uid / 100000;
    if (userId == 0) {
        sprintf(param, "/data/data/%s/", getprogname());
    } else {
        snprintf(param, sizeof(param), "/data/user/%d/%s/", userId, getprogname());
    }
    return param;
}*/

inline uintptr_t findLibrary(const char *libName) {
    char fileName[0xFF] = {0};
    char buffer[1024] = {0};

    FILE *fp = NULL;
    uintptr_t address = 0;
    sprintf(fileName, "/proc/self/maps");
    fp = fopen(fileName, "rt");
    if(fp == NULL) {
        goto done;
    }

    while (fgets(buffer, sizeof(buffer), fp)){
        if(strstr(buffer, libName)) {
            address = strtoul(buffer, nullptr, 16);
            goto done;
        }
    }
    

    done:
    if(fp) {
        fclose(fp);
    }
    return address;
}

inline char *getDeviceID() {

    char *ret = (char *) malloc(32);
    char prop_desc[PROP_VALUE_MAX];
    char prop_finger[PROP_VALUE_MAX];
    char prop_brand[PROP_VALUE_MAX];
    char prop_device[PROP_VALUE_MAX];
    char prop_increm[PROP_VALUE_MAX];
    char prop_platform[PROP_VALUE_MAX];
    __system_property_get("ro.build.description", prop_desc);
    __system_property_get("ro.system.build.fingerprint", prop_finger);
    __system_property_get("ro.product.system.brand", prop_brand);
    __system_property_get("ro.product.system.device", prop_device);
    __system_property_get("ro.build.version.incremental", prop_increm);
    __system_property_get("ro.board.platform", prop_platform);
    int ints = 8;
    int a1 = strlen(prop_desc) * ints;
    int a2 = strlen(prop_finger) % ints;
    int a3 = strlen(prop_brand) - ints;
    int a4 = strlen(prop_device) % ints;
    int a5 = strlen(prop_increm) + ints;
    int a6 = strlen(prop_platform) * ints;

    snprintf(ret, 32, "%d%d%d%d%d%d", a1, a2, a3, a4, a5, a6);
    
    return ret;
}

inline int utf16_to_utf8(const char16_t* src, char* dst, size_t dst_size)
{
    char* out = dst;
    size_t remaining = dst_size;

    for (size_t i = 0; src[i]; i++) {
        uint32_t codepoint = src[i];

        // Handle surrogate pair
        if (codepoint >= 0xD800 && codepoint <= 0xDBFF) {
            uint32_t high = codepoint - 0xD800;
            uint32_t low  = src[i+1] - 0xDC00;
            codepoint = (high << 10) + low + 0x10000;
            i++; // consumed low surrogate
        }

        // Encode to UTF-8
        if (codepoint <= 0x7F) {
            if (remaining < 1) return -1;
            *out++ = (char)codepoint;
            remaining -= 1;
        } else if (codepoint <= 0x7FF) {
            if (remaining < 2) return -1;
            *out++ = (char)(0xC0 | ((codepoint >> 6) & 0x1F));
            *out++ = (char)(0x80 | (codepoint & 0x3F));
            remaining -= 2;
        } else if (codepoint <= 0xFFFF) {
            if (remaining < 3) return -1;
            *out++ = (char)(0xE0 | ((codepoint >> 12) & 0x0F));
            *out++ = (char)(0x80 | ((codepoint >> 6) & 0x3F));
            *out++ = (char)(0x80 | (codepoint & 0x3F));
            remaining -= 3;
        } else {
            if (remaining < 4) return -1;
            *out++ = (char)(0xF0 | ((codepoint >> 18) & 0x07));
            *out++ = (char)(0x80 | ((codepoint >> 12) & 0x3F));
            *out++ = (char)(0x80 | ((codepoint >> 6) & 0x3F));
            *out++ = (char)(0x80 | (codepoint & 0x3F));
            remaining -= 4;
        }
    }

    if (remaining < 1) return -1;
    *out = '\0';
    return (int)(out - dst); // number of bytes written
}

inline uintptr_t string2Offset(const char *c) {
    int base = 16;
    // See if this function catches all possibilities.
    // If it doesn't, the function would have to be amended
    // whenever you add a combination of architecture and
    // compiler that is not yet addressed.
    static_assert(sizeof(uintptr_t) == sizeof(unsigned long)
                  || sizeof(uintptr_t) == sizeof(unsigned long long),
                  "Please add string to handle conversion for this architecture.");

    // Now choose the correct function ...
    if (sizeof(uintptr_t) == sizeof(unsigned long)) {
        return strtoul(c, nullptr, base);
    }

    // All other options exhausted, sizeof(uintptr_t) == sizeof(unsigned long long))
    return strtoull(c, nullptr, base);
}

#endif