#pragma once
#include <string>
#include <atomic>
#include <pthread.h>
#include <dlfcn.h>
#include <sys/system_properties.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include "Configs.h"
#include "StrGuard.h"
#include "PanelConfig.h"

namespace TelegramReporter {

struct ReportPayload {
    char detection_type[64];
    char checkpoint[64];
    char device_name[64];
    char device_id[64];
    char app_version[16];
    char android_version[16];
    char cpu_arch[16];
    char action_taken[64];
    char affected_component[64];
    time_t timestamp;
};

static std::atomic<uint32_t> g_reportRateTs {0};
static pthread_mutex_t       g_reportMutex   = PTHREAD_MUTEX_INITIALIZER;

static const uint32_t kRateLimitSec = 60u;

static bool rateAllowed() {
    uint32_t now  = (uint32_t)time(nullptr);
    uint32_t last = g_reportRateTs.load(std::memory_order_acquire);
    if (now - last < kRateLimitSec) return false;
    return g_reportRateTs.compare_exchange_strong(last, now,
        std::memory_order_acq_rel, std::memory_order_relaxed);
}

static void* sendThread(void* arg) {
    ReportPayload* p = static_cast<ReportPayload*>(arg);

    char ts_buf[32];
    struct tm tm_info;
    localtime_r(&p->timestamp, &tm_info);
    strftime(ts_buf, sizeof(ts_buf), "%Y-%m-%d %H:%M:%S", &tm_info);

    char event_id_str[32];
    snprintf(event_id_str, sizeof(event_id_str), "NB-%08X", (uint32_t)p->timestamp);

    char body[2048];
    snprintf(body, sizeof(body),
        "\xF0\x9F\x9A\xA8 *TAMPER REPORT*\n"
        "\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\xE2\x80\x94\n"
        "\xF0\x9F\x94\x8D *Detection:* `%s`\n"
        "\xF0\x9F\x93\x8D *Checkpoint:* `%s`\n"
        "\xF0\x9F\x93\xB1 *Device:* `%s`\n"
        "\xF0\x9F\x86\x94 *Device ID:* `%s`\n"
        "\xF0\x9F\x8E\xAE *App Version:* `%s`\n"
        "\xF0\x9F\x93\xB2 *Android:* `%s`\n"
        "\xF0\x9F\x96\xA5 *CPU:* `%s`\n"
        "\xE2\x8F\xB0 *Timestamp:* `%s`\n"
        "\xF0\x9F\x86\x94 *Event ID:* `%s`\n"
        "\xF0\x9F\x94\xA7 *Component:* `%s`\n"
        "\xF0\x9F\x9B\x91 *Integrity:* `FAILED`\n"
        "\xE2\x9A\xA1 *Action:* `%s`",
        p->detection_type,
        p->checkpoint,
        p->device_name,
        p->device_id,
        p->app_version,
        p->android_version,
        p->cpu_arch,
        ts_buf,
        event_id_str,
        p->affected_component,
        p->action_taken
    );

    delete p;
    p = nullptr;

    std::string bot_token = SG_ENCRYPT(TGCFG_BOT_TOKEN);
    std::string owner_id  = SG_ENCRYPT(TGCFG_OWNER_ID);
    std::string url = SG_ENCRYPT("https://api.telegram.org/bot") + bot_token + SG_ENCRYPT("/sendMessage");
    StrGuard::zero_string(bot_token);

    auto url_encode = [](const char* src) -> std::string {
        std::string out;
        out.reserve(512);
        static const char hex[] = "0123456789ABCDEF";
        for (const unsigned char* q = (const unsigned char*)src; *q; ++q) {
            if ((*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z') ||
                (*q >= '0' && *q <= '9') ||
                *q == '-' || *q == '_' || *q == '.' || *q == '~') {
                out += (char)*q;
            } else {
                out += '%';
                out += hex[(*q >> 4) & 0xF];
                out += hex[*q & 0xF];
            }
        }
        return out;
    };

    std::string encoded_body = url_encode(body);
    std::string post_fields =
        std::string("chat_id=") + owner_id +
        "&parse_mode=Markdown" +
        "&text=" + encoded_body;

    {
        std::string _cl1 = PanelConfig::GetCurlLib();
        std::string _cl2 = PanelConfig::GetCurlLibAlt();
        void* curl_lib = dlopen(_cl1.c_str(), RTLD_NOW);
        StrGuard::zero_string(_cl1);
        if (!curl_lib) {
            curl_lib = dlopen(_cl2.c_str(), RTLD_NOW);
            StrGuard::zero_string(_cl2);
        } else {
            StrGuard::zero_string(_cl2);
        }
    if (curl_lib) {
        typedef void* (*t_init)();
        typedef int   (*t_setopt)(void*, int, ...);
        typedef int   (*t_perform)(void*);
        typedef void  (*t_cleanup)(void*);
        typedef void* (*t_slist_append)(void*, const char*);
        typedef void  (*t_slist_free)(void*);

        auto f_init         = (t_init)        dlsym(curl_lib, "curl_easy_init");
        auto f_setopt       = (t_setopt)       dlsym(curl_lib, "curl_easy_setopt");
        auto f_perform      = (t_perform)      dlsym(curl_lib, "curl_easy_perform");
        auto f_cleanup      = (t_cleanup)      dlsym(curl_lib, "curl_easy_cleanup");
        auto f_slist_append = (t_slist_append) dlsym(curl_lib, "curl_slist_append");
        auto f_slist_free   = (t_slist_free)   dlsym(curl_lib, "curl_slist_free_all");

        if (f_init && f_setopt && f_perform && f_cleanup && f_slist_append && f_slist_free) {
            void* curl = f_init();
            if (curl) {
                void* headers = nullptr;
                headers = f_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");

                f_setopt(curl, 10002, url.c_str());
                f_setopt(curl, 47,    1L);
                f_setopt(curl, 10015, post_fields.c_str());
                f_setopt(curl, 10023, headers);
                f_setopt(curl, 64,    0L);
                f_setopt(curl, 81,    0L);
                f_setopt(curl, 52,    1L);
                f_setopt(curl, 13,    15L);
                f_setopt(curl, 78,    10L);
                f_perform(curl);
                f_cleanup(curl);
                if (headers) f_slist_free(headers);
            }
        }
        dlclose(curl_lib);
    }
    }

    StrGuard::zero_string(url);
    StrGuard::zero_string(owner_id);

    return nullptr;
}

static void Dispatch(
    const char* detection_type,
    const char* checkpoint,
    const char* device_name,
    const char* device_id,
    const char* app_version,
    const char* android_version,
    const char* cpu_arch,
    const char* affected_component,
    const char* action_taken)
{
    if (!rateAllowed()) return;

    ReportPayload* payload = new (std::nothrow) ReportPayload{};
    if (!payload) return;

    strncpy(payload->detection_type,    detection_type,    sizeof(payload->detection_type) - 1);
    strncpy(payload->checkpoint,        checkpoint,        sizeof(payload->checkpoint) - 1);
    strncpy(payload->device_name,       device_name,       sizeof(payload->device_name) - 1);
    strncpy(payload->device_id,         device_id,         sizeof(payload->device_id) - 1);
    strncpy(payload->app_version,       app_version,       sizeof(payload->app_version) - 1);
    strncpy(payload->android_version,   android_version,   sizeof(payload->android_version) - 1);
    strncpy(payload->cpu_arch,          cpu_arch,          sizeof(payload->cpu_arch) - 1);
    strncpy(payload->affected_component,affected_component,sizeof(payload->affected_component) - 1);
    strncpy(payload->action_taken,      action_taken,      sizeof(payload->action_taken) - 1);
    payload->timestamp = time(nullptr);

    pthread_t tid;
    if (pthread_create(&tid, nullptr, sendThread, payload) == 0) {
        pthread_detach(tid);
    } else {
        delete payload;
    }
}

}
