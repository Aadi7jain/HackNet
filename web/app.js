/**
 * @file    app.js
 * @brief   Dashboard logic for HackNet: draws the network map, case file,
 *          workbench, router log, leaderboard and terminal.
 * @author  Aadi Jain
 * @course  CSC 2210 - Procedural and Object-Oriented C++, Fall 2026
 *
 * Every game action goes through POST /api/command, so the C++ engine
 * stays the single source of truth. This file only displays state that
 * it reads from /api/status, /api/challenge, /api/logs and
 * /api/leaderboard.
 */

"use strict";

// ---------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------

const $ = id => {
    const item = document.getElementById(id);
    if (!item) {
        throw new Error("Missing HTML element: " + id);
    }
    return item;
};

const SVG_NS = "http://www.w3.org/2000/svg";

/**
 * Creates an SVG element with attributes, optionally appended to a parent.
 */
function svg(tag, attributes = {}, parent = null) {
    const node = document.createElementNS(SVG_NS, tag);
    for (const [key, value] of Object.entries(attributes)) {
        node.setAttribute(key, value);
    }
    if (parent) {
        parent.append(node);
    }
    return node;
}

/**
 * Creates an HTML element. "text" sets textContent; "on..." keys add listeners.
 */
function html(tag, attributes = {}, children = []) {
    const node = document.createElement(tag);
    for (const [key, value] of Object.entries(attributes)) {
        if (key === "text") node.textContent = value;
        else if (key === "className") node.className = value;
        else if (key.startsWith("on")) node.addEventListener(key.slice(2), value);
        else if (value !== false && value !== null) node.setAttribute(key, value);
    }
    node.append(...children);
    return node;
}

// ---------------------------------------------------------------
// State
// ---------------------------------------------------------------

let state = null;
let busy = false;
let selectedId = null;
let workbenchKey = "";
let pickedIp = "";

const output = $("console-output");

// Where each device sits on the map (viewBox is 720 x 340).
const POSITIONS = {
    "ROUTER-01": { x: 330, y: 170 },
    "PC-01":     { x: 330, y: 292 },
    "SERVER-01": { x: 600, y: 58 },
    "SERVER-02": { x: 600, y: 170 },
    "SERVER-03": { x: 600, y: 282 }
};

const NODE_W = 136;
const NODE_H = 56;

// ---------------------------------------------------------------
// Terminal
// ---------------------------------------------------------------

/**
 * Appends a line to the terminal and scrolls to it.
 */
function log(message, kind = "") {
    const line = html("span", { className: kind, text: "\n" + message });
    output.append(line);
    output.scrollTop = output.scrollHeight;
}

// ---------------------------------------------------------------
// Network map
// ---------------------------------------------------------------

function securityOf(device) {
    return device.security.toLowerCase();  // unknown | secure | vulnerable
}

/**
 * Draws the network map: firewall, links, intruder and device nodes.
 */
function drawMap() {
    const map = $("network-map");
    map.replaceChildren();

    const router = POSITIONS["ROUTER-01"];
    const m2 = state.mission2;

    // Firewall boundary and zone captions
    svg("line", { x1: 160, y1: 24, x2: 160, y2: 320, class: "firewall-line" }, map);
    svg("text", { x: 168, y: 318, class: "map-caption" }, map).textContent = "Firewall";
    svg("text", { x: 20, y: 34, class: "map-caption" }, map).textContent = "Internet";
    svg("text", { x: 176, y: 34, class: "map-caption" }, map).textContent = "Internal network";

    // Links from the router to every device
    const links = svg("g", {}, map);

    for (const device of state.devices) {
        if (device.id === "ROUTER-01") continue;

        const p = POSITIONS[device.id];
        if (!p) continue;

        let d;
        if (p.x === router.x) {
            d = `M${router.x} ${router.y + NODE_H / 2} V${p.y - NODE_H / 2}`;
        } else {
            d = `M${router.x + NODE_W / 2} ${router.y} H480 V${p.y} H${p.x - NODE_W / 2}`;
        }

        const active = state.connectedDevice === device.id;
        svg("path", { d, class: "map-link" + (active ? " is-active" : "") }, links);
    }

    // Uplink to the internet
    svg("path", {
        d: `M${router.x - NODE_W / 2} ${router.y} H140`,
        class: "map-link"
    }, links);

    // Intruder (Mission 2)
    if (m2.unlocked) {
        drawIntruder(map, router);
    }

    // Device nodes
    for (const device of state.devices) {
        const p = POSITIONS[device.id];
        if (p) drawNode(map, device, p);
    }
}

