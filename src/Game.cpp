/**
 * @file    Game.cpp
 * @brief   Implementation of the Game controller: setup, puzzles, missions and commands.
 * @author  Aadi Jain (engine, network setup, Mission 1)
 * @author  Parnika Settipalli (Mission 2, scoring, login, save and leaderboard)
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 */

#include "Game.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

// ---------------------------------------------------------------
// Construction and setup
// ---------------------------------------------------------------

Game::Game(const std::string& saveFile)
    : mission_("Operation Network Breach", "", IDENTIFY_POINTS + BINARY_POINTS),
      traceMission_("Operation Ghost Trace", LOG_DEVICE, TRACE_POINTS + CIPHER_POINTS),
      saves_(saveFile),
      generator_(std::random_device{}()) {
    newGame();
}

// Builds a fresh network and resets all progress. A different server
// is made vulnerable each round so replays are not identical.
void Game::newGame() {
    const std::vector<std::string> servers = {
        "SERVER-01",
        "SERVER-02",
        "SERVER-03"
    };

    std::uniform_int_distribution<int> serverDistribution(0, 2);

    // Always pick a different server than last round.
    std::string selectedServer;

    do {
        selectedServer = servers[serverDistribution(generator_)];
    } while (selectedServer == vulnerableServer_);

    vulnerableServer_ = selectedServer;

    network_.clear();
    network_.addDevice(Device("PC-01", "Computer", false));

    for (const auto& server : servers) {
        network_.addDevice(
            Device(server, "Server", server == vulnerableServer_)
        );
    }

    network_.addDevice(Device(LOG_DEVICE, "Router", false));

    player_.resetScore();   // the name is kept between games
    runId_ = SaveManager::makeRunId();

    mission_.reset(vulnerableServer_);
    traceMission_.reset(LOG_DEVICE);

    connectedDevice_ = "None";
    inspectedDevices_.clear();
    identified_ = false;

    logsViewed_ = false;
    traced_ = false;

    generateChallenge();
    generateTraceEvidence();
}

// Picks a random 8-bit number and a direction (binary to decimal or
// the reverse). Never repeats the previous puzzle.
void Game::generateChallenge() {
    std::uniform_int_distribution<int> numberDistribution(16, 255);
    std::uniform_int_distribution<int> typeDistribution(0, 1);

    Challenge next;

    do {
        const int number = numberDistribution(generator_);
        const int type = typeDistribution(generator_);

        if (type == 0) {
            next.type = "Binary to Decimal";
            next.question = toBinary(number);
            next.answer = std::to_string(number);
        }
        else {
            next.type = "Decimal to Binary";
            next.question = std::to_string(number);
            next.answer = toBinary(number);
        }
    } while (
        next.type == challenge_.type &&
        next.question == challenge_.question
    );

    challenge_ = next;
}

