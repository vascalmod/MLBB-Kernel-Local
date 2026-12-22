#include "OffsetStore.h"

OffsetStore& OffsetStore::I() {
    static OffsetStore s;
    return s;
}

void OffsetStore::Apply(const OffsetTable& t) {
    std::map<std::string, uint64_t> next;
    for (auto& [k, v] : t.values) {
        uint64_t n = (uint64_t)strtoull(v.c_str(), nullptr, 0);
        if (n) next[k] = n; // skip garbage, keep compiled default
    }
    std::lock_guard<std::mutex> l(mu_);
    for (auto& [k, v] : next) table_[k] = v;
}

size_t OffsetStore::Count() const {
    std::lock_guard<std::mutex> l(mu_);
    return table_.size();
}
