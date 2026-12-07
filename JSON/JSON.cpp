#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include "JSON.h"

Collection::Collection(const std::string& path) : filepath(path), nextId(1) {
    map.init();
}

void Collection::load() {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return;
    }

    std::string fileContent((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
    if (fileContent.empty()) {
        return;
    }

    JsonValue rootDoc = JsonParser::parse(fileContent);
    if (!rootDoc.isObj()) {
        return;
    }

    for (const auto& entry : rootDoc.objectValue) {
        map.put(entry.first, toJsonString(entry.second));
        try {
            int parsedId = std::stoi(entry.first);
            if (parsedId >= nextId) {
                nextId = parsedId + 1;
            }
        } catch (...) {
        }
    }
}

void Collection::save() {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return;
    }

    file << "{\n";
    bool isFirstEntry = true;

    for (int bucketIndex = 0; bucketIndex < map.capacity; ++bucketIndex) {
        for (Element<std::string>* element = map.hashmap[bucketIndex];
             element != nullptr;
             element = element->next) {
            if (!isFirstEntry) {
                file << ",\n";
            }
            file << "  \"" << element->key << "\": " << element->value;
            isFirstEntry = false;
        }
    }

    file << "\n}\n";
}

void Collection::insert(const std::string& docJson) {
    JsonValue document = JsonParser::parse(docJson);
    if (!document.isObj()) {
        std::cout << "Document should be JSON.\n";
        return;
    }

    const JsonValue* idField = document.get("_id");
    int documentId = 0;

    if (idField != nullptr) {
        if (!idField->isNum()) {
            std::cout << "Error: '_id' must be a number.\n";
            return;
        }
        documentId = static_cast<int>(idField->numberValue);
        if (documentId >= nextId) {
            nextId = documentId + 1;
        }
    } else {
        documentId = nextId;
        ++nextId;
        document.objectValue.insert(
            document.objectValue.begin(),
            {"_id", JsonValue::makeNum(documentId)}
        );
    }

    map.put(std::to_string(documentId), toJsonString(document));
    save();
    std::cout << "Document inserted successfully.\n";
}

void Collection::removeById(const std::string& id) {
    map.remove(id);
}