// Builds the router log for Mission 2. One external IP tries to log
// into the breached server several times (a brute-force attack),
// succeeds, then copies files out. A second external IP only has one
// failed login, which is normal (a typo), so it acts as a decoy.
void Game::generateTraceEvidence() {
    std::vector<std::string> externalIps = {
        "45.77.12.9",
        "103.21.244.8",
        "185.220.101.4",
        "91.134.22.71",
        "198.51.100.23",
        "77.88.55.60"
    };

    std::shuffle(externalIps.begin(), externalIps.end(), generator_);

    attackerIp_ = externalIps[0];
    const std::string decoyIp = externalIps[1];

    std::uniform_int_distribution<int> hostDistribution(10, 60);

    auto internalIp = [&]() {
        return "192.168.1." + std::to_string(hostDistribution(generator_));
    };

    // Pick a server that is NOT the breached one for normal traffic.
    std::string otherServer = "SERVER-01";

    for (const auto& device : network_.getDevices()) {
        if (device.getType() == "Server" &&
            device.getId() != vulnerableServer_) {
            otherServer = device.getId();
            break;
        }
    }

    const std::string target = vulnerableServer_;

    logs_ = {
        {"", internalIp(), "PC-01",     "HTTPS", "OK"},
        {"", attackerIp_,  target,      "SSH",   "LOGIN FAILED"},
        {"", decoyIp,      LOG_DEVICE,  "DNS",   "OK"},
        {"", attackerIp_,  target,      "SSH",   "LOGIN FAILED"},
        {"", internalIp(), otherServer, "HTTP",  "OK"},
        {"", attackerIp_,  target,      "SSH",   "LOGIN FAILED"},
        {"", decoyIp,      otherServer, "SSH",   "LOGIN FAILED"},
        {"", attackerIp_,  target,      "SSH",   "LOGIN FAILED"},
        {"", attackerIp_,  target,      "SSH",   "LOGIN SUCCESS"},
        {"", internalIp(), "PC-01",     "HTTPS", "OK"},
        {"", attackerIp_,  target,      "FTP",   "48 MB OUTBOUND"},
        {"", decoyIp,      otherServer, "SSH",   "LOGIN SUCCESS"}
    };

    // Assign increasing timestamps starting around 2 AM.
    std::uniform_int_distribution<int> startDistribution(0, 59);
    std::uniform_int_distribution<int> gapDistribution(2, 9);

    int minute = 10 + startDistribution(generator_) % 40;
    int second = startDistribution(generator_);

    for (auto& entry : logs_) {
        second += gapDistribution(generator_);

        if (second >= 60) {
            second -= 60;
            ++minute;
        }

        std::ostringstream time;
        time << "02:"
             << std::setw(2) << std::setfill('0') << minute << ":"
             << std::setw(2) << std::setfill('0') << second;

        entry.time = time.str();
    }

    // Caesar cipher: the attacker's intercepted note.
    const std::vector<std::string> words = {
        "BACKDOOR",
        "PAYLOAD",
        "ROOTKIT",
        "KEYLOGGER",
        "BOTNET",
        "EXPLOIT",
        "SPYWARE",
        "TROJAN"
    };

    std::uniform_int_distribution<int> wordDistribution(
        0, static_cast<int>(words.size()) - 1
    );
    std::uniform_int_distribution<int> shiftDistribution(1, 6);

    const std::string word = words[wordDistribution(generator_)];
    const int shift = shiftDistribution(generator_);

    cipher_.type = "Caesar Cipher";
    cipher_.question = caesarShift(word, shift);
    cipher_.answer = word;
    cipher_.hint = "Each letter was shifted forward by " +
                   std::to_string(shift) +
                   ". Shift every letter back by " +
                   std::to_string(shift) + " to read it.";
}

// ---------------------------------------------------------------
// Utilities
// ---------------------------------------------------------------

// Converts a non-negative number to its binary digits.
std::string Game::toBinary(int number) {
    if (number == 0) {
        return "0";
    }

    std::string binary;

    while (number > 0) {
        binary += (number % 2 == 0) ? '0' : '1';
        number /= 2;
    }

    std::reverse(binary.begin(), binary.end());

    return binary;
}

std::string Game::upper(std::string value) {
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char character) {
            return static_cast<char>(std::toupper(character));
        }
    );

    return value;
}

// Removes leading zeros so "0110" and "110" count as the same answer.
std::string Game::normalizeAnswer(std::string value) {
    const auto first = value.find_first_not_of('0');

    if (first == std::string::npos) {
        return value.empty() ? "" : "0";
    }

    return value.substr(first);
}

// Shifts each capital letter forward by "shift" places, wrapping Z to A.
std::string Game::caesarShift(const std::string& text, int shift) {
    std::string result = text;

    for (char& character : result) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(
                'A' + (character - 'A' + shift + 26) % 26
            );
        }
    }

    return result;
}

// ---------------------------------------------------------------
// Command dispatch
// ---------------------------------------------------------------

