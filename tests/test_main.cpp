/**
 * @file    test_main.cpp
 * @brief   Automated tests for HackNet. Run the HackNetTests target in CLion.
 * @author  Aadi Jain, Parnika Settipalli
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 *
 * Each test sets up a situation, runs real game commands through
 * Game::execute() (the same function the terminal and web versions use),
 * and checks the result. Tests use their own temporary save file, so
 * the real data/hacknet_scores.txt is never touched.
 */

#include "Game.h"
#include "SaveManager.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>

namespace fs = std::filesystem;

// ---------------------------------------------------------------
// Tiny test helpers
// ---------------------------------------------------------------

int passed = 0;
int failed = 0;

// Prints PASS or FAIL for one check, with expected vs actual on failure.
void check(const std::string& testName, bool condition,
           const std::string& expected, const std::string& actual) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << testName << "\n";
    }
    else {
        ++failed;
        std::cout << "[FAIL] " << testName << "\n"
                  << "       expected: " << expected << "\n"
                  << "       actual:   " << actual << "\n";
    }
}

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.rfind(prefix, 0) == 0;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// A fresh, empty save file location for each test.
std::string freshSaveFile() {
    const fs::path path = fs::temp_directory_path() / "hacknet_test_scores.txt";
    std::error_code error;
    fs::remove(path, error);
    return path.string();
}

// Finds the vulnerable server by asking the network (public accessors only).
std::string findVulnerableServer(const Game& game) {
    for (const auto& device : game.getNetwork().getDevices()) {
        if (device.isVulnerable()) {
            return device.getId();
        }
    }
    return "";
}

// Finds the attacker the way a player would: the IP with the most
// failed SSH logins in the router log.
std::string findAttackerIp(const Game& game) {
    std::map<std::string, int> failures;
    std::string best;

    for (const auto& entry : game.getLogs()) {
        if (entry.protocol == "SSH" && entry.result == "LOGIN FAILED") {
            ++failures[entry.sourceIp];
        }
    }
    for (const auto& [ip, count] : failures) {
        if (best.empty() || count > failures[best]) {
            best = ip;
        }
    }
    return best;
}

// The other IP with a failed login (only one failure: the decoy).
std::string findDecoyIp(const Game& game, const std::string& attacker) {
    for (const auto& entry : game.getLogs()) {
        if (entry.result == "LOGIN FAILED" && entry.sourceIp != attacker) {
            return entry.sourceIp;
        }
    }
    return "";
}

// Shifts each capital letter back by "shift" places (undo the Caesar cipher).
std::string decryptCaesar(const std::string& text, int shift) {
    std::string result = text;
    for (char& c : result) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>('A' + (c - 'A' - shift + 26) % 26);
        }
    }
    return result;
}

// Reads the shift number out of the hint "...shifted forward by N...".
int shiftFromHint(const std::string& hint) {
    const std::string marker = "shifted forward by ";
    const std::size_t at = hint.find(marker);
    return at == std::string::npos ? 0 : std::stoi(hint.substr(at + marker.size()));
}

// ---------------------------------------------------------------
// Tests
// ---------------------------------------------------------------

