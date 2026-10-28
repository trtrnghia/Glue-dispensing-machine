/**
 * ============================================================================
 * Project: Glue Dispensing Machine (GLUE01)
 * File: GcodeExecute.cpp
 * Description: Ultra-high performance C++ G-code streaming & motion controller
 *              for MKS Gen L (Marlin 2.1.2.5) via USB Serial.
 *
 * Complexity: O(1) space per line, O(L) in-place parsing, O(N) linear stream.
 * Platform: Windows (Native Win32 Serial API with sub-millisecond latency).
 * ============================================================================
 */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <chrono>
#include <thread>
#include <cstring>
#include <cctype>
#include <iomanip>
#include <algorithm>

// ============================================================================
// 1. FAST G-CODE PARSER & UTILITIES (O(1) memory, O(L) time where L = length)
// ============================================================================

namespace GcodeUtil {

    /**
     * @brief Cleans G-code line in-place: strips comments (;, ()), line numbers (N...), trims spaces.
     * Complexity: O(L) time, O(1) allocations.
     */
    inline std::string cleanLine(std::string_view raw) {
        // Strip comments starting with ';'
        size_t commentPos = raw.find(';');
        if (commentPos != std::string_view::npos) {
            raw = raw.substr(0, commentPos);
        }

        // Trim leading whitespace
        while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t' || raw.front() == '\r' || raw.front() == '\n')) {
            raw.remove_prefix(1);
        }

        // Trim trailing whitespace
        while (!raw.empty() && (raw.back() == ' ' || raw.back() == '\t' || raw.back() == '\r' || raw.back() == '\n')) {
            raw.remove_suffix(1);
        }

        // Handle inline parenthesis comments: "(...)"
        std::string result;
        result.reserve(raw.size());
        bool inParen = false;
        for (char c : raw) {
            if (c == '(') { inParen = true; continue; }
            if (c == ')') { inParen = false; continue; }
            if (!inParen) { result.push_back(c); }
        }

        // Strip line number if present: e.g. "N123 G1 X10"
        std::string_view sv(result);
        if (!sv.empty() && (sv.front() == 'N' || sv.front() == 'n')) {
            size_t i = 1;
            while (i < sv.size() && std::isdigit(static_cast<unsigned char>(sv[i]))) i++;
            while (i < sv.size() && (sv[i] == ' ' || sv[i] == '\t')) i++;
            sv.remove_prefix(i);
            result = std::string(sv);
        }

        return result;
    }

    /**
     * @brief Ultra-fast check if command is motion G-code: G0, G1, G2, G3, G28 (or G00..G03).
     * Complexity: O(1) CPU cycles.
     */
    inline bool isMotionCommand(std::string_view clean) {
        if (clean.empty()) return false;
        if (clean[0] != 'G' && clean[0] != 'g') return false;

        // Skip 'G'
        std::string_view sub = clean.substr(1);
        if (sub.empty()) return false;

        // Case: "G28" (Homing)
        if (sub.rfind("28", 0) == 0) {
            return (sub.size() == 2 || sub[2] == ' ' || sub[2] == '\t');
        }
        // Case: "G00", "G01", "G02", "G03"
        if (sub.size() >= 2 && sub[0] == '0' && (sub[1] >= '0' && sub[1] <= '3')) {
            return (sub.size() == 2 || sub[2] == ' ' || sub[2] == '\t');
        }
        // Case: "G0", "G1", "G2", "G3"
        if (sub[0] >= '0' && sub[0] <= '3') {
            return (sub.size() == 1 || sub[1] == ' ' || sub[1] == '\t');
        }

        return false;
    }

    /**
     * @brief Extracts first command token (e.g. "G1", "M84") in uppercase.
     */
    inline std::string getCommandWord(std::string_view clean) {
        size_t end = clean.find_first_of(" \t\r\n");
        std::string word(clean.substr(0, end));
        for (char& c : word) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return word;
    }
}

// ============================================================================
// 2. NATIVE WIN32 SERIAL DRIVER (Sub-millisecond USB UART for MKS Gen L)
// ============================================================================

class Win32Serial {
private:
    HANDLE hSerial;
    char rxBuffer[8192];
    size_t rxHead;
    size_t rxTail;

public:
    Win32Serial() : hSerial(INVALID_HANDLE_VALUE), rxHead(0), rxTail(0) {}

