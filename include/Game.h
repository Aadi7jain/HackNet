/**
 * @file    Game.h
 * @brief   The game controller: turns player commands into game actions.
 * @author  Aadi Jain (engine, network setup, Mission 1)
 * @author  Parnika Settipalli (Mission 2, scoring, login, save and leaderboard)
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 *
 * Both front ends (the terminal in main.cpp and the web server in
 * web_main.cpp) talk to the game only through Game::execute() and the
 * read-only accessors below, so the rules live in exactly one place.
 */

#ifndef HACKNET_GAME_H
#define HACKNET_GAME_H

#include "CommandParser.h"
#include "Mission.h"
#include "Network.h"
#include "Player.h"
#include "SaveManager.h"

#include <random>
#include <string>
#include <vector>

/**
 * @struct Challenge
 * @brief A puzzle the player must solve to finish a mission stage.
 */
struct Challenge {
    std::string type;      ///< e.g. "Binary to Decimal" or "Caesar Cipher".
    std::string question;  ///< The value shown to the player.
    std::string answer;    ///< The expected answer.
    std::string hint;      ///< Extra clue; empty if the puzzle has none.
};

/**
 * @struct LogEntry
 * @brief One line of ROUTER-01's traffic log (the evidence for Mission 2).
 */
struct LogEntry {
    std::string time;      ///< Timestamp, "HH:MM:SS".
    std::string sourceIp;  ///< Where the traffic came from.
    std::string target;    ///< Device the traffic was sent to.
    std::string protocol;  ///< e.g. "SSH", "HTTPS", "FTP".
    std::string result;    ///< e.g. "LOGIN FAILED", "OK".
};

/**
 * @class Game
 * @brief Owns the network, player, missions, parser and save manager.
 *
 * Game flow:
 *  - Mission 1 (Operation Network Breach): inspect servers to find the
 *    vulnerable one (+100), connect to it and solve a binary/decimal
 *    conversion (+150).
 *  - Mission 2 (Operation Ghost Trace), unlocked by Mission 1: read
 *    ROUTER-01's logs, trace the brute-force attacker's IP (+100), then
 *    decrypt a Caesar cipher (+150).
 *
 * If the player has logged in, every scoring event is saved to disk.
 */
class Game {
public:
    static constexpr int MAX_SCORE = 500;        ///< Both missions complete.
    static constexpr int IDENTIFY_POINTS = 100;  ///< Mission 1, stage 1.
    static constexpr int BINARY_POINTS = 150;    ///< Mission 1, stage 2.
    static constexpr int TRACE_POINTS = 100;     ///< Mission 2, stage 1.
    static constexpr int CIPHER_POINTS = 150;    ///< Mission 2, stage 2.

    /// Device that stores the traffic logs for Mission 2.
    static constexpr const char* LOG_DEVICE = "ROUTER-01";

    /// Name used until the player logs in. Scores are not saved under it.
    static constexpr const char* DEFAULT_NAME = "Investigator";

    /**
     * @brief Creates a game and starts the first investigation.
     * @param saveFile Path of the score file used by SaveManager.
     */
    explicit Game(const std::string& saveFile = "hacknet_scores.txt");

    /**
     * @brief Runs one player command, e.g. "inspect server-01".
     * @param input Raw text typed by the player.
     * @return The text to show the player.
     */
    std::string execute(const std::string& input);

    /// @name Read-only accessors (used by the web server)
    /// @{
    const Network& getNetwork() const;
    const Player& getPlayer() const;
    const Mission& getMission() const;           ///< Mission 1.
    const Mission& getTraceMission() const;      ///< Mission 2.
    const Challenge& getChallenge() const;       ///< Mission 1 puzzle.
    const Challenge& getCipher() const;          ///< Mission 2 puzzle.
    const std::vector<LogEntry>& getLogs() const;
    const std::string& getConnectedDevice() const;
    const SaveManager& getSaveManager() const;
    /// @}

    /** @return 1 or 2 for the mission in progress, or 0 when both are done. */
    int getActiveMission() const;

    /** @return How many missions are finished (0, 1 or 2). */
    int getMissionsCompleted() const;

    /** @return True once the player has logged in with their own name. */
    bool isNamed() const;

    /// @name Mission 1 state
    /// @{
    bool isIdentified() const;          ///< Vulnerable server found.
    bool isChallengeUnlocked() const;   ///< Found and connected to it.
    /// @}

    /// @name Mission 2 state
    /// @{
    bool isTraceUnlocked() const;   ///< Mission 1 is complete.
    bool isLogsAvailable() const;   ///< Unlocked and connected to ROUTER-01.
    bool wasLogsViewed() const;     ///< Player has run "logs".
    bool isTraced() const;          ///< Attacker IP identified.
    bool isCipherUnlocked() const;  ///< Traced, cipher not yet solved.
    /** @return The attacker's IP once traced, otherwise "". */
    std::string getTracedIp() const;
    /// @}

    /**
     * @param id Device ID.
     * @return True if the player has inspected that device this game.
     */
    bool wasInspected(const std::string& id) const;

private:
    /// @name Command handlers (one per command, called by execute())
    /// @{
    std::string handleHelp() const;
    std::string handleInspect(const std::string& command,
                              const std::string& argument);
    std::string handleConnect(const std::string& argument);
    std::string handleMission() const;
    std::string handleChallenge() const;
    std::string handleDecode(const std::string& argument);
    std::string handleLogs();
    std::string handleTrace(const std::string& argument);
    std::string handleStatus() const;
    std::string handleNewGame();
    std::string handleLogin(const std::string& argument);
    std::string handleSave();
    std::string handleLeaderboard() const;
    /// @}

    /**
     * @brief Saves the current game to the score file.
     * @return "" when saved; otherwise a note for the player (a reminder
     *         to log in, or a warning that the file could not be written).
     */
    std::string recordProgress();

    /// @name Setup
    /// @{
    void newGame();                 ///< Resets everything with fresh random data.
    void generateChallenge();       ///< New binary/decimal puzzle.
    void generateTraceEvidence();   ///< New router log and Caesar cipher.
    /// @}

    /// @name Utilities
    /// @{
    static std::string toBinary(int number);
    static std::string upper(std::string value);
    static std::string normalizeAnswer(std::string value);   ///< Strips leading zeros.
    static std::string caesarShift(const std::string& text, int shift);
    /// @}

    Network network_;            ///< All devices.
    Player player_;              ///< Name and current score.
    Mission mission_;            ///< Mission 1: Operation Network Breach.
    Mission traceMission_;       ///< Mission 2: Operation Ghost Trace.
    CommandParser parser_;       ///< Splits input into command + argument.
    SaveManager saves_;          ///< Reads and writes the score file.

    std::mt19937 generator_;     ///< Random source for every puzzle.

    Challenge challenge_;        ///< Mission 1 conversion puzzle.
    Challenge cipher_;           ///< Mission 2 Caesar cipher.

    std::string vulnerableServer_;               ///< This round's weak server.
    std::string connectedDevice_;                ///< "None" or a device ID.
    std::vector<std::string> inspectedDevices_;  ///< Devices inspected so far.
    bool identified_ = false;                    ///< Mission 1, stage 1 done.

    std::vector<LogEntry> logs_;   ///< ROUTER-01 traffic log.
    std::string attackerIp_;       ///< Correct answer for "trace".
    bool logsViewed_ = false;      ///< Player has read the log.
    bool traced_ = false;          ///< Mission 2, stage 1 done.

    std::string runId_;            ///< Unique ID of this game in the save file.
};

#endif
