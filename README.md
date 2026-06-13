# NetWatch — Network Host Monitor

A lightweight network monitoring tool written in C++ that pings a list of hosts on a schedule, detects when they go offline, and logs all incidents with timestamps.

## Why I built this

Built as a practical project to mirror real-world IT support work — specifically the kind of system monitoring done in digital signage and infrastructure support roles. The goal was to understand what "is this device online?" looks like at a code level.

## What it does

- Reads a list of hosts from a config file (`hosts.txt`)
- Pings each host every N seconds (default: 30s)
- Detects **state changes** — only logs when something goes down or recovers
- Writes all incidents to `netwatch.log` with timestamps
- Works on Windows and Linux

## Project Structure

```
netwatch/
├── monitor.cpp     # Main source file
├── hosts.txt       # Host config (name, IP per line)
├── netwatch.log    # Generated at runtime
└── README.md
```

## Build & Run

**Linux / macOS**
```bash
g++ -o netwatch monitor.cpp
./netwatch                        # uses hosts.txt, 30s interval
./netwatch hosts.txt 60           # custom config, 60s interval
```

**Windows (MinGW)**
```bash
g++ -o netwatch.exe monitor.cpp
netwatch.exe
```

## Config file format

```
# Comment lines start with #
FriendlyName,IPorHostname

Google-DNS,8.8.8.8
Store-01-Screen,192.168.1.10
```

## Sample log output

```
[2025-08-14 18:03:01] === NetWatch started | 5 hosts | interval: 30s ===
[2025-08-14 18:03:35] INCIDENT   | Store-01-Screen (192.168.1.10) went OFFLINE
[2025-08-14 18:05:12] RECOVERED  | Store-01-Screen (192.168.1.10) is back ONLINE
```

## Phase roadmap

- [x] Phase 1 — Core: ping, config file, state-change logging
- [ ] Phase 2 — Uptime %: track up/down time per host, colour output
- [ ] Phase 3 — Reports: daily summary file, configurable alert thresholds