    ~Win32Serial() {
        close();
    }

    bool isOpen() const {
        return hSerial != INVALID_HANDLE_VALUE;
    }

    bool open(const std::string& portName, uint32_t baudrate) {
        close();

        // Format port path: "\\.\COMx" to support COM10+
        std::string fullPath = "\\\\.\\" + portName;

        hSerial = CreateFileA(
            fullPath.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,              // Must be opened with exclusive access
            NULL,           // Default security
            OPEN_EXISTING,  // Must use OPEN_EXISTING
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );

        if (hSerial == INVALID_HANDLE_VALUE) {
            return false;
        }

        // Set device driver buffer sizes (16 KB)
        SetupComm(hSerial, 16384, 16384);

        // Configure DCB (baudrate, 8N1, no hardware flow control)
        DCB dcbSerialParams = { 0 };
        dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

        if (!GetCommState(hSerial, &dcbSerialParams)) {
            close();
            return false;
        }

        dcbSerialParams.BaudRate = baudrate;
        dcbSerialParams.ByteSize = 8;
        dcbSerialParams.StopBits = ONESTOPBIT;
        dcbSerialParams.Parity   = NOPARITY;
        dcbSerialParams.fBinary  = TRUE;
        dcbSerialParams.fDtrControl = DTR_CONTROL_ENABLE; // Auto-reset Arduino Mega bootloader
        dcbSerialParams.fRtsControl = RTS_CONTROL_ENABLE;
        dcbSerialParams.fOutxCtsFlow = FALSE;
        dcbSerialParams.fOutxDsrFlow = FALSE;
        dcbSerialParams.fOutX = FALSE;
        dcbSerialParams.fInX  = FALSE;

        if (!SetCommState(hSerial, &dcbSerialParams)) {
            close();
            return false;
        }

        // Set responsive non-blocking read timeouts
        COMMTIMEOUTS timeouts = { 0 };
        timeouts.ReadIntervalTimeout = 20;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.ReadTotalTimeoutMultiplier = 0;
        timeouts.WriteTotalTimeoutConstant = 1000;
        timeouts.WriteTotalTimeoutMultiplier = 1;

        if (!SetCommTimeouts(hSerial, &timeouts)) {
            close();
            return false;
        }

        // Purge any stale buffer data
        PurgeComm(hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_TXABORT);
        rxHead = 0;
        rxTail = 0;

        return true;
    }

    void close() {
        if (hSerial != INVALID_HANDLE_VALUE) {
            CloseHandle(hSerial);
            hSerial = INVALID_HANDLE_VALUE;
        }
        rxHead = 0;
        rxTail = 0;
    }

    bool writeString(std::string_view str) {
        if (!isOpen()) return false;

        DWORD bytesWritten = 0;
        const char* ptr = str.data();
        DWORD remaining = static_cast<DWORD>(str.size());

        while (remaining > 0) {
            DWORD chunkWritten = 0;
            if (!WriteFile(hSerial, ptr, remaining, &chunkWritten, NULL) || chunkWritten == 0) {
                return false;
            }
            remaining -= chunkWritten;
            ptr += chunkWritten;
        }
        return true;
    }

    /**
     * @brief Buffered, high-speed line reader. Reads until '\n' or timeout.
     */
    bool readLine(std::string& lineOut, uint32_t timeoutMs = 25000) {
        lineOut.clear();
        if (!isOpen()) return false;

        auto startTime = std::chrono::steady_clock::now();

        while (true) {
            // Check internal buffer for newline
            while (rxHead < rxTail) {
                char c = rxBuffer[rxHead++];
                if (c == '\n') {
                    // Trim trailing \r if present
                    if (!lineOut.empty() && lineOut.back() == '\r') {
                        lineOut.pop_back();
                    }
                    return true;
                }
                lineOut.push_back(c);
            }

            // Reset pointers
            rxHead = 0;
            rxTail = 0;

            // Check timeout
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - startTime
            ).count();

            if (elapsed >= timeoutMs) {
                return false; // Timeout
            }

            // Read next chunk from UART
            DWORD bytesRead = 0;
            if (ReadFile(hSerial, rxBuffer, sizeof(rxBuffer), &bytesRead, NULL) && bytesRead > 0) {
                rxTail = bytesRead;
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        }
    }