/**
 * Draws the Mission 2 attacker outside the firewall (unknown, then blocked).
 */
function drawIntruder(map, router) {
    const m2 = state.mission2;
    const known = m2.traced;
    const y = router.y;

    svg("path", {
        d: `M134 ${y} H${router.x - NODE_W / 2}`,
        class: "map-link " + (known ? "is-cut" : "is-hostile")
    }, map);

    if (known) {
        // A block mark on the firewall
        const g = svg("g", { stroke: "#c8323c", "stroke-width": 3, "stroke-linecap": "round" }, map);
        svg("line", { x1: 152, y1: y - 8, x2: 168, y2: y + 8 }, g);
        svg("line", { x1: 168, y1: y - 8, x2: 152, y2: y + 8 }, g);
    }

    svg("rect", {
        x: 14, y: y - 26, width: 120, height: 52, rx: 6,
        class: "intruder-box" + (known ? "" : " is-unknown")
    }, map);

    const label = svg("text", { x: 74, y: y - 3, "text-anchor": "middle", class: "intruder-id" }, map);
    label.textContent = known ? m2.attackerIp : "Unknown";

    const sub = svg("text", { x: 74, y: y + 15, "text-anchor": "middle", class: "node-type" }, map);
    sub.textContent = known ? "Blocked" : "Intruder";
}

/**
 * Draws one clickable device box, coloured by its security state.
 */
function drawNode(map, device, p) {
    const security = securityOf(device);
    const connected = state.connectedDevice === device.id;

    const classes = ["node"];
    if (connected) classes.push("is-connected");
    if (selectedId === device.id) classes.push("is-selected");
    if (security === "vulnerable") classes.push("is-vulnerable");

    const g = svg("g", {
        class: classes.join(" "),
        tabindex: 0,
        role: "button",
        "aria-label": `${device.id}, ${device.type}, ${device.security}` +
            (connected ? ", connected" : "")
    }, map);

    svg("rect", {
        x: p.x - NODE_W / 2, y: p.y - NODE_H / 2,
        width: NODE_W, height: NODE_H, rx: 6,
        class: "node-box"
    }, g);

    svg("circle", {
        cx: p.x + NODE_W / 2 - 14, cy: p.y - NODE_H / 2 + 14, r: 5,
        class: "node-dot " + security
    }, g);

    const id = svg("text", { x: p.x - NODE_W / 2 + 14, y: p.y - 2, class: "node-id" }, g);
    id.textContent = device.id;

    const type = svg("text", { x: p.x - NODE_W / 2 + 14, y: p.y + 16, class: "node-type" }, g);
    type.textContent = connected ? device.type + ", connected" : device.type;

    const select = () => {
        selectedId = device.id;
        render();
    };

    g.addEventListener("click", select);
    g.addEventListener("keydown", event => {
        if (event.key === "Enter" || event.key === " ") {
            event.preventDefault();
            select();
        }
    });
}

// ---------------------------------------------------------------
// Device detail
// ---------------------------------------------------------------

/**
 * Shows the selected device with its Inspect / Connect buttons.
 */
function drawDetail() {
    const panel = $("device-detail");
    panel.replaceChildren();

    const device = state.devices.find(d => d.id === selectedId);

    if (!device) {
        panel.append(html("p", {
            className: "detail-empty",
            text: "Select a device on the map to see its actions."
        }));
        return;
    }

    const security = securityOf(device);
    const connected = state.connectedDevice === device.id;

    const badges = html("div", { style: "display:flex;gap:6px;flex-wrap:wrap" }, [
        html("span", {
            className: "badge " + security,
            text: security === "unknown" ? "Not inspected" : device.security
        })
    ]);

    if (connected) {
        badges.append(html("span", { className: "badge connected", text: "Connected" }));
    }

    const actions = html("div", { className: "detail-actions" }, [
        html("button", {
            className: "btn btn-quiet", type: "button", text: "Inspect",
            onclick: () => runCommand("inspect " + device.id)
        }),
        html("button", {
            className: "btn btn-primary", type: "button",
            text: connected ? "Connected" : "Connect",
            disabled: connected ? "" : false,
            onclick: () => runCommand("connect " + device.id)
        })
    ]);

    if (device.id === "ROUTER-01" && state.mission2.unlocked && connected) {
        actions.append(html("button", {
            className: "btn btn-quiet", type: "button", text: "Read traffic logs",
            onclick: () => runCommand("logs")
        }));
    }

    panel.append(
        html("div", {}, [
            html("p", { className: "detail-id", text: device.id }),
            html("p", { className: "detail-type", text: device.type })
        ]),
        badges,
        actions
    );
}

