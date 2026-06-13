// ============================================================
//  NetWatch - Network Host Monitor
//  Phase 1: Core Monitoring Engine
//  Author  : Bheki Fakude
//  Purpose : Pings a list of hosts on a schedule, logs
//            status changes to a file and console.
// ============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

// ─── Data Structures ────────────────────────────────────────

struct Host {
    std::string name;       // friendly label e.g. "Store-01-Screen"
    std::string address;    // IP or hostname    e.g. "192.168.1.10"
    bool        lastStatus; // true = online, false = offline
};

// ─── Utility: Current timestamp as string ───────────────────

std::string currentTimestamp() {
    std::time_t now = std::time(nullptr);
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    return std::string(buf);
}

// ─── Load hosts from config file ────────────────────────────
//
//  hosts.txt format (one host per line):
//      Store-01-Screen,192.168.1.10
//      Store-02-Screen,192.168.1.11
//      Google-DNS,8.8.8.8
//
std::vector<Host> loadHosts(const std::string& filepath) {
    std::vector<Host> hosts;
    std::ifstream file(filepath);

    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot open config file: " << filepath << "\n";
        return hosts;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue; // skip blanks/comments

        std::istringstream ss(line);
        std::string name, address;

        if (std::getline(ss, name, ',') && std::getline(ss, address)) {
            // trim any trailing whitespace/carriage return
            if (!address.empty() && address.back() == '\r')
                address.pop_back();

            hosts.push_back({name, address, true}); // assume online at start
        }
    }
    return hosts;
}

// ─── Ping a single host ─────────────────────────────────────
//
//  Uses the OS ping command with a 1-packet, 1-second timeout.
//  Returns true if host responds, false if unreachable.
//
bool pingHost(const std::string& address) {
    std::string command;

#ifdef _WIN32
    // Windows: -n 1 packet, -w 1000ms timeout, redirect output to null
    command = "ping -n 1 -w 1000 " + address + " > nul 2>&1";
#else
    // Linux/macOS: -c 1 packet, -W 1 second timeout
    command = "ping -c 1 -W 1 " + address + " > /dev/null 2>&1";
#endif

    int result = std::system(command.c_str());
    return result == 0;
}

// ─── Log an event to file and console ───────────────────────

void logEvent(std::ofstream& logFile, const std::string& message) {
    std::string entry = "[" + currentTimestamp() + "] " + message;
    std::cout << entry << "\n";
    logFile  << entry << "\n";
    logFile.flush(); // write immediately — don't buffer
}

// ─── Check all hosts, log only on status change ─────────────

void checkHosts(std::vector<Host>& hosts, std::ofstream& logFile) {
    for (Host& host : hosts) {
        bool online = pingHost(host.address);

        if (online && !host.lastStatus) {
            // was offline, now back online
            logEvent(logFile, "RECOVERED  | " + host.name + " (" + host.address + ") is back ONLINE");
            host.lastStatus = true;
        }
        else if (!online && host.lastStatus) {
            // was online, now offline — this is the important one
            logEvent(logFile, "INCIDENT   | " + host.name + " (" + host.address + ") went OFFLINE");
            host.lastStatus = false;
        }
        else {
            // no change — just print a quiet status line to console (not to log)
            std::string status = online ? "OK" : "DOWN";
            std::cout << "  [" << currentTimestamp() << "] CHECK " << status
                      << "  | " << host.name << " (" << host.address << ")\n";
        }
    }
}

// ─── Simple cross-platform sleep (seconds) ──────────────────

void sleepSeconds(int seconds) {
#ifdef _WIN32
    Sleep(seconds * 1000); // Windows Sleep takes milliseconds
#else
    sleep(seconds);        // POSIX sleep takes seconds
#endif
}

// ─── Entry Point ─────────────────────────────────────────────

int main(int argc, char* argv[]) {

    // --- Config ---
    std::string configFile = "hosts.txt";  // default config path
    std::string logPath    = "netwatch.log";
    int         interval   = 30;           // seconds between checks

    // Allow user to pass a custom config file as argument
    if (argc > 1) configFile = argv[1];
    if (argc > 2) interval   = std::atoi(argv[2]);

    // --- Load hosts ---
    std::vector<Host> hosts = loadHosts(configFile);
    if (hosts.empty()) {
        std::cerr << "[ERROR] No hosts loaded. Check your hosts.txt file.\n";
        return 1;
    }

    // --- Open log file (append mode) ---
    std::ofstream logFile(logPath, std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "[ERROR] Cannot open log file: " << logPath << "\n";
        return 1;
    }

    // --- Startup banner ---
    logEvent(logFile, "=== NetWatch started | " + std::to_string(hosts.size())
             + " hosts | interval: " + std::to_string(interval) + "s ===");

    std::cout << "\n  Monitoring " << hosts.size() << " host(s). "
              << "Press Ctrl+C to stop.\n\n";

    // --- Main loop ---
    while (true) {
        checkHosts(hosts, logFile);
        std::cout << "  --- next check in " << interval << "s ---\n\n";
        sleepSeconds(interval);
    }

    return 0;
}