    /**
     * @brief Drains Marlin bootup messages after Arduino auto-reset.
     */
    void drainStartup(uint32_t waitMs = 2000) {
        auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
        std::string line;
        while (std::chrono::steady_clock::now() < end) {
            if (readLine(line, 150)) {
                if (!line.empty()) {
                    std::cout << "[BOARD] " << line << "\n";
                }
            }
        }
    }

    /**
     * @brief Enumerates available COM ports on Windows.
     */
    static std::vector<std::string> findAvailablePorts() {
        std::vector<std::string> ports;
        char targetPath[5000];

        // Query DOS devices or probe COM1..COM32 directly
        for (int i = 1; i <= 32; ++i) {
            std::string portName = "COM" + std::to_string(i);
            DWORD res = QueryDosDeviceA(portName.c_str(), targetPath, sizeof(targetPath));
            if (res != 0) {
                ports.push_back(portName);
            } else {
                // Fallback: probe with CreateFile
                std::string fullPath = "\\\\.\\" + portName;
                HANDLE h = CreateFileA(fullPath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
                if (h != INVALID_HANDLE_VALUE) {
                    CloseHandle(h);
                    ports.push_back(portName);
                } else if (GetLastError() == ERROR_ACCESS_DENIED) {
                    ports.push_back(portName + " (in use)");
                }
            }
        }
        return ports;
    }
};

// ============================================================================
// 3. G-CODE EXECUTOR CORE (Ping-Pong Flow Control, Auto-Unlock, Streaming)
// ============================================================================

class GcodeExecutor {
public:
    Win32Serial serial;
    bool autoUnlockPreMotion;   // Unlock steppers (M84) BEFORE motion commands (G0, G1, G28...)
    bool autoUnlockPostMotion;  // Unlock steppers (M84) AFTER motion commands (optional)
    bool verbose;
    uint32_t defaultBaudrate;

    GcodeExecutor()
        : autoUnlockPreMotion(true)
        , autoUnlockPostMotion(false)
        , verbose(true)
        , defaultBaudrate(250000)
    {}

    /**
     * @brief Connects to MKS Gen L, initializes handshake, and enables cold extrusion.
     */
    bool connect(const std::string& port, uint32_t baudrate) {
        std::cout << "[INFO] Connecting to " << port << " @ " << baudrate << " baud...\n";
        if (!serial.open(port, baudrate)) {
            std::cerr << "[ERROR] Failed to open " << port << ". Check USB connection or driver.\n";
            return false;
        }

        // Wait for Marlin bootloader reset (DTR toggle)
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        serial.writeString("\r\n\r\n");
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        // Drain startup banner
        serial.drainStartup(1500);

        // Allow cold extrusion (vital for room-temperature glue dispensing)
        std::cout << "[INFO] Disabling cold extrusion check (M302 S0)...\n";
        sendRawCommand("M302 S0", false);

        std::cout << "[INFO] Connection established and ready.\n\n";
        return true;
    }

    /**
     * @brief Sends raw G-code line and waits for "ok" or "Error".
     */
    bool sendRawCommand(const std::string& cleanCmd, bool printVerbose = true) {
        if (!serial.isOpen()) return false;

        std::string packet = cleanCmd + "\n";
        if (!serial.writeString(packet)) {
            std::cerr << "[ERROR] Failed to write to serial port.\n";
            return false;
        }

        if (printVerbose) {
            std::cout << ">> " << cleanCmd << "\n";
        }

        std::string response;
        while (serial.readLine(response, 30000)) {
            if (response.empty()) continue;

            if (printVerbose) {
                std::cout << "<< " << response << "\n";
            }

            // Check for "ok" (Marlin confirmation)
            if (response.rfind("ok", 0) == 0 || response.find("ok") != std::string::npos) {
                return true;
            }

            // Check for error
            std::string lower(response);
            for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (lower.find("error") != std::string::npos || lower.find("resend") != std::string::npos) {
                std::cerr << "[WARN] Marlin reported: " << response << "\n";
                return false;
            }
        }

        std::cerr << "[WARN] Timeout waiting for 'ok' response from Marlin.\n";
        return false;
    }

