
# HACKNET
### Cybersecurity Investigation and Network Simulation Game

## Team

### Aadi Jain: Core Game Engine and Web Development
- Core C++ game engine (`Game`: engine, network setup, Mission 1)
- `Device` and `Network` classes; network initialization and randomized vulnerable server selection
- Mission 1: Operation Network Breach, with randomized binary/decimal challenges
- Device inspection, connection and security management
- Terminal application (`main.cpp`)
- C++ HTTP server with cpp-httplib and the JSON API (`web_main.cpp`)
- Web dashboard in HTML, CSS and JavaScript (`web/`), backend integration and live updates

### Parnika Settipalli: Mission Development and Data Management
- `Player`, `Mission`, `CommandParser` and `SaveManager` classes
- Command parsing and input validation
- Mission 2: Operation Ghost Trace (router traffic logs, attacker IP tracing, Caesar cipher)
- Player score management and mission completion tracking
- Player login, name validation, automatic score saving and file handling
- Leaderboard generation and score retrieval
- Testing of mission progression and saved player records

### Shared
- Project planning and requirements; class design and UML
- CMake configuration and GitHub repository management
- Integration of the C++ components; testing, debugging and code improvements
- Documentation and final presentation

## Project Overview

HACKNET is a cybersecurity simulation game developed in C++17 for CSC 2210.

Players take on the role of cybersecurity investigators who explore a
fictional computer network, find a vulnerable server, trace the attacker
who broke into it, and decode the evidence left behind.

All network activity is simulated inside the game. No real network
traffic is sent or received.

The game runs two ways from the same `Game` engine:

- **HackNet**: a terminal version (`main.cpp`)
- **HackNetWeb**: a local web dashboard (`web_main.cpp` + `web/`), served at
  `http://localhost:8080` using cpp-httplib

## Missions

### Mission 1: Operation Network Breach (250 points)

1. **Identify the vulnerable server** (100 pts): inspect the servers until
   one reports a vulnerability.
2. **Solve the number conversion** (150 pts): connect to that server and
   convert a random number between binary and decimal.

### Mission 2: Operation Ghost Trace (250 points)

Unlocks after Mission 1. The server was secured, but an attacker got in first.

3. **Trace the attacker's IP** (100 pts): connect to `ROUTER-01`, read its
   traffic log, and find the external IP with repeated failed SSH logins
   followed by a success (a brute-force attack). A decoy IP with a single
   failed login is included. Submit it with `trace <ip>`.
4. **Decrypt the intercepted message** (150 pts): solve a Caesar cipher
   using the shift given in the hint, and submit it with `decode <word>`.

Every new game picks a different vulnerable server, a new conversion
problem, new log data with a new attacker IP, and a new cipher word and shift.

**Maximum score: 500**

## Saving and Leaderboard

- Players log in with `login <name>` (the web dashboard asks on the first
  visit; the terminal asks at startup). Names are 2-16 letters, numbers,
  `_` or `-`.
- Once logged in, the score saves automatically every time points are
  earned. `save` also saves on demand.
- `leaderboard` shows the top 10 players, using each player's best game.
- Scores live in `data/hacknet_scores.txt`, shared by both versions, so
  they survive restarts. Each line is `runId|name|score|missions|date`.
- Points earned before logging in carry over on first login. Logging in as
  a different player starts that player on a fresh game.
- The web dashboard remembers the name in the browser and signs the player
  back in automatically.

## Commands

| Command | Description |
|---|---|
| `scan` | Discover network devices |
| `inspect <device-id>` | Inspect a device |
| `connect <device-id>` | Connect to a device |
| `investigate` | Inspect the connected device |
| `mission` | View progress for both missions |
| `challenge` | View the active puzzle |
| `decode <answer>` | Submit a conversion or cipher answer |
| `logs` | Read router traffic logs (Mission 2, connected to ROUTER-01) |
| `trace <ip>` | Name the attacker's IP (Mission 2) |
| `login <name>` | Set your name so scores are saved |
| `save` | Save your current score now |
| `leaderboard` | Show the top saved scores |
| `status` | View investigator progress |
| `newgame` | Start a new investigation |
| `help` | Show all commands |

## Technologies

- C++17
- CLion
- CMake
- cpp-httplib (single header in `external/`)
- HTML, CSS, JavaScript (web dashboard)
- Git and GitHub

## Building and Running

1. Open the project in CLion (or run `cmake -S . -B build && cmake --build build`).
2. Run the **HackNetWeb** target.
3. Open `http://localhost:8080` in a browser.