// Reads the command word and hands off to the matching handler.
std::string Game::execute(const std::string& input) {
    const std::string command = parser_.parseCommand(input);
    const std::string argument = parser_.parseArgument(input);

    if (command == "help") {
        return handleHelp();
    }
    if (command == "scan") {
        return network_.scan();
    }
    if (command == "inspect" || command == "investigate") {
        return handleInspect(command, argument);
    }
    if (command == "connect") {
        return handleConnect(argument);
    }
    if (command == "mission" || command == "missions") {
        return handleMission();
    }
    if (command == "challenge") {
        return handleChallenge();
    }
    if (command == "decode") {
        return handleDecode(argument);
    }
    if (command == "logs") {
        return handleLogs();
    }
    if (command == "trace") {
        return handleTrace(argument);
    }
    if (command == "status") {
        return handleStatus();
    }
    if (command == "newgame") {
        return handleNewGame();
    }
    if (command == "login" || command == "name") {
        return handleLogin(argument);
    }
    if (command == "save") {
        return handleSave();
    }
    if (command == "leaderboard" || command == "scores") {
        return handleLeaderboard();
    }
    if (command == "exit") {
        return "Stop HackNetWeb in CLion to shut down the web server.";
    }
    if (command.empty()) {
        return "Enter a command.";
    }

    return "Unknown command.\nType help for assistance.";
}

// ---------------------------------------------------------------
// Command handlers
// ---------------------------------------------------------------

// Lists every command with a one-line description.
std::string Game::handleHelp() const {
    std::ostringstream output;

    output << "----- AVAILABLE COMMANDS -----\n";
    output << "scan                 Discover network devices\n";
    output << "inspect <device-id>  Inspect a device\n";
    output << "connect <device-id>  Connect to a device\n";
    output << "investigate          Inspect the connected device\n";
    output << "mission              View mission progress\n";
    output << "challenge            View the active puzzle\n";
    output << "decode <answer>      Submit a puzzle answer\n";
    output << "logs                 Read router traffic logs (Mission 2)\n";
    output << "trace <ip>           Name the attacker's IP (Mission 2)\n";
    output << "login <name>         Set your name so scores are saved\n";
    output << "save                 Save your current score now\n";
    output << "leaderboard          Show the top saved scores\n";
    output << "status               View investigator progress\n";
    output << "newgame              Start a new investigation\n";
    output << "help                 Show this list";

    return output.str();
}

// "inspect <id>" / "investigate": shows a device and awards
// Mission 1, stage 1 the first time the vulnerable server is found.
std::string Game::handleInspect(const std::string& command,
                                const std::string& argument) {
    std::string id;

    if (command == "investigate" || argument.empty()) {
        id = connectedDevice_;
    }
    else {
        id = upper(argument);
    }

    if (id == "None") {
        return "Connect to a device or enter its ID.";
    }

    const Device* device = network_.findDevice(id);

    if (device == nullptr) {
        return "Device not found: " + id;
    }

    if (!wasInspected(id)) {
        inspectedDevices_.push_back(id);
    }

    std::ostringstream output;

    output << device->inspect();

    if (device->isVulnerable()) {
        if (!identified_) {
            identified_ = true;
            player_.addScore(IDENTIFY_POINTS);

            output << "\n\nVulnerable server identified!";
            output << "\n+" << IDENTIFY_POINTS << " points earned.";
            output << recordProgress();
        }

        if (isChallengeUnlocked()) {
            output << "\nSecurity challenge unlocked!";
            output << "\nType challenge to view the question.";
        }
        else {
            output << "\nConnect to " << id << " to unlock the challenge.";
        }
    }

    if (id == LOG_DEVICE && isTraceUnlocked() && !traced_) {
        output << "\n\nTraffic logs are stored on this router.";
        output << "\nConnect to it and type logs to review them.";
    }

    return output.str();
}