// ---------------------------------------------------------------
// Case file
// ---------------------------------------------------------------

function setStep(id, done, active) {
    const step = $(id);
    step.classList.toggle("is-done", done);
    step.classList.toggle("is-active", !done && active);
}

/**
 * Updates the four mission steps, the next-move hint and the score bar.
 */
function drawCaseFile() {
    const m1 = state.mission1;
    const m2 = state.mission2;

    setStep("step-identify", m1.identified, !m1.identified);
    setStep("step-convert", m1.completed, m1.identified);
    setStep("step-trace", m2.traced, m2.unlocked);
    setStep("step-decrypt", m2.completed, m2.traced);

    $("mission-2").classList.toggle("is-locked", !m2.unlocked);

    $("next-step-text").textContent = nextStep();

    $("player-score").textContent = state.score;
    $("max-score").textContent = state.maxScore;
    $("score-fill").style.width = (state.score / state.maxScore * 100) + "%";
}

/**
 * Returns a plain-language hint for what the player should do next.
 */
function nextStep() {
    const m1 = state.mission1;
    const m2 = state.mission2;
    const weak = state.devices.find(d => d.security === "Vulnerable");

    if (!m1.identified) {
        return "Inspect each server on the map. One of them has a weakness.";
    }
    if (!m1.completed && !m1.challengeUnlocked) {
        return `Connect to ${weak ? weak.id : "the vulnerable server"} to open its challenge.`;
    }
    if (!m1.completed) {
        return "Solve the number conversion in the workbench.";
    }
    if (!m2.logsViewed) {
        return m2.logsAvailable
            ? "Read the traffic logs stored on ROUTER-01."
            : "Connect to ROUTER-01. Its logs show who got in.";
    }
    if (!m2.traced) {
        return "Find the IP with several failed logins, then trace it.";
    }
    if (!m2.completed) {
        return "Decrypt the message the attacker left behind.";
    }
    return "Case closed. Start a new investigation to play again.";
}

// ---------------------------------------------------------------
// Workbench
// ---------------------------------------------------------------

/**
 * Decides which puzzle the workbench should show right now.
 */
function workbenchMode() {
    const m1 = state.mission1;
    const m2 = state.mission2;

    if (!m1.completed) return m1.challengeUnlocked ? "m1-challenge" : "m1-locked";
    if (!m2.logsViewed) return "m2-logs";
    if (!m2.traced) return "m2-trace";
    if (!m2.completed) return "m2-cipher";
    return "done";
}

function setWorkbenchHeader(title, subtitle, tag, tagClass) {
    $("workbench-title").textContent = title;
    $("workbench-subtitle").textContent = subtitle;
    const stateTag = $("workbench-state");
    stateTag.textContent = tag;
    stateTag.className = "state-tag " + tagClass;
}

function answerForm(label, placeholder, command, inputMode) {
    const input = html("input", {
        id: "answer-input", type: "text", placeholder,
        autocomplete: "off", spellcheck: "false", required: "",
        inputmode: inputMode
    });

    if (command === "trace" && pickedIp) {
        input.value = pickedIp;
    }

    const form = html("form", {
        className: "answer-form",
        onsubmit: event => {
            event.preventDefault();
            const value = input.value.trim();
            if (value) runCommand(command + " " + value);
        }
    }, [
        html("label", { for: "answer-input", text: label }),
        input,
        html("button", {
            className: "btn btn-primary", type: "submit",
            text: command === "trace" ? "Trace IP" : "Submit answer"
        }),
        html("p", { id: "answer-feedback", className: "feedback", "aria-live": "polite" })
    ]);

    return form;
}

function placeValues(bits) {
    const row = html("div", { className: "place-values", "aria-hidden": "true" });
    const padded = bits.padStart(8, "0");
    for (let i = 0; i < padded.length; i++) {
        const weight = 2 ** (padded.length - 1 - i);
        row.append(html("span", {
            className: padded[i] === "1" ? "is-on" : "",
            text: String(weight)
        }));
    }
    return row;
}

