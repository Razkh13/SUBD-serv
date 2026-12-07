#pragma once
#include <string>
#include "HashMap.h"
#include "JSONParser.h"
using std::string;

struct Collection {
    string filepath;
    HashMap<string> map;
    int nextId = 1;

    Collection(const string& path);
    void load();
    void save();
    void insert(const string& docJson);
    void removeById(const string& id);
};