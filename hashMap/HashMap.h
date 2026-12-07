#pragma once
#include <string>
using std::string;

template<typename V>
struct Element {
    string key;
    V value;
    Element* next;
};

template<typename V>
struct HashMap {
    int capacity = 32;
    int realZanyto = 0;
    Element<V>** hashmap = nullptr;
    int maxNorm = 75;

    void init();
    int hash(const string& key) const;
    void realloc();
    void put(const string& key, const V& value);
    bool remove(const string& key);
    V* get(const string& key);
    void items();

    ~HashMap();
};