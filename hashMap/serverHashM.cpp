#include "serverHashM.h"
#include <filesystem>
#include <vector>
#include "Operators.h"

namespace fs = std::filesystem;

namespace {
bool isSafeDbName(const std::string& name) {
    if (name.empty()) {
        return false;
    }
    for (char ch : name) {
        if (ch == '/' || ch == '\\' || ch == '.') {
            return false;
        }
    }
    return true;
}

int extractDocId(const JsonValue& doc, bool& ok) {
    ok = false;
    const JsonValue* idField = doc.get("_id");
    if (idField == nullptr || !idField->isNum()) {
        return 0;
    }
    ok = true;
    return static_cast<int>(idField->numberValue);
}
} 

DatabaseEngine::DatabaseEngine(std::string rootDir, Duration lockTimeout)
    : rootDir_(std::move(rootDir)), lockManager_(lockTimeout) {
    fs::create_directories(rootDir_);
}

Collection& DatabaseEngine::getOrLoadCollection(const std::string& dbName) {
    std::lock_guard<std::mutex> lock(collectionsMutex_);
    auto it = collections_.find(dbName);
    if (it != collections_.end()) {
        return it->second;
    }

    fs::path dbDir = fs::path(rootDir_) / dbName;
    fs::create_directories(dbDir);
    fs::path collPath = dbDir / "collection.json";

    auto [insertedIt, inserted] = collections_.emplace(
        std::piecewise_construct,
        std::forward_as_tuple(dbName),
        std::forward_as_tuple(collPath.string())
    );
    insertedIt->second.load();
    return insertedIt->second;
}

DbResponse DatabaseEngine::execute(const DbRequest& request) {
    if (!isSafeDbName(request.database)) {
        return DbResponse::error("Invalid database name");
    }

    if (request.operation == "insert") {
        return handleInsert(request);
    }
    if (request.operation == "find") {
        return handleFind(request);
    }
    if (request.operation == "delete") {
        return handleDelete(request);
    }

    return DbResponse::error("Unsupported operation: " + request.operation);
}

DbResponse DatabaseEngine::handleInsert(const DbRequest& request) {
    auto guard = lockManager_.acquireWriteLock(request.database);
    if (!guard.locked()) {
        return DbResponse::error("Lock timeout on write operation for database '" +
                                 request.database + "'");
    }

    Collection& col = getOrLoadCollection(request.database);
    std::vector<JsonValue> insertedDocs;
    insertedDocs.reserve(request.data.size());

    for (const auto& rawDoc : request.data) {
        JsonValue doc = rawDoc;
        if (!doc.isObj()) {
            return DbResponse::error("Document must be a JSON object");
        }

        const JsonValue* idField = doc.get("_id");
        int docId = 0;
        if (idField != nullptr) {
            if (!idField->isNum()) {
                return DbResponse::error("Field '_id' must be a number");
            }
            docId = static_cast<int>(idField->numberValue);
            if (docId >= col.nextId) {
                col.nextId = docId + 1;
            }
        } else {
            docId = col.nextId;
            ++col.nextId;
            doc.objectValue.insert(
                doc.objectValue.begin(),
                {"_id", JsonValue::makeNum(static_cast<double>(docId))}
            );
        }

        col.map.put(std::to_string(docId), toJsonString(doc));
        insertedDocs.push_back(doc);
    }

    col.save();
    return DbResponse::ok(
        "Inserted " + std::to_string(insertedDocs.size()) + " doc(s) into " + request.database,
        std::move(insertedDocs)
    );
}

DbResponse DatabaseEngine::handleFind(const DbRequest& request) {
    auto guard = lockManager_.acquireReadLock(request.database);
    if (!guard.locked()) {
        return DbResponse::error("Lock timeout on read operation for database '" +
                                 request.database + "'");
    }

    Collection& col = getOrLoadCollection(request.database);
    std::vector<JsonValue> matchedDocs;

    for (int i = 0; i < col.map.capacity; ++i) {
        for (Element<std::string>* n = col.map.hashmap[i]; n != nullptr; n = n->next) {
            JsonValue doc = JsonParser::parse(n->value);
            if (!request.hasQuery || matches(doc, request.query)) {
                matchedDocs.push_back(doc);
            }
        }
    }

    return DbResponse::ok(
        "Fetched " + std::to_string(matchedDocs.size()) + " doc(s) from " + request.database,
        std::move(matchedDocs)
    );
}

DbResponse DatabaseEngine::handleDelete(const DbRequest& request) {
    auto guard = lockManager_.acquireWriteLock(request.database);
    if (!guard.locked()) {
        return DbResponse::error("Lock timeout on delete operation for database '" +
                                 request.database + "'");
    }

    Collection& col = getOrLoadCollection(request.database);
    std::vector<std::string> keysToRemove;

    for (int i = 0; i < col.map.capacity; ++i) {
        for (Element<std::string>* n = col.map.hashmap[i]; n != nullptr; n = n->next) {
            JsonValue doc = JsonParser::parse(n->value);
            if (!request.hasQuery || matches(doc, request.query)) {
                bool ok = false;
                int idVal = extractDocId(doc, ok);
                keysToRemove.push_back(ok ? std::to_string(idVal) : n->key);
            }
        }
    }

    for (const auto& key : keysToRemove) {
        col.removeById(key);
    }

    if (!keysToRemove.empty()) {
        col.save();
    }

    return DbResponse::ok(
        "Deleted " + std::to_string(keysToRemove.size()) + " doc(s) from " + request.database
    );
}