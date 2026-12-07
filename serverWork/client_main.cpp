#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "JSONParser.h"
#include "ServerPartJSON.h"
#include "client.h"

namespace {

std::string normalizeSingleQuotesToJson(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    bool inDouble = false;
    bool inSingle = false;
    bool escaped = false;

    for (std::size_t i = 0; i < input.size(); ++i) {
        char ch = input[i];
        if (escaped) {
            out.push_back(ch);
            escaped = false;
            continue;
        }
        if (ch == '\\') {
            escaped = true;
            out.push_back(ch);
            continue;
        }
        if (!inSingle && ch == '"') {
            inDouble = !inDouble;
            out.push_back(ch);
            continue;
        }
        if (!inDouble && ch == '\'') {
            inSingle = !inSingle;
            out.push_back('"');
            continue;
        }
        out.push_back(ch);
    }
    return out;
}

std::string trimLine(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() &&
           (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start &&
           (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

bool splitCommandLine(const std::string& line,
                      std::string& outOp,
                      std::string& outJsonPart) {
    std::string trimmed = trimLine(line);
    if (trimmed.empty()) {
        return false;
    }

    std::size_t spacePos = trimmed.find(' ');
    std::string rawOp = (spacePos == std::string::npos)
                            ? trimmed
                            : trimmed.substr(0, spacePos);

    outOp.clear();
    for (char ch : rawOp) {
        if (ch >= 'A' && ch <= 'Z') {
            outOp.push_back(static_cast<char>(ch - 'A' + 'a'));
        } else {
            outOp.push_back(ch);
        }
    }

    if (spacePos == std::string::npos) {
        outJsonPart.clear();
    } else {
        outJsonPart = trimLine(trimmed.substr(spacePos + 1));
    }
    return true;
}

bool buildRequestFromCommand(const std::string& dbName,
                             const std::string& commandLine,
                             DbRequest& outReq,
                             std::string& outErr) {
    std::string op;
    std::string payload;
    if (!splitCommandLine(commandLine, op, payload)) {
        outErr = "Empty command";
        return false;
    }

    if (op != "insert" && op != "find" && op != "delete") {
        outErr = "Unknown operation: " + op + " (expected INSERT, FIND, or DELETE)";
        return false;
    }

    if (payload.empty()) {
        if (op == "find" || op == "delete") {
            payload = "{}";
        } else {
            outErr = "INSERT requires document or array of documents";
            return false;
        }
    }

    std::string normalized = normalizeSingleQuotesToJson(payload);
    JsonValue parsed = JsonParser::parse(normalized);

    outReq = DbRequest{};
    outReq.database = dbName;
    outReq.operation = op;

    if (op == "insert") {
        if (parsed.isArr()) {
            if (parsed.arrayValue.empty()) {
                outErr = "INSERT array must not be empty";
                return false;
            }
            for (const auto& item : parsed.arrayValue) {
                if (!item.isObj()) {
                    outErr = "Each INSERT item must be a JSON object";
                    return false;
                }
                outReq.data.push_back(item);
            }
        } else if (parsed.isObj()) {
            outReq.data.push_back(parsed);
        } else {
            outErr = "Invalid JSON for INSERT";
            return false;
        }
    } else {
        if (!parsed.isObj()) {
            outErr = "Query must be a JSON object";
            return false;
        }
        outReq.query = parsed;
        outReq.hasQuery = true;
    }

    return true;
}

bool sendAndPrint(TcpClient& client, const DbRequest& req) {
    std::string serializedReq = Protocol::serializeRequest(req);
    std::string rawResp;
    if (!client.request(serializedReq, rawResp)) {
        std::cerr << "Network error: failed to communicate with server.\n";
        return false;
    }
    std::cout << rawResp << "\n";
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";
    std::uint16_t port = 8080;
    std::string database = "default_db";
    std::string singleCommand;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--database" && i + 1 < argc) {
            database = argv[++i];
        } else if (arg == "--command" && i + 1 < argc) {
            singleCommand = argv[++i];
        } else if (singleCommand.empty()) {
            if (!singleCommand.empty()) {
                singleCommand.push_back(' ');
            }
            singleCommand += arg;
        } else {
            singleCommand.push_back(' ');
            singleCommand += arg;
        }
    }

    TcpClient client(host, port);
    if (!client.connect()) {
        std::cerr << "Failed to connect to " << host << ":" << port << "\n";
        return 1;
    }

    if (!singleCommand.empty()) {
        DbRequest req;
        std::string err;
        if (!buildRequestFromCommand(database, singleCommand, req, err)) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        return sendAndPrint(client, req) ? 0 : 1;
    }

    std::string line;
    while (true) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) {
            break;
        }
        std::string trimmed = trimLine(line);
        if (trimmed.empty()) {
            continue;
        }
        if (trimmed == "exit" || trimmed == "quit") {
            break;
        }

        DbRequest req;
        std::string err;
        if (!buildRequestFromCommand(database, trimmed, req, err)) {
            std::cout << "{\"status\":\"error\",\"message\":\"" << err << "\",\"data\":[],\"count\":0}\n";
            continue;
        }

        if (!sendAndPrint(client, req)) {
            break;
        }
    }

    client.disconnect();
    return 0;
}