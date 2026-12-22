#pragma once

#include "mem/Backend.h"

/*************************************************************/

template<typename TKey, typename TValue>
struct Dictionary
{
    struct Entry
    {
        int hashCode; 
        int next;
        TKey key;
        TValue value;
    };

    uintptr_t klass;
    uintptr_t monitor;
    uintptr_t buckets;
    uintptr_t entries;
    int count;
    int version;
    int freeList;
    int freeCount;
    uintptr_t comparer;
    uintptr_t keys;
    uintptr_t values;
    uintptr_t _syncRoot;

    int getCount() {
        return count;
    }

    TKey getKey(int index) {
        Entry entry = activeBackend().read<Entry>(entries + 0x20 + sizeof(Entry) * index);
        if(entry.hashCode > 0)
            return entry.key;
        return TKey();
    }
    
    TValue getValue(int index) {
        Entry entry = activeBackend().read<Entry>(entries + 0x20 + sizeof(Entry) * index);
        if(entry.hashCode > 0)
            return entry.value;
        return TValue();
    }

    TValue getValueByKey(const TKey& key) {
        
        if (count == 0)
            return TValue();

        if (!buckets || !entries)
            return TValue();

        int hashCode = std::hash<TKey>{}(key) & 0x7FFFFFFF;
        int bucketIndex = hashCode % activeBackend().read<int>(buckets + 0x18);

        int currentIndex = activeBackend().read<int>(buckets + 0x20 + (sizeof(int) * bucketIndex));
        while (currentIndex >= 0) {
            Entry entry = activeBackend().read<Entry>(entries + 0x20 + (sizeof(Entry) * currentIndex));
            if (entry.hashCode == hashCode && entry.key == key) {
                return entry.value;
            }
            currentIndex = entry.next;
        }

        return TValue();
    }

    bool ReadToBuffer(Entry *buffer, size_t _size = 0) {
        size_t __size = _size ? _size : count;
        return activeBackend().read(entries + 0x20, buffer, sizeof(Entry) * __size);
    }

    bool isValid() {
        return klass != 0;
    }

};

/*************************************************************/

template<typename T>
struct List
{
public:
    inline int getSize() const    { return _size; }
    inline int getVersion() const { return _version; }
    inline uintptr_t get() { return _items; }
    inline bool isValid() { return _items != 0; }

    inline T getItem(int i) {
        return activeBackend().read<T>(_items + 0x20 + i * sizeof(T));
    }

    bool ReadToBuffer(T *buffer, size_t size = 0) {
        size_t __size = size ? size : _size;
        return activeBackend().read(_items + 0x20, (void *) buffer, sizeof(T) * __size);
    }

private:
    uintptr_t clazz;
    uintptr_t monitor;
    uintptr_t _items;
    int      _size;
    int      _version;
};