// "connect <id>": sets the active connection. Connecting to the
// vulnerable server opens the conversion; connecting to ROUTER-01
// (after Mission 1) gives access to the logs.
std::string Game::handleConnect(const std::string& argument) {
    if (argument.empty()) {
        return "Usage: connect <device-id>";
    }

    const Device* device = network_.findDevice(upper(argument));

    if (device == nullptr) {
        return "Device not found.";
    }

    connectedDevice_ = device->getId();

    std::ostringstream output;

    output << "Connected to " << connectedDevice_ << ".";

    if (isChallengeUnlocked() && !mission_.isCompleted()) {
        output << "\n\nSecurity challenge unlocked!";
        output << "\nType: " << challenge_.type;
        output << "\nConvert: " << challenge_.question;
        output << "\nUse: decode <answer>";
    }

    if (isLogsAvailable() && !traced_) {
        output << "\n\nRouter log access granted.";
        output << "\nType logs to review recent traffic.";
    }

    return output.str();
}

// "mission": progress report for both missions.
std::string Game::handleMission() const {
    std::ostringstream output;

    output << "----- MISSION 1: " << upper(mission_.getTitle()) << " -----\n";
    output << "Find the vulnerable server, connect to it,\n";
    output << "and solve the number conversion.\n\n";

    output << "Identify server:    "
           << (identified_ ? "Completed" : "Pending") << "\n";

    output << "Security challenge: "
           << (mission_.isCompleted()
                   ? "Completed"
                   : isChallengeUnlocked() ? "Unlocked" : "Locked")
           << "\n";

    output << "Reward: " << mission_.getReward() << " points\n\n";

    output << "----- MISSION 2: " << upper(traceMission_.getTitle()) << " -----\n";

    if (!isTraceUnlocked()) {
        output << "Locked. Complete Mission 1 first.\n";
        output << "Reward: " << traceMission_.getReward() << " points";
        return output.str();
    }

    output << "Someone broke into " << vulnerableServer_ << ".\n";
    output << "Read the router logs, find the attacker's IP,\n";
    output << "then decrypt the message they left behind.\n\n";

    output << "Trace attacker:     "
           << (traced_ ? "Completed" : "Pending") << "\n";

    output << "Decrypt message:    "
           << (traceMission_.isCompleted()
                   ? "Completed"
                   : isCipherUnlocked() ? "Unlocked" : "Locked")
           << "\n";

    output << "Reward: " << traceMission_.getReward() << " points";

    return output.str();
}

// "challenge": shows whichever puzzle is currently active.
std::string Game::handleChallenge() const {
    std::ostringstream output;

    if (!mission_.isCompleted()) {
        if (!isChallengeUnlocked()) {
            return "Challenge locked. Inspect and connect "
                   "to the vulnerable server first.";
        }

        output << "----- SECURITY CHALLENGE -----\n";
        output << "Type: " << challenge_.type << "\n";
        output << "Convert: " << challenge_.question << "\n";
        output << "Submit using: decode <answer>";

        return output.str();
    }

    if (!traceMission_.isCompleted()) {
        if (!isCipherUnlocked()) {
            return "Cipher locked. Read the router logs "
                   "and trace the attacker first.";
        }

        output << "----- INTERCEPTED MESSAGE -----\n";
        output << "Type: " << cipher_.type << "\n";
        output << "Ciphertext: " << cipher_.question << "\n";
        output << "Hint: " << cipher_.hint << "\n";
        output << "Submit using: decode <word>";

        return output.str();
    }

    return "All missions completed. Type newgame to play again.";
}