// Test 1 (normal): play both missions start to finish.
// Also checks the decoy edge case and that the score is saved.
void testFullPlaythrough() {
    const std::string saveFile = freshSaveFile();
    Game game(saveFile);

    game.execute("login Tester");
    game.execute("scan");

    const std::string server = findVulnerableServer(game);
    game.execute("inspect " + server);
    game.execute("connect " + server);
    game.execute("decode " + game.getChallenge().answer);

    game.execute("connect ROUTER-01");
    game.execute("logs");

    const std::string attacker = findAttackerIp(game);
    const std::string decoy = findDecoyIp(game, attacker);

    // Edge case: tracing the decoy must fail and award nothing.
    const int scoreBefore = game.getPlayer().getScore();
    const std::string decoyReply = game.execute("trace " + decoy);
    check("Edge case: tracing the decoy IP fails",
          startsWith(decoyReply, "TRACE FAILED") &&
              game.getPlayer().getScore() == scoreBefore,
          "TRACE FAILED and no points", decoyReply.substr(0, 40));

    game.execute("trace " + attacker);

    const Challenge& cipher = game.getCipher();
    const std::string word = decryptCaesar(cipher.question, shiftFromHint(cipher.hint));
    game.execute("decode " + word);

    check("Test 1 (normal): full playthrough scores 500",
          game.getPlayer().getScore() == 500,
          "500", std::to_string(game.getPlayer().getScore()));

    check("Test 1 (normal): finished score is saved to the file",
          game.getSaveManager().bestScoreFor("Tester") == 500,
          "500", std::to_string(game.getSaveManager().bestScoreFor("Tester")));
}

// Test 2 (boundary / empty): no save file exists yet.
void testNoSaveFile() {
    Game game(freshSaveFile());
    const std::string reply = game.execute("leaderboard");

    check("Test 2 (empty): leaderboard with no save file",
          startsWith(reply, "No saved scores yet"),
          "No saved scores yet...", reply);
}

// Test 3 (invalid input): wrong answer to the conversion.
void testWrongConversion() {
    Game game(freshSaveFile());

    const std::string server = findVulnerableServer(game);
    game.execute("inspect " + server);   // +100
    game.execute("connect " + server);   // opens the challenge

    const std::string reply = game.execute("decode 5");

    check("Test 3 (invalid): wrong conversion is denied",
          startsWith(reply, "ACCESS DENIED"),
          "ACCESS DENIED...", reply);

    check("Test 3 (invalid): wrong answer awards no points",
          game.getPlayer().getScore() == 100,
          "100", std::to_string(game.getPlayer().getScore()));
}

// Test 4 (invalid input): bad player names are rejected.
// main.cpp uses this same check at the name prompt.
void testBadPlayerName() {
    check("Test 4 (invalid): \"bad name!\" is rejected",
          !SaveManager::isValidName("bad name!"),
          "false", SaveManager::isValidName("bad name!") ? "true" : "false");

    check("Test 4 (invalid): one-letter name is rejected",
          !SaveManager::isValidName("A"),
          "false", SaveManager::isValidName("A") ? "true" : "false");

    check("Test 4 (valid): \"Aadi_J\" is accepted",
          SaveManager::isValidName("Aadi_J"),
          "true", SaveManager::isValidName("Aadi_J") ? "true" : "false");
}

// Test 5 (failure condition): a corrupted line in the save file.
void testCorruptedSaveLine() {
    const std::string saveFile = freshSaveFile();
    {
        std::ofstream file(saveFile);
        file << "# runId|name|score|missions|date\n";
        file << "x|Bob|abc|1|date\n";                  // score is not a number
        file << "1|Alex|250|1|2026-12-01 10:00\n";     // valid line
    }

    SaveManager saves(saveFile);
    const auto records = saves.loadAll();

    check("Test 5 (failure): corrupted line skipped, valid line kept",
          records.size() == 1 && records[0].name == "Alex",
          "1 record (Alex)", std::to_string(records.size()) + " record(s)");
}

// Test 6 (invalid input): connecting to a device that doesn't exist.
void testUnknownDevice() {
    Game game(freshSaveFile());
    const std::string reply = game.execute("connect bogus");

    check("Test 6 (invalid): unknown device",
          reply == "Device not found.",
          "Device not found.", reply);
}

// ---------------------------------------------------------------

int main() {
    std::cout << "===== HackNet tests =====\n\n";

    testFullPlaythrough();
    testNoSaveFile();
    testWrongConversion();
    testBadPlayerName();
    testCorruptedSaveLine();
    testUnknownDevice();

    std::error_code error;
    fs::remove(fs::temp_directory_path() / "hacknet_test_scores.txt", error);

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";

    return failed == 0 ? 0 : 1;
}