/**
 * Rebuilds the workbench only when the puzzle changes, so typed
 * answers and feedback are not wiped by every refresh.
 */
async function drawWorkbench() {
    const mode = workbenchMode();
    const m2 = state.mission2;

    let challenge = null;
    if (mode === "m1-challenge" || mode === "m2-cipher") {
        const response = await fetch("/api/challenge", { cache: "no-store" });
        if (response.ok) challenge = await response.json();
    }

    const key = [mode, challenge ? challenge.question : "",
                 state.connectedDevice, state.mission1.identified].join("|");

    if (key === workbenchKey) return;   // keep typed answers and feedback
    workbenchKey = key;

    const body = $("workbench-body");
    body.replaceChildren();

    if (mode === "m1-locked") {
        setWorkbenchHeader("Security challenge", "Operation Network Breach", "Locked", "");
        body.append(html("p", {
            className: "locked-note",
            text: state.mission1.identified
                ? "You found the weak server. Connect to it to open the challenge."
                : "Inspect the servers to find the vulnerable one. Its challenge opens once you connect."
        }));
        return;
    }

    if (mode === "m1-challenge" && challenge) {
        setWorkbenchHeader("Security challenge", "Operation Network Breach", "Open", "is-open");

        const isBinary = challenge.type === "Binary to Decimal";
        const left = html("div", {}, [
            html("p", { className: "puzzle-kind", text: challenge.type }),
            html("p", { className: "puzzle-value", text: challenge.question })
        ]);

        if (isBinary) {
            left.append(
                placeValues(challenge.question),
                html("p", {
                    className: "puzzle-hint",
                    text: "Each 1 switches on the value above it. Add the values that are on."
                })
            );
        } else {
            left.append(html("p", {
                className: "puzzle-hint",
                text: "Find the largest power of two that fits, subtract it, and repeat. " +
                      "Write a 1 for each power you used and a 0 for each you skipped."
            }));
        }

        body.append(html("div", { className: "puzzle" }, [
            left,
            answerForm(isBinary ? "Decimal value" : "Binary value",
                       isBinary ? "e.g. 42" : "e.g. 101010", "decode", "numeric")
        ]));
        return;
    }

    if (mode === "m2-logs") {
        setWorkbenchHeader("Follow the trail", "Operation Ghost Trace", "Open", "is-open");

        const connected = state.connectedDevice === "ROUTER-01";
        body.append(html("div", { className: "locked-note" }, [
            html("p", {
                text: "Someone logged into the server before you secured it. " +
                      "ROUTER-01 keeps a record of all traffic."
            }),
            html("button", {
                className: "btn btn-primary", type: "button",
                style: "margin-top:14px",
                text: connected ? "Read traffic logs" : "Connect to ROUTER-01",
                onclick: () => runCommand(connected ? "logs" : "connect ROUTER-01")
            })
        ]));
        return;
    }

    if (mode === "m2-trace") {
        setWorkbenchHeader("Trace the attacker", "Operation Ghost Trace", "Open", "is-open");
        body.append(html("div", { className: "puzzle" }, [
            html("div", {}, [
                html("p", { className: "puzzle-kind", text: "What a brute-force attack looks like" }),
                html("p", {
                    className: "puzzle-hint",
                    text: "One address tries to log in again and again, fails, and then " +
                          "finally gets in. A single failed login is usually just a typo."
                })
            ]),
            answerForm("Attacker IP address", "e.g. 203.0.113.5", "trace", "decimal")
        ]));
        return;
    }

    if (mode === "m2-cipher" && challenge) {
        setWorkbenchHeader("Intercepted message", "Operation Ghost Trace", "Open", "is-open");
        body.append(html("div", { className: "puzzle" }, [
            html("div", {}, [
                html("p", { className: "puzzle-kind", text: challenge.type }),
                html("p", { className: "puzzle-value is-cipher", text: challenge.question }),
                html("p", { className: "puzzle-hint", text: challenge.hint })
            ]),
            answerForm("Decrypted word", "e.g. MALWARE", "decode", "text")
        ]));
        return;
    }

    if (mode === "done") {
        setWorkbenchHeader("Investigation closed", "Both operations complete", "Done", "is-done");
        body.append(html("div", { className: "case-closed" }, [
            html("strong", { text: `${state.score} / ${state.maxScore}` }),
            html("p", {
                text: `The server is secured and ${state.mission2.attackerIp} is blocked ` +
                      "at the firewall. Start a new investigation for a different server, " +
                      "new logs and new puzzles."
            })
        ]));
    }
}

// ---------------------------------------------------------------
// Logs table
// ---------------------------------------------------------------

/**
 * Fills the router log table once the player has read the logs in game.
 */
async function drawLogs() {
    const panel = $("logs-panel");
    const m2 = state.mission2;

    if (!m2.unlocked || !m2.logsViewed) {
        panel.hidden = true;
        return;
    }

    const response = await fetch("/api/logs", { cache: "no-store" });
    if (!response.ok) {
        panel.hidden = true;
        return;
    }

    const data = await response.json();
    const rows = $("log-rows");
    rows.replaceChildren();

    for (const entry of data.entries) {
        let resultClass = "result-ok";
        if (entry.result.includes("FAILED")) resultClass = "result-fail";
        if (entry.result.includes("OUTBOUND")) resultClass = "result-alert";

        const pick = () => {
            pickedIp = entry.source;
            const input = document.getElementById("answer-input");
            if (input && workbenchMode() === "m2-trace") {
                input.value = entry.source;
                input.focus();
            }
            for (const row of rows.children) {
                row.classList.toggle("is-picked", row.dataset.ip === pickedIp);
            }
        };

        const row = html("tr", {
            tabindex: 0,
            "data-ip": entry.source,
            className: entry.source === pickedIp ? "is-picked" : "",
            onclick: pick,
            onkeydown: event => {
                if (event.key === "Enter") pick();
            }
        }, [
            html("td", { text: entry.time }),
            html("td", { text: entry.source }),
            html("td", { text: entry.target }),
            html("td", { text: entry.protocol }),
            html("td", { className: resultClass, text: entry.result })
        ]);

        rows.append(row);
    }

    panel.hidden = false;
}

// ---------------------------------------------------------------
// Player name + leaderboard
// ---------------------------------------------------------------

const NAME_KEY = "hacknet-player";
const NAME_RULE = /^[A-Za-z0-9_-]{2,16}$/;

// Remember the name in this browser, if storage is available.
function rememberName(name) {
    try { localStorage.setItem(NAME_KEY, name); } catch (error) { /* ignore */ }
}

function rememberedName() {
    try { return localStorage.getItem(NAME_KEY) || ""; } catch (error) { return ""; }
}

/**
 * Shows the logged-in name and best score in the top bar.
 */
function drawPlayer() {
    const chip = $("player-chip");
    chip.classList.toggle("is-guest", !state.named);

    $("player-name").textContent = state.named ? state.playerName : "Log in to save scores";
    $("player-best").textContent =
        state.named && state.bestScore >= 0 ? `Best ${state.bestScore} / ${state.maxScore}` : "";
}

/**
 * Loads and draws the top saved scores, highlighting the current player.
 */
async function drawLeaderboard() {
    const response = await fetch("/api/leaderboard", { cache: "no-store" });
    if (!response.ok) return;

    const data = await response.json();
    const list = $("leaderboard-list");
    list.replaceChildren();

    for (const entry of data.entries) {
        const you = state.named &&
            entry.name.toLowerCase() === state.playerName.toLowerCase();

        list.append(html("li", { className: you ? "is-you" : "" }, [
            html("span", {}, [
                html("span", { className: "board-name", text: entry.name + (you ? " (you)" : "") }),
                html("span", {
                    className: "board-meta",
                    text: `${entry.missions} of 2 missions, ${entry.date}`
                })
            ]),
            html("span", { className: "board-score", text: String(entry.score) })
        ]));
    }

    $("leaderboard-empty").hidden = data.entries.length > 0;
}

function openLogin() {
    const dialog = $("login-dialog");
    $("login-name").value = state && state.named ? state.playerName : rememberedName();
    $("login-error").textContent = "";
    if (!dialog.open) dialog.showModal();
    $("login-name").focus();
}

/**
 * Sends "login <name>" and remembers the name in this browser on success.
 */
async function login(name) {
    const result = await runCommand("login " + name);
    const ok = typeof result === "string" &&
        /^(Logged in|Welcome back)/.test(result);
    if (ok) rememberName(name);
    return { ok, result };
}

$("login-form").addEventListener("submit", async event => {
    event.preventDefault();

    const name = $("login-name").value.trim();

    if (!NAME_RULE.test(name)) {
        $("login-error").textContent = "That name doesn't fit the rule above.";
        return;
    }

    const { ok, result } = await login(name);

    if (ok) {
        $("login-dialog").close();
    } else {
        $("login-error").textContent = result ? result.split("\n")[0] : "Try again in a moment.";
    }
});