// "decode <answer>": checks the active puzzle. Mission 1 accepts a
// number (leading zeros ignored); Mission 2 accepts a word (any case).
std::string Game::handleDecode(const std::string& argument) {
    std::ostringstream output;

    // ----- Mission 1: number conversion -----
    if (!mission_.isCompleted()) {
        if (!isChallengeUnlocked()) {
            return "Challenge locked. Find and connect "
                   "to the vulnerable server first.";
        }

        if (argument.empty()) {
            return "Usage: decode <answer>";
        }

        if (normalizeAnswer(argument) != normalizeAnswer(challenge_.answer)) {
            return "ACCESS DENIED. Incorrect answer. Try again.";
        }

        Device* target = network_.findDevice(vulnerableServer_);

        if (target == nullptr) {
            return "Mission target unavailable.";
        }

        target->secure();
        mission_.complete();
        player_.addScore(BINARY_POINTS);

        output << "ACCESS GRANTED!\n";
        output << "Correct conversion answer.\n";
        output << vulnerableServer_ << " has been secured.\n";
        output << "MISSION 1 COMPLETED! +" << BINARY_POINTS << " points.\n";
        output << "Score: " << player_.getScore() << " / " << MAX_SCORE;
        output << recordProgress() << "\n\n";
        output << "NEW MISSION UNLOCKED: " << traceMission_.getTitle() << "\n";
        output << "The server was secured, but someone already got in.\n";
        output << "Connect to " << LOG_DEVICE << " and type logs.";

        return output.str();
    }

    // ----- Mission 2: Caesar cipher -----
    if (!traceMission_.isCompleted()) {
        if (!isCipherUnlocked()) {
            return "Cipher locked. Trace the attacker's IP first.";
        }

        if (argument.empty()) {
            return "Usage: decode <word>";
        }

        if (upper(argument) != cipher_.answer) {
            return "DECRYPTION FAILED. That is not the hidden word. "
                   "Check your shift and try again.";
        }

        traceMission_.complete();
        player_.addScore(CIPHER_POINTS);

        output << "DECRYPTION SUCCESSFUL!\n";
        output << "Intercepted message: " << cipher_.answer << "\n";
        const bool vowel =
            std::string("AEIOU").find(cipher_.answer[0]) != std::string::npos;

        output << "The attacker planned to install "
               << (vowel ? "an " : "a ")
               << cipher_.answer << " on " << vulnerableServer_ << ".\n";
        output << "MISSION 2 COMPLETED! +" << CIPHER_POINTS << " points.\n\n";
        output << "INVESTIGATION CLOSED\n";
        output << "Final score: " << player_.getScore() << " / " << MAX_SCORE;

        const std::string note = recordProgress();

        if (note.empty()) {
            output << "\nScore saved to the leaderboard.";
        }
        else {
            output << note;
        }

        return output.str();
    }

    return "All missions already completed. No additional points awarded.";
}

// "logs": prints ROUTER-01's traffic log. Needs Mission 1 complete
// and an active connection to the router.
std::string Game::handleLogs() {
    if (!isTraceUnlocked()) {
        return "Router logs are locked. Complete Mission 1 first.";
    }

    if (connectedDevice_ != LOG_DEVICE) {
        return std::string("Logs are stored on ") + LOG_DEVICE +
               ". Connect to it first.";
    }

    logsViewed_ = true;

    std::ostringstream output;

    output << "----- " << LOG_DEVICE << " TRAFFIC LOG -----\n";
    output << std::left
           << std::setw(10) << "TIME"
           << std::setw(16) << "SOURCE"
           << std::setw(11) << "TARGET"
           << std::setw(7) << "PROTO"
           << "RESULT\n";

    for (const auto& entry : logs_) {
        output << std::left
               << std::setw(10) << entry.time
               << std::setw(16) << entry.sourceIp
               << std::setw(11) << entry.target
               << std::setw(7) << entry.protocol
               << entry.result << "\n";
    }

    output << "\nLook for repeated failed logins followed by a success.\n";
    output << "Then use: trace <ip>";

    return output.str();
}

