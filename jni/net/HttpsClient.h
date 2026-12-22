#pragma once
#include <string>

// Minimal pinned-TLS JSON POST. Only module that touches the wire.
// *libcurl is statically linked (libs/arm64-v8a/libcurl.a); system CA dir + SPKI pin, no env proxy*

struct HttpResult {
    long code = 0;
    std::string body;
    std::string error;
};

class HttpsClient {
public:
    // POST JSON, pinned to kSpkiPin. Returns body even on HTTP 4xx (server error JSON).
    static HttpResult PostJson(const std::string& url, const std::string& body, int timeoutSec = 15);
    static HttpResult Get(const std::string& url, int timeoutSec = 10);
    static std::string LastError(); // transport-level detail for the last failed call
    // Stream download straight to file (auto-update payloads). True on HTTP 200 + full write.
    static bool Download(const std::string& url, const std::string& path, int timeoutSec = 120);
};
