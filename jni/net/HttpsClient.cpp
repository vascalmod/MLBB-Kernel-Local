#include "HttpsClient.h"
#include "CaBundle.h"
#include "../auth/Trust.h"
#include <curl/curl.h>

// Bundled Mozilla CA store via memory blob (old project's proven pattern —
// no tmp file, no selinux writes). System dir feeds curl alongside it.
static struct curl_blob g_caBlob = {(void*)kCaBundle, kCaBundleLen, CURL_BLOB_COPY};

// Pin set: leaf + Google WR1 intermediate + GTS Root R1 + GlobalSign Root.
// Vercel serves rotating leafs per edge colo — intermediates/roots hold for years.
// Any match passes. AY-encrypted at rest (see auth/Trust.h).
// *CURLOPT_PINNEDPUBLICKEY exists in curl >= 7.44; our static lib is newer — verify at link*

static size_t WriteSink(void* p, size_t s, size_t n, void* u) {
    auto* out = static_cast<std::string*>(u);
    out->append(static_cast<char*>(p), s * n);
    return s * n;
}

static std::string g_lastError;

std::string HttpsClient::LastError() {
    return g_lastError;
}

static HttpResult Perform(const std::string& url, const std::string& body, bool post, int timeoutSec) {
    HttpResult r;
    CURL* c = curl_easy_init();
    if (!c) {
        r.error = "curl_init";
        return r;
    }
    struct curl_slist* hdrs = nullptr;
    hdrs = curl_slist_append(hdrs, "Content-Type: application/json");
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    if (post) {
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)body.size());
    }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, WriteSink);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &r.body);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(c, CURLOPT_CAPATH, "/system/etc/security/cacerts");
    curl_easy_setopt(c, CURLOPT_CAINFO_BLOB, &g_caBlob);
    std::string pins = Trust::Pins();
    curl_easy_setopt(c, CURLOPT_PINNEDPUBLICKEY, pins.c_str());
    curl_easy_setopt(c, CURLOPT_TIMEOUT, timeoutSec);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    CURLcode cc = curl_easy_perform(c);
    if (cc != CURLE_OK) {
        r.error = curl_easy_strerror(cc);
        g_lastError = r.error;
    } else {
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &r.code);
        if (r.code != 200) g_lastError = "http_" + std::to_string(r.code);
    }
    curl_slist_free_all(hdrs);
    curl_easy_cleanup(c);
    return r;
}

HttpResult HttpsClient::PostJson(const std::string& url, const std::string& body, int timeoutSec) {
    return Perform(url, body, true, timeoutSec);
}

HttpResult HttpsClient::Get(const std::string& url, int timeoutSec) {
    return Perform(url, "", false, timeoutSec);
}

bool HttpsClient::Download(const std::string& url, const std::string& path, int timeoutSec) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    CURL* c = curl_easy_init();
    if (!c) {
        fclose(f);
        return false;
    }
    long code = 0;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
    curl_easy_setopt(c, CURLOPT_CAPATH, "/system/etc/security/cacerts");
    curl_easy_setopt(c, CURLOPT_CAINFO_BLOB, &g_caBlob);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, timeoutSec);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L); // storage URLs redirect
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 3L);
    CURLcode cc = curl_easy_perform(c);
    if (cc == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    else g_lastError = curl_easy_strerror(cc);
    curl_easy_cleanup(c);
    fclose(f);
    return cc == CURLE_OK && code == 200;
}