    /**
     * @brief Dispatches a G-code line.
     * If it is a motion command (G0, G1, G2, G3, G28...), executes unlock (M84) BEFORE
     * sending the movement command as requested.
     */
    bool dispatchCommand(const std::string& line, bool printVerbose = true) {
        std::string clean = GcodeUtil::cleanLine(line);
        if (clean.empty()) return true;

        bool isMotion = GcodeUtil::isMotionCommand(clean);

        // 1. Pre-motion Auto-Unlock: Before executing G0, G1, G28..., send M84 to unlock steppers
        if (autoUnlockPreMotion && isMotion) {
            std::string word = GcodeUtil::getCommandWord(clean);
            if (printVerbose) {
                std::cout << "[AUTO-UNLOCK] Nhan lenh " << word << ", dang gui M84 de nha khoa dong co truoc khi di chuyen...\n";
            }
            sendRawCommand("M84", printVerbose);
        }

        // 2. Send the primary movement / G-code command
        bool ok = sendRawCommand(clean, printVerbose);
        if (!ok) return false;

        // 3. Post-motion Auto-Unlock (if enabled)
        if (autoUnlockPostMotion && isMotion) {
            std::string word = GcodeUtil::getCommandWord(clean);
            if (printVerbose) {
                std::cout << "[AUTO-UNLOCK] Da thuc hien xong " << word << ", gui M84 nha khoa dong co...\n";
            }
            sendRawCommand("M84", printVerbose);
        }

        return true;
    }

    /**
     * @brief Streams an entire G-code file (from pathplanning.py) with real-time stats.
     * Complexity: O(1) memory, O(N) execution.
     */
    bool streamFile(const std::string& filePath) {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::cerr << "[ERROR] Cannot open file: " << filePath << "\n";
            return false;
        }

        // Count total lines for progress bar
        size_t totalLines = 0;
        std::string line;
        while (std::getline(file, line)) {
            if (!GcodeUtil::cleanLine(line).empty()) totalLines++;
        }
        file.clear();
        file.seekg(0, std::ios::beg);

        std::cout << "[STREAM] Starting toolpath execution: " << filePath
                  << " (" << totalLines << " active G-code lines)...\n";

        auto tStart = std::chrono::steady_clock::now();
        size_t currentLine = 0;
        size_t motionCount = 0;

        // During streaming of a continuous path, we keep steppers engaged to prevent pausing stutter,
        // then unlock M84 automatically at the end.
        if (autoUnlockPreMotion) {
            std::cout << "[AUTO-UNLOCK] Gui M84 de nha khoa dong co truoc khi bat dau chay quy dao...\n";
            sendRawCommand("M84", true);
        }
        bool originalPreUnlock = autoUnlockPreMotion;
        bool originalPostUnlock = autoUnlockPostMotion;
        autoUnlockPreMotion = false;
        autoUnlockPostMotion = false;

        while (std::getline(file, line)) {
            std::string clean = GcodeUtil::cleanLine(line);
            if (clean.empty()) continue;

            currentLine++;
            if (GcodeUtil::isMotionCommand(clean)) motionCount++;

            // Send command
            if (!sendRawCommand(clean, verbose)) {
                std::cerr << "[ERROR] Aborting stream at line " << currentLine << ": " << clean << "\n";
                autoUnlockPreMotion = originalPreUnlock;
                autoUnlockPostMotion = originalPostUnlock;
                return false;
            }

            // Display progress update every 10 lines or on last line
            if (currentLine % 10 == 0 || currentLine == totalLines) {
                float pct = (totalLines > 0) ? (static_cast<float>(currentLine) / totalLines * 100.0f) : 100.0f;
                auto now = std::chrono::steady_clock::now();
                auto elapsedSec = std::chrono::duration_cast<std::chrono::duration<double>>(now - tStart).count();
                double rate = (elapsedSec > 0) ? (currentLine / elapsedSec) : 0;

                std::cout << "\r[PROGRESS] " << std::fixed << std::setprecision(1) << pct << "% "
                          << "(" << currentLine << "/" << totalLines << " cmds) "
                          << "| Elapsed: " << static_cast<int>(elapsedSec) << "s "
                          << "| Speed: " << static_cast<int>(rate) << " cmd/s" << std::flush;
            }
        }

        std::cout << "\n[STREAM] Toolpath complete! Sending M84 to release stepper motors...\n";
        sendRawCommand("M84", true);

