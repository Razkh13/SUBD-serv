#include "CLI.h"
#include "HashMap.h"
#include "JSONParser.h"
#include "Operators.h"
#include "JSON.h"
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

int CLI::run(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Incorrect input.\n";
        return 1;
    }

    std::string dbDir = argv[1];
    std::string cmd = argv[2];
    fs::create_directories(dbDir);
    std::string collPath = dbDir + "/collection.json";

    if (cmd == "insert" && argc >= 4) {
        Collection c(collPath);
        c.load();
        c.insert(argv[3]);
    } else if (cmd == "find" && argc >= 4) {
        Collection c(collPath);
        c.load();
        JsonValue query = JsonParser::parse(argv[3]);

        std::cout << "[";
        bool first = true;

        for (int i = 0; i < c.map.capacity; ++i) {
            for (Element<std::string>* n = c.map.hashmap[i]; n; n = n->next) {
                JsonValue doc = JsonParser::parse(n->value);
                if (matches(doc, query)) {
                    if (!first) {
                        std::cout << ",";
                    }
                    std::cout << "\n  " << n->value;
                    first = false;
                }
            }
        }

        std::cout << "\n]\n";
    } else if (cmd == "delete" && argc >= 4) {
        Collection c(collPath);
        c.load();
        JsonValue query = JsonParser::parse(argv[3]);
        std::vector<std::string> toRemove;

        for (int i = 0; i < c.map.capacity; ++i) {
            for (Element<std::string>* n = c.map.hashmap[i]; n; n = n->next) {
                JsonValue doc = JsonParser::parse(n->value);
                if (matches(doc, query)) {
                    toRemove.push_back(n->key);
                }
            }
        }

        for (auto& id : toRemove) {
            c.removeById(id);
        }

        if (!toRemove.empty()) {
            c.save();
        }
        std::cout << toRemove.size() << " document(s) deleted.\n";
    } else {
        std::cout << "Unknown command: " << cmd << "\n";
    }

    return 0;
}