// "trace <ip>": Mission 2, stage 1. The player must have read the
// logs; the answer is the IP that brute-forced the breached server.
std::string Game::handleTrace(const std::string& argument) {
    if (!isTraceUnlocked()) {
        return "Nothing to trace yet. Complete Mission 1 first.";
    }

    if (traced_) {
        return "Attacker already traced: " + attackerIp_ +
               ". Type challenge to view the intercepted message.";
    }

    if (!logsViewed_) {
        return "Review the router logs before tracing. "
               "Connect to ROUTER-01 and type logs.";
    }

    if (argument.empty()) {
        return "Usage: trace <ip>";
    }

    if (argument != attackerIp_) {
        return "TRACE FAILED. " + argument +
               " does not match the break-in pattern. "
               "Look for the IP with several failed logins.";
    }

    traced_ = true;
    player_.addScore(TRACE_POINTS);

    std::ostringstream output;

    output << "TRACE CONFIRMED!\n";
    output << attackerIp_ << " brute-forced " << vulnerableServer_
           << " over SSH.\n";
    output << "Firewall rule added. The IP is now blocked.\n";
    output << "+" << TRACE_POINTS << " points earned.";
    output << recordProgress() << "\n\n";
    output << "An encrypted message was found in the attacker's session.\n";
    output << "Type challenge to view it.";

    return output.str();
}

// "status": player summary, including best saved score.
std::string Game::handleStatus() const {
    std::ostringstream output;

    output << "----- INVESTIGATOR STATUS -----\n";
    output << "Name: " << player_.getName() << "\n";
    output << "Score: " << player_.getScore() << " / " << MAX_SCORE << "\n";

    if (isNamed()) {
        const int best = saves_.bestScoreFor(player_.getName());
        output << "Best saved score: " << (best < 0 ? 0 : best) << "\n";
        output << "Games saved: " << saves_.gamesPlayedBy(player_.getName()) << "\n";
    }
    else {
        output << "Not logged in. Type login <name> to save scores.\n";
    }

    output << "Connected device: " << connectedDevice_ << "\n";
    output << "Network devices: " << network_.getDeviceCount() << "\n";
    output << "Mission 1: "
           << (mission_.isCompleted() ? "Completed" : "In Progress") << "\n";
    output << "Mission 2: "
           << (traceMission_.isCompleted()
                   ? "Completed"
                   : isTraceUnlocked() ? "In Progress" : "Locked");

    return output.str();
}

// "newgame": fresh round. The player keeps their name.
std::string Game::handleNewGame() {
    newGame();

    std::ostringstream output;

    output << "NEW INVESTIGATION STARTED\n";
    output << "Score reset to zero.\n";
    output << "A different server is now vulnerable.\n";
    output << "New puzzles and router logs are ready.\n";
    output << "Scan the network to begin.";

    return output.str();
}

// ---------------------------------------------------------------
// Accessors
// ---------------------------------------------------------------

const Network& Game::getNetwork() const { return network_; }
const Player& Game::getPlayer() const { return player_; }
const Mission& Game::getMission() const { return mission_; }
const Mission& Game::getTraceMission() const { return traceMission_; }
const Challenge& Game::getChallenge() const { return challenge_; }
const Challenge& Game::getCipher() const { return cipher_; }
const std::vector<LogEntry>& Game::getLogs() const { return logs_; }
const std::string& Game::getConnectedDevice() const { return connectedDevice_; }

int Game::getActiveMission() const {
    if (!mission_.isCompleted()) {
        return 1;
    }

    if (!traceMission_.isCompleted()) {
        return 2;
    }

    return 0;
}

bool Game::isIdentified() const {
    return identified_;
}

bool Game::isChallengeUnlocked() const {
    return identified_ && connectedDevice_ == vulnerableServer_;
}

bool Game::isTraceUnlocked() const {
    return mission_.isCompleted();
}

bool Game::isLogsAvailable() const {
    return isTraceUnlocked() && connectedDevice_ == LOG_DEVICE;
}

bool Game::wasLogsViewed() const {
    return logsViewed_;
}

bool Game::isTraced() const {
    return traced_;
}

std::string Game::getTracedIp() const {
    return traced_ ? attackerIp_ : "";
}

bool Game::isCipherUnlocked() const {
    return traced_ && !traceMission_.isCompleted();
}

bool Game::wasInspected(const std::string& id) const {
    return std::find(
        inspectedDevices_.begin(),
        inspectedDevices_.end(),
        id
    ) != inspectedDevices_.end();
}

// ---------------------------------------------------------------
// Saving: player name and scores
// ---------------------------------------------------------------

