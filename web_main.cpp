/**
 * @file    web_main.cpp
 * @brief   Web version of HackNet: serves the dashboard and a small JSON API
 *          on http://localhost:8080 using cpp-httplib.
 * @author  Aadi Jain
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "httplib.h"
#include "Game.h"

#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

#ifndef HACKNET_SAVE_FILE
#define HACKNET_SAVE_FILE "hacknet_scores.txt"
#endif

// ---------------------------------------------------------------
// Small JSON helpers
// ---------------------------------------------------------------

std::string escapeJson(const std::string& value) {
    std::string result;

    for (char character : value) {
        switch (character) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n";  break;
            case '\r': result += "\\r";  break;
            case '\t': result += "\\t";  break;
            default:   result += character;
        }
    }

    return result;
}

const char* jsonBool(bool value) {
    return value ? "true" : "false";
}

std::string jsonString(const std::string& value) {
    return "\"" + escapeJson(value) + "\"";
}

void sendJson(httplib::Response& response,
              const std::string& body,
              int status = 200) {
    response.status = status;
    response.set_header("Cache-Control", "no-store");
    response.set_content(body, "application/json");
}

void serveFile(const std::string& path,
               const std::string& contentType,
               httplib::Response& response) {
    std::ifstream file(path, std::ios::binary);

    response.set_header("Cache-Control", "no-store, no-cache, must-revalidate");

    if (!file) {
        response.status = 404;
        response.set_content("File not found: " + path, "text/plain");
        return;
    }

    std::ostringstream content;
    content << file.rdbuf();

    response.set_content(content.str(), contentType);
}

// ---------------------------------------------------------------
// JSON builders
// ---------------------------------------------------------------

std::string buildStatusJson(const Game& game) {
    std::ostringstream json;

    json << "{";
    const std::string& name = game.getPlayer().getName();

    json << "\"playerName\":" << jsonString(name) << ",";
    json << "\"named\":" << jsonBool(game.isNamed()) << ",";
    json << "\"bestScore\":"
         << (game.isNamed() ? game.getSaveManager().bestScoreFor(name) : -1) << ",";
    json << "\"score\":" << game.getPlayer().getScore() << ",";
    json << "\"maxScore\":" << Game::MAX_SCORE << ",";
    json << "\"deviceCount\":" << game.getNetwork().getDeviceCount() << ",";
    json << "\"connectedDevice\":" << jsonString(game.getConnectedDevice()) << ",";
    json << "\"activeMission\":" << game.getActiveMission() << ",";

    json << "\"mission1\":{"
         << "\"title\":" << jsonString(game.getMission().getTitle()) << ","
         << "\"identified\":" << jsonBool(game.isIdentified()) << ","
         << "\"challengeUnlocked\":" << jsonBool(game.isChallengeUnlocked()) << ","
         << "\"completed\":" << jsonBool(game.getMission().isCompleted())
         << "},";

    json << "\"mission2\":{"
         << "\"title\":" << jsonString(game.getTraceMission().getTitle()) << ","
         << "\"unlocked\":" << jsonBool(game.isTraceUnlocked()) << ","
         << "\"logsAvailable\":" << jsonBool(game.isLogsAvailable()) << ","
         << "\"logsViewed\":" << jsonBool(game.wasLogsViewed()) << ","
         << "\"traced\":" << jsonBool(game.isTraced()) << ","
         << "\"attackerIp\":" << jsonString(game.getTracedIp()) << ","
         << "\"cipherUnlocked\":" << jsonBool(game.isCipherUnlocked()) << ","
         << "\"completed\":" << jsonBool(game.getTraceMission().isCompleted())
         << "},";

    json << "\"devices\":[";

    bool first = true;

    for (const auto& device : game.getNetwork().getDevices()) {
        if (!first) {
            json << ",";
        }
        first = false;

        std::string security = "Unknown";

        if (game.wasInspected(device.getId())) {
            security = device.isVulnerable() ? "Vulnerable" : "Secure";
        }

        json << "{"
             << "\"id\":" << jsonString(device.getId()) << ","
             << "\"type\":" << jsonString(device.getType()) << ","
             << "\"security\":" << jsonString(security)
             << "}";
    }

    json << "]}";

    return json.str();
}

// Returns the puzzle for whichever mission is active, or "" if none.
std::string buildChallengeJson(const Game& game) {
    const Challenge* challenge = nullptr;
    int mission = 0;

    if (game.getActiveMission() == 1 && game.isChallengeUnlocked()) {
        challenge = &game.getChallenge();
        mission = 1;
    }
    else if (game.getActiveMission() == 2 && game.isCipherUnlocked()) {
        challenge = &game.getCipher();
        mission = 2;
    }

    if (challenge == nullptr) {
        return "";
    }

    std::ostringstream json;

    json << "{"
         << "\"mission\":" << mission << ","
         << "\"type\":" << jsonString(challenge->type) << ","
         << "\"question\":" << jsonString(challenge->question) << ","
         << "\"hint\":" << jsonString(challenge->hint)
         << "}";

    return json.str();
}

std::string buildLogsJson(const Game& game) {
    std::ostringstream json;

    json << "{\"entries\":[";

    bool first = true;

    for (const auto& entry : game.getLogs()) {
        if (!first) {
            json << ",";
        }
        first = false;

        json << "{"
             << "\"time\":" << jsonString(entry.time) << ","
             << "\"source\":" << jsonString(entry.sourceIp) << ","
             << "\"target\":" << jsonString(entry.target) << ","
             << "\"protocol\":" << jsonString(entry.protocol) << ","
             << "\"result\":" << jsonString(entry.result)
             << "}";
    }

    json << "]}";

    return json.str();
}

std::string buildLeaderboardJson(const Game& game) {
    std::ostringstream json;

    json << "{\"entries\":[";

    bool first = true;

    for (const auto& record : game.getSaveManager().topScores(10)) {
        if (!first) {
            json << ",";
        }
        first = false;

        json << "{"
             << "\"name\":" << jsonString(record.name) << ","
             << "\"score\":" << record.score << ","
             << "\"missions\":" << record.missions << ","
             << "\"date\":" << jsonString(record.date)
             << "}";
    }

    json << "]}";

    return json.str();
}

// ---------------------------------------------------------------
// Server
// ---------------------------------------------------------------

int main() {
    Game game(HACKNET_SAVE_FILE);
    std::mutex gameMutex;
    httplib::Server server;

    const std::string webDirectory = HACKNET_WEB_DIR;

    std::cout << "Web directory: " << webDirectory << "\n";
    std::cout << "Save file: " << game.getSaveManager().getPath() << "\n";

    auto page = [&](const httplib::Request&, httplib::Response& response) {
        serveFile(webDirectory + "/index.html", "text/html; charset=utf-8", response);
    };

    server.Get("/", page);
    server.Get("/index.html", page);

    server.Get("/style.css", [&](const httplib::Request&, httplib::Response& response) {
        serveFile(webDirectory + "/style.css", "text/css", response);
    });

    server.Get("/app.js", [&](const httplib::Request&, httplib::Response& response) {
        serveFile(webDirectory + "/app.js", "application/javascript", response);
    });

    server.Get("/api/health", [](const httplib::Request&, httplib::Response& response) {
        sendJson(response, R"({"status":"ok","version":"week14-save"})");
    });

    server.Get("/api/scan", [&](const httplib::Request&, httplib::Response& response) {
        std::lock_guard<std::mutex> lock(gameMutex);
        response.set_content(game.getNetwork().scan(), "text/plain");
    });

    server.Get("/api/status", [&](const httplib::Request&, httplib::Response& response) {
        std::lock_guard<std::mutex> lock(gameMutex);
        sendJson(response, buildStatusJson(game));
    });

    server.Get("/api/challenge", [&](const httplib::Request&, httplib::Response& response) {
        std::lock_guard<std::mutex> lock(gameMutex);

        const std::string body = buildChallengeJson(game);

        if (body.empty()) {
            sendJson(response, R"({"error":"Challenge unavailable"})", 403);
            return;
        }

        sendJson(response, body);
    });

    // Logs are only visible once the player has read them on ROUTER-01.
    server.Get("/api/logs", [&](const httplib::Request&, httplib::Response& response) {
        std::lock_guard<std::mutex> lock(gameMutex);

        if (!game.wasLogsViewed()) {
            sendJson(response, R"({"error":"Logs unavailable"})", 403);
            return;
        }

        sendJson(response, buildLogsJson(game));
    });

    server.Get("/api/leaderboard", [&](const httplib::Request&, httplib::Response& response) {
        std::lock_guard<std::mutex> lock(gameMutex);
        sendJson(response, buildLeaderboardJson(game));
    });

    server.Post("/api/command", [&](const httplib::Request& request,
                                    httplib::Response& response) {
        std::lock_guard<std::mutex> lock(gameMutex);
        response.set_content(game.execute(request.body), "text/plain");
    });

    std::cout << "================================\n";
    std::cout << "       HACKNET WEB SERVER       \n";
    std::cout << "================================\n";
    std::cout << "Open http://localhost:8080\n";

    if (!server.listen("127.0.0.1", 8080)) {
        std::cerr << "Unable to start server.\n";
        std::cerr << "Check whether port 8080 is in use.\n";
        return 1;
    }

    return 0;
}