        auto tEnd = std::chrono::steady_clock::now();
        double totalSec = std::chrono::duration_cast<std::chrono::duration<double>>(tEnd - tStart).count();
        std::cout << "[DONE] Executed " << currentLine << " commands in "
                  << std::fixed << std::setprecision(2) << totalSec << " seconds.\n";

        autoUnlockPreMotion = originalPreUnlock;
        autoUnlockPostMotion = originalPostUnlock;
        return true;
    }

    /**
     * @brief Streams G-code from standard input (cin), supporting direct UNIX pipe:
     * e.g.: python pathplanning.py | GcodeExecute --stdin
     */
    bool streamStdin() {
        std::cout << "[STREAM] Reading G-code from STDIN (pipe mode)...\n";
        std::string line;
        size_t count = 0;
        auto tStart = std::chrono::steady_clock::now();

        while (std::getline(std::cin, line)) {
            std::string clean = GcodeUtil::cleanLine(line);
            if (clean.empty()) continue;

            count++;
            if (!dispatchCommand(clean, verbose)) {
                std::cerr << "[ERROR] Aborting STDIN stream at command: " << clean << "\n";
                return false;
            }
        }

        std::cout << "[STREAM] End of input reached. Sending M84 to unlock steppers...\n";
        sendRawCommand("M84", true);

        auto tEnd = std::chrono::steady_clock::now();
        double totalSec = std::chrono::duration_cast<std::chrono::duration<double>>(tEnd - tStart).count();
        std::cout << "[DONE] Executed " << count << " commands in "
                  << std::fixed << std::setprecision(2) << totalSec << " seconds.\n";
        return true;
    }

    /**
     * @brief Interactive console mode with quick shortcuts (replaces gcode_console.py).
     */
    void runInteractive() {
        std::cout << "====================================================\n"
                  << "  GcodeExecute - Interactive Console Mode (C++)\n"
                  << "  Type G-code directly or use shortcuts:\n"
                  << "    home               -> G28\n"
                  << "    jog <X|Y|Z|E> <mm> -> Relative jog\n"
                  << "    feed <rate>        -> Set default jog feedrate\n"
                  << "    unlock             -> M84 (Disable steppers)\n"
                  << "    lock               -> M17 (Enable steppers)\n"
                  << "    autounlock on/off  -> Bat/tat tu dong nha khoa (M84) TRUOC khi di chuyen\n"
                  << "    help / exit\n"
                  << "====================================================\n";

        float defaultJogFeed = 1500.0f;
        std::string input;

        while (true) {
            std::cout << "gcode> ";
            if (!std::getline(std::cin, input)) break;

            std::string clean = GcodeUtil::cleanLine(input);
            if (clean.empty()) continue;

            std::string lower = clean;
            for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            if (lower == "exit" || lower == "quit") {
                break;
            }

            if (lower == "help") {
                std::cout << "Available shortcuts: home, jog, feed, lock, unlock, autounlock, exit\n";
                continue;
            }

            if (lower == "home") {
                dispatchCommand("G28", true);
                continue;
            }

            if (lower == "pos") {
                sendRawCommand("M114", true);
                continue;
            }

            if (lower == "unlock" || lower == "disable") {
                sendRawCommand("M84", true);
                continue;
            }

            if (lower == "lock" || lower == "enable") {
                sendRawCommand("M17", true);
                continue;
            }

            if (lower.rfind("autounlock", 0) == 0) {
                if (lower.find("off") != std::string::npos || lower.find("0") != std::string::npos) {
                    autoUnlockPreMotion = false;
                } else if (lower.find("on") != std::string::npos || lower.find("1") != std::string::npos) {
                    autoUnlockPreMotion = true;
                } else {
                    autoUnlockPreMotion = !autoUnlockPreMotion;
                }
                std::cout << "-> Tu dong nha khoa TRUOC khi di chuyen (pre-motion unlock): "
                          << (autoUnlockPreMotion ? "BAT (ON)" : "TAT (OFF)") << "\n";
                continue;
            }

            if (lower.rfind("feed", 0) == 0) {
                std::istringstream iss(clean);
                std::string dummy;
                float f = 0.0f;
                if (iss >> dummy >> f && f > 0) {
                    defaultJogFeed = f;
                    std::cout << "Default jog feedrate set to: " << defaultJogFeed << " mm/min\n";
                } else {
                    std::cout << "Usage: feed <mm/min> (e.g. feed 2000)\n";
                }
                continue;
            }

            if (lower.rfind("jog", 0) == 0) {
                std::istringstream iss(clean);
                std::string dummy, axis;
                float dist = 0.0f;
                if (iss >> dummy >> axis >> dist) {
                    for (char& c : axis) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                    if (axis == "X" || axis == "Y" || axis == "Z" || axis == "E") {
                        sendRawCommand("G91", false);
                        std::ostringstream g1;
                        g1 << "G1 " << axis << dist << " F" << defaultJogFeed;
                        dispatchCommand(g1.str(), true);
                        sendRawCommand("G90", false);
                        continue;
                    }
                }
                std::cout << "Usage: jog <X|Y|Z|E> <distance_mm> (e.g. jog X 10)\n";
                continue;
            }

            // Normal G-code line entered
            dispatchCommand(clean, true);
        }

        serial.close();
    }
};