int Game::getMissionsCompleted() const {
    return (mission_.isCompleted() ? 1 : 0) +
           (traceMission_.isCompleted() ? 1 : 0);
}

bool Game::isNamed() const {
    return player_.getName() != DEFAULT_NAME;
}

const SaveManager& Game::getSaveManager() const {
    return saves_;
}

// Saves the current game under this round's runId, so repeated saves
// update one line instead of adding many.
std::string Game::recordProgress() {
    if (!isNamed()) {
        return "\nTip: type login <name> to save this score.";
    }

    if (player_.getScore() <= 0) {
        return "";
    }

    ScoreRecord record;
    record.runId = runId_;
    record.name = player_.getName();
    record.score = player_.getScore();
    record.missions = getMissionsCompleted();
    record.date = SaveManager::currentDate();

    if (!saves_.saveRun(record)) {
        return "\nWarning: could not write to " + saves_.getPath();
    }

    return "";
}

// "login <name>": sets the player name and greets returning players.
std::string Game::handleLogin(const std::string& argument) {
    if (argument.empty()) {
        return "Usage: login <name>\n"
               "Use 2-16 letters, numbers, _ or -. No spaces.";
    }

    if (argument == DEFAULT_NAME) {
        return "That name is reserved. Pick your own name.";
    }

    if (!SaveManager::isValidName(argument)) {
        return "Invalid name: " + argument + "\n"
               "Use 2-16 letters, numbers, _ or -. No spaces.";
    }

    std::ostringstream output;

    // Switching to a different player starts them on a fresh game,
    // so nobody inherits someone else's points. (A guest's points
    // do carry over when they first log in.)
    const bool switching =
        isNamed() && !SaveManager::sameName(player_.getName(), argument);

    player_.setName(argument);

    if (switching) {
        newGame();
        output << "New investigation started for " << argument << ".\n";
    }

    const int best = saves_.bestScoreFor(argument);

    if (best >= 0) {
        output << "Welcome back, " << argument << ".\n";
        output << "Best saved score: " << best << " / " << MAX_SCORE << "\n";
        output << "Games saved: " << saves_.gamesPlayedBy(argument);
    }
    else {
        output << "Logged in as " << argument << ".\n";
        output << "Your scores will be saved to the leaderboard.";
    }

    // Points earned before logging in are saved under the new name.
    if (player_.getScore() > 0) {
        const std::string note = recordProgress();
        output << (note.empty() ? "\nCurrent score saved." : note);
    }

    return output.str();
}

// "save": saves immediately (scores also save automatically).
std::string Game::handleSave() {
    if (!isNamed()) {
        return "Log in first so the score has a name: login <name>";
    }

    if (player_.getScore() <= 0) {
        return "Nothing to save yet. Earn some points first.";
    }

    const std::string note = recordProgress();

    if (!note.empty()) {
        return note.substr(1);   // drop the leading newline
    }

    return "Saved " + player_.getName() + ": " +
           std::to_string(player_.getScore()) + " / " +
           std::to_string(MAX_SCORE) + " points.";
}

// "leaderboard": top 10 players, best game each.
std::string Game::handleLeaderboard() const {
    const std::vector<ScoreRecord> top = saves_.topScores(10);

    if (top.empty()) {
        return "No saved scores yet. Log in and finish a mission to get on the board.";
    }

    std::ostringstream output;

    output << "----- LEADERBOARD -----\n";
    output << std::left
           << std::setw(5) << "#"
           << std::setw(18) << "NAME"
           << std::setw(8) << "SCORE"
           << std::setw(10) << "MISSIONS"
           << "DATE\n";

    for (std::size_t i = 0; i < top.size(); ++i) {
        output << std::left
               << std::setw(5) << (i + 1)
               << std::setw(18) << top[i].name
               << std::setw(8) << top[i].score
               << std::setw(10) << (std::to_string(top[i].missions) + " / 2")
               << top[i].date;

        if (i + 1 < top.size()) {
            output << "\n";
        }
    }

    return output.str();
}