$("login-skip").addEventListener("click", () => $("login-dialog").close());
$("player-chip").addEventListener("click", openLogin);

// ---------------------------------------------------------------
// Render + server calls
// ---------------------------------------------------------------

function render() {
    drawCaseFile();
    drawMap();
    drawDetail();
}

/**
 * Fetches game state from the server and redraws everything.
 */
async function refresh() {
    const response = await fetch("/api/status", { cache: "no-store" });
    if (!response.ok) {
        throw new Error("Status request failed: " + response.status);
    }

    state = await response.json();

    const status = $("server-status");
    status.textContent = "Engine online";
    status.className = "link-status online";

    render();
    drawPlayer();
    await drawWorkbench();
    await drawLogs();
    await drawLeaderboard();
}

/**
 * Sends one command to the C++ engine, logs the reply and refreshes.
 * @returns {Promise<string|null>} The engine's reply, or null if busy/failed.
 */
async function runCommand(command) {
    const trimmed = command.trim();
    if (!trimmed || busy) return null;

    busy = true;
    log("$ " + trimmed, "echo");
    let result = null;

    try {
        const response = await fetch("/api/command", {
            method: "POST",
            headers: { "Content-Type": "text/plain" },
            body: trimmed
        });

        if (!response.ok) {
            throw new Error("Command failed: " + response.status);
        }

        result = await response.text();
        const action = trimmed.split(/\s+/)[0].toLowerCase();
        const failed = /^(ACCESS DENIED|DECRYPTION FAILED|TRACE FAILED|Device not found|Challenge locked|Cipher locked|Router logs are locked|Usage:|Unknown command|Logs are stored|Review the router|Nothing to trace|Connect to a device|Invalid name|That name is reserved|Log in first|Nothing to save|Warning)/.test(result);

        log(result, failed ? "err" : "");

        if (action === "newgame") {
            pickedIp = "";
            selectedId = null;
            workbenchKey = "";
        }

        if (action === "trace" && result.includes("TRACE CONFIRMED")) {
            pickedIp = trimmed.split(/\s+/)[1];
        }

        // Follow the player's focus on the map.
        if ((action === "connect" || action === "inspect") && !failed) {
            const id = trimmed.split(/\s+/)[1];
            if (id) selectedId = id.toUpperCase();
        }

        await refresh();

        // Show puzzle feedback under the form if it is still there.
        if (action === "decode" || action === "trace") {
            const feedback = document.getElementById("answer-feedback");
            if (feedback) {
                feedback.textContent = result.split("\n")[0];
                feedback.className = "feedback " + (failed ? "error" : "success");
            }
        }
    } catch (error) {
        log("Error: " + error.message, "err");
    } finally {
        busy = false;
    }

    return result;
}

// ---------------------------------------------------------------
// Wiring
// ---------------------------------------------------------------

$("command-form").addEventListener("submit", event => {
    event.preventDefault();
    const input = $("command-input");
    const command = input.value;
    input.value = "";
    runCommand(command);
});

document.querySelectorAll("[data-command]").forEach(button => {
    button.addEventListener("click", () => runCommand(button.dataset.command));
});

$("new-game-button").addEventListener("click", () => runCommand("newgame"));

$("clear-console").addEventListener("click", () => {
    output.textContent = "Terminal cleared.";
});

/**
 * Checks the server version, draws the first state, and signs the
 * player back in (or asks for a name on the first visit).
 */
async function initialize() {
    busy = true;

    try {
        const response = await fetch("/api/health", { cache: "no-store" });
        if (!response.ok) throw new Error("Server unavailable.");

        const health = await response.json();
        if (health.version !== "week14-save") {
            throw new Error("Wrong backend version. Rebuild and run HackNetWeb.");
        }

        await refresh();
        log("Connected to the C++ engine.");
    } catch (error) {
        const status = $("server-status");
        status.textContent = "Engine offline";
        status.className = "link-status offline";
        log("Could not start: " + error.message, "err");
    } finally {
        busy = false;
    }

    // Sign the player back in, or ask for a name on the first visit.
    if (state && !state.named) {
        const saved = rememberedName();
        if (saved && (await login(saved)).ok) return;
        openLogin();
    }
}

initialize();