// ============================================================================
// 4. MAIN ENTRY POINT & CLI PARSING
// ============================================================================

void printUsage() {
    std::cout << "Usage: GcodeExecute [OPTIONS]\n\n"
              << "Options:\n"
              << "  -p, --port <PORT>      Serial port (e.g. COM3, COM4)\n"
              << "  -b, --baud <RATE>      Baudrate (default: 250000; also 115200)\n"
              << "  -f, --file <PATH>      G-code toolpath file to stream (e.g. toolpath.gcode)\n"
              << "  --stdin                Read G-code from standard input (pipeline mode)\n"
              << "  --no-unlock            Disable automatic post-motion M84 unlock\n"
              << "  --quiet                Suppress verbose per-line logging in file stream\n"
              << "  -l, --list-ports       List available COM ports\n"
              << "  -h, --help             Show this help guide\n\n"
              << "Examples:\n"
              << "  GcodeExecute --port COM3 --baud 250000\n"
              << "  GcodeExecute -p COM3 -f toolpath.gcode\n"
              << "  python pathplanning.py | GcodeExecute -p COM3 --stdin\n";
}

int main(int argc, char* argv[]) {
    std::string port = "";
    uint32_t baudrate = 250000; // Marlin default in Configuration.h
    std::string filePath = "";
    bool useStdin = false;
    bool autoUnlock = true;
    bool verboseStream = true;

    // Parse CLI arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            printUsage();
            return 0;
        }
        if (arg == "-l" || arg == "--list-ports") {
            std::cout << "Scanning COM ports...\n";
            auto ports = Win32Serial::findAvailablePorts();
            if (ports.empty()) {
                std::cout << "No COM ports detected.\n";
            } else {
                for (const auto& p : ports) std::cout << "  - " << p << "\n";
            }
            return 0;
        }
        if ((arg == "-p" || arg == "--port") && i + 1 < argc) {
            port = argv[++i];
            continue;
        }
        if ((arg == "-b" || arg == "--baud") && i + 1 < argc) {
            baudrate = static_cast<uint32_t>(std::stoul(argv[++i]));
            continue;
        }
        if ((arg == "-f" || arg == "--file") && i + 1 < argc) {
            filePath = argv[++i];
            continue;
        }
        if (arg == "--stdin") {
            useStdin = true;
            continue;
        }
        if (arg == "--no-unlock") {
            autoUnlock = false;
            continue;
        }
        if (arg == "--quiet") {
            verboseStream = false;
            continue;
        }
    }

    // Auto-detect port if not provided
    if (port.empty()) {
        auto ports = Win32Serial::findAvailablePorts();
        if (ports.empty()) {
            std::cerr << "[ERROR] No serial ports found. Please connect MKS Gen L via USB and specify -p COMx.\n";
            return 1;
        }
        port = ports.front();
        std::cout << "[INFO] Auto-selected detected port: " << port << "\n";
    }

    // Initialize executor
    GcodeExecutor executor;
    executor.autoUnlockPreMotion = autoUnlock;
    executor.autoUnlockPostMotion = false;
    executor.verbose = verboseStream;

    if (!executor.connect(port, baudrate)) {
        return 1;
    }

    // Execution mode selection
    if (!filePath.empty()) {
        return executor.streamFile(filePath) ? 0 : 1;
    } else if (useStdin) {
        return executor.streamStdin() ? 0 : 1;
    } else {
        executor.runInteractive();
        return 0;
    }
}