To play in the terminal instead, run the **HackNet** target.

## Project Structure

- `main.cpp`: terminal entry point
- `web_main.cpp`: web server entry point and JSON API
- `include/`: header files
- `src/`: C++ implementation files
- `web/`: dashboard (`index.html`, `style.css`, `app.js`)
- `external/`: third-party headers (`httplib.h`)
- `data/`: saved scores (created on first save, not committed to Git)
- `docs/`: UML diagram (`uml.png`, `uml.mmd`) and final report

## Web API

| Endpoint | Purpose |
|---|---|
| `GET /api/health` | Version check |
| `GET /api/status` | Score, mission progress, and devices |
| `GET /api/challenge` | The active puzzle (403 if locked) |
| `GET /api/logs` | Router log entries (403 until read in game) |
| `GET /api/leaderboard` | Top 10 saved scores |
| `POST /api/command` | Runs any game command (request body is the command) |

## Class Design

```mermaid
classDiagram
    class Game {
        -Network network_
        -Player player_
        -Mission mission_
        -Mission traceMission_
        -CommandParser parser_
        -Challenge challenge_
        -Challenge cipher_
        -SaveManager saves_
        -vector~LogEntry~ logs_
        -string attackerIp_
        +execute(input) string
        +getActiveMission() int
        -handleInspect() string
        -handleDecode() string
        -handleLogs() string
        -handleTrace() string
        -handleLogin() string
        -recordProgress() string
        -generateChallenge() void
        -generateTraceEvidence() void
    }
    class Network {
        -vector~Device~ devices_
        +addDevice(device) void
        +findDevice(id) Device ptr
        +scan() string
    }
    class Device {
        -string id_
        -string type_
        -bool vulnerable_
        +inspect() string
        +secure() void
    }
    class Player {
        -string name_
        -int score_
        +setName(name) void
        +addScore(points) void
        +getScore() int
    }
    class Mission {
        -string title_
        -int reward_
        -bool completed_
        +complete() void
        +isCompleted() bool
    }
    class CommandParser {
        +parseCommand(input) string
        +parseArgument(input) string
    }
    class SaveManager {
        -string path_
        +saveRun(record) bool
        +loadAll() vector~ScoreRecord~
        +topScores(limit) vector~ScoreRecord~
        +bestScoreFor(name) int
        +isValidName(name)$ bool
    }
    class ScoreRecord {
        <<struct>>
        +string runId
        +string name
        +int score
        +int missions
        +string date
    }
    class Challenge {
        <<struct>>
        +string type
        +string question
        +string answer
        +string hint
    }
    class LogEntry {
        <<struct>>
        +string time
        +string sourceIp
        +string target
        +string protocol
        +string result
    }

    Game *-- Network
    Game *-- Player
    Game *-- "2" Mission
    Game *-- CommandParser
    Game *-- "2" Challenge
    Game *-- "many" LogEntry
    Network *-- "many" Device
    Game *-- SaveManager
    SaveManager ..> ScoreRecord : reads/writes
```

## Development Log

### Week 10: Project planning and foundation
- Project concept, GitHub repository, CLion + CMake setup, folder structure
- Identified the main classes and drew the first UML diagram

### Week 11: Core C++ implementation
- `Device`, `Network`, `Player` and `CommandParser` classes
- Terminal interface with `scan`, `inspect`, `help`, `status` and `exit`
- Handling of invalid commands and device IDs

### Week 12: Network investigation and first web integration
- Connect and investigate commands; first version of the `Mission` class
- First C++ HTTP server (cpp-httplib), HTML/CSS dashboard and API endpoint

### Week 13: Randomized challenges and interactive dashboard
- Randomized vulnerable server; Mission 1 with binary/decimal challenges
- Scoring, challenge unlocking, `newgame`
- Command and status API; JavaScript dashboard connected to the engine

### Week 14: Advanced missions, saving and improvements
- Mission 2: Operation Ghost Trace (router logs, attacker trace, Caesar cipher); maximum score 500
- `SaveManager`: login, automatic and manual saving, leaderboard
- `Game` refactored into one handler per command; expanded JSON API
- Redesigned dashboard; Doxygen-style documentation; updated README

### Final stage: testing and documentation
- End-to-end testing of both missions, scoring, saving and the leaderboard
- Updated UML diagram and final project report

## Course

CSC 2210 - Procedural and Object-Oriented C++

Fall 2026
