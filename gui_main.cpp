// ============================================================================
// Board Game Lending Desk - Professional Web-Powered C++ GUI (Single File)
// Connects directly to the real C++ Data Structures:
//   GameList (Singly Linked List), GameBST (Binary Search Tree),
//   WaitQueue (FIFO Queue), ReturnStack (LIFO Stack), and Insertion Sort.
//
// Zero external libraries required! Uses built-in OS sockets + default browser.
// - Visual Studio Community: Add gui_main.cpp instead of main.cpp, press Ctrl+F5
// - g++ (Windows/MinGW):
//     g++ -std=c++17 gui_main.cpp GameList.cpp GameBST.cpp WaitQueue.cpp ReturnStack.cpp -lws2_32 -o gui.exe
// ============================================================================

#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include "common.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <cstdint>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    #include <shellapi.h>
    #pragma comment(lib, "ws2_32.lib")
    #pragma comment(lib, "shell32.lib")
    typedef SOCKET SocketHandle;
    const SocketHandle INVALID_SOCK = INVALID_SOCKET;
    inline void closeSocket(SocketHandle s) { closesocket(s); }
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    typedef int SocketHandle;
    const SocketHandle INVALID_SOCK = -1;
    inline void closeSocket(SocketHandle s) { close(s); }
#endif

using namespace std;

// ============================================================================
// String & Validation Helpers
// ============================================================================

static string trimText(const string& text) {
    int start = 0;
    int end = static_cast<int>(text.length()) - 1;
    while (start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n')) {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r' || text[end] == '\n')) {
        end--;
    }
    if (start > end) return "";
    return text.substr(start, end - start + 1);
}

static bool isLettersAndSpacesOnly(const string& text) {
    if (text.empty()) return false;
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c == ' ');
        if (!ok) return false;
    }
    return true;
}

static bool parseStrictInt(const string& raw, int minVal, int maxVal, int& outVal) {
    string s = trimText(raw);
    if (s.empty()) return false;
    size_t idx = 0;
    bool neg = false;
    if (s[0] == '-') {
        if (s.length() == 1) return false;
        neg = true;
        idx = 1;
    }
    long long val = 0;
    for (; idx < s.length(); idx++) {
        if (s[idx] < '0' || s[idx] > '9') return false;
        val = val * 10 + (s[idx] - '0');
        if (val > 1000000000LL) return false;
    }
    if (neg) val = -val;
    if (val < minVal || val > maxVal) return false;
    outVal = static_cast<int>(val);
    return true;
}

static string jsonEscape(const string& s) {
    string out;
    out.reserve(s.size() + 8);
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) >= 0x20) out += c;
                break;
        }
    }
    return out;
}

static string ptrToHex(const void* p) {
    ostringstream oss;
    oss << "0x" << hex << uppercase << reinterpret_cast<uintptr_t>(p);
    return oss.str();
}

static int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static string urlDecode(const string& s) {
    string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            int hi = hexDigit(s[i + 1]);
            int lo = hexDigit(s[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out += static_cast<char>((hi << 4) | lo);
                i += 2;
            } else {
                out += s[i];
            }
        } else {
            out += s[i];
        }
    }
    return out;
}

static string getQueryParam(const string& query, const string& key) {
    size_t pos = 0;
    while (pos < query.size()) {
        size_t amp = query.find('&', pos);
        string pair = (amp == string::npos) ? query.substr(pos) : query.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        if (eq != string::npos) {
            string k = urlDecode(pair.substr(0, eq));
            if (k == key) {
                return urlDecode(pair.substr(eq + 1));
            }
        }
        if (amp == string::npos) break;
        pos = amp + 1;
    }
    return "";
}

// ============================================================================
// Capture std::cout from Unmodified Core C++ Classes (Zero changes to common.h)
// ============================================================================

template <typename Fn>
static string captureStdout(Fn fn) {
    ostringstream oss;
    streambuf* oldBuf = cout.rdbuf(oss.rdbuf());
    fn();
    cout.rdbuf(oldBuf);
    return oss.str();
}

static vector<int> parseBSTIdsFromOutput(const string& output) {
    vector<int> ids;
    istringstream iss(output);
    string line;
    while (getline(iss, line)) {
        size_t pos = line.find("ID: ");
        if (pos != string::npos) {
            size_t start = pos + 4;
            size_t end = start;
            while (end < line.size() && line[end] >= '0' && line[end] <= '9') {
                end++;
            }
            if (end > start) {
                int id = 0;
                if (parseStrictInt(line.substr(start, end - start), 1, 99999, id)) {
                    ids.push_back(id);
                }
            }
        }
    }
    return ids;
}

static vector<LoanRecord> parseWaitlistOutput(const string& output) {
    vector<LoanRecord> list;
    istringstream iss(output);
    string line;
    while (getline(iss, line)) {
        size_t mPos = line.find(". Member: ");
        size_t gPos = line.find(" | Game ID: ");
        if (mPos != string::npos && gPos != string::npos && gPos > mPos) {
            LoanRecord rec;
            rec.memberName = trimText(line.substr(mPos + 10, gPos - (mPos + 10)));
            string idStr = trimText(line.substr(gPos + 12));
            int id = 0;
            if (parseStrictInt(idStr, 1, 99999, id)) {
                rec.gameId = id;
                list.push_back(rec);
            }
        }
    }
    return list;
}

static vector<LoanRecord> parseReturnStackOutput(const string& output) {
    vector<LoanRecord> list;
    istringstream iss(output);
    string line;
    while (getline(iss, line)) {
        size_t gPos = line.find(". Game ID: ");
        size_t mPos = line.find(" | Member: ");
        if (gPos != string::npos && mPos != string::npos && mPos > gPos) {
            LoanRecord rec;
            string idStr = trimText(line.substr(gPos + 11, mPos - (gPos + 11)));
            rec.memberName = trimText(line.substr(mPos + 11));
            int id = 0;
            if (parseStrictInt(idStr, 1, 99999, id)) {
                rec.gameId = id;
                list.push_back(rec);
            }
        }
    }
    return list;
}

static string gameToJson(const Game* g) {
    ostringstream oss;
    oss << "{\"id\":" << g->id
        << ",\"title\":\"" << jsonEscape(g->title) << "\""
        << ",\"available\":" << (g->available ? "true" : "false")
        << ",\"addr\":\"" << ptrToHex(g) << "\"}";
    return oss.str();
}

// ============================================================================
// Core State Serialization (Runs ALL 4 Data Structures + Manual Insertion Sort)
// ============================================================================

static string buildFullStateJson(GameList& gameList, GameBST& gameBST, WaitQueue& waitQueue, ReturnStack& returnStack) {
    ostringstream json;
    json << "{";

    // 1. Linked List order (GameList)
    json << "\"linkedList\":[";
    int count = 0;
    ListNode* curr = gameList.getHead();
    bool first = true;
    while (curr != nullptr) {
        if (!first) json << ",";
        first = false;
        json << gameToJson(&(curr->data));
        count++;
        curr = curr->next;
    }
    json << "],";

    // 2. BST In-Order (GameBST::displayInOrder)
    string inOrderText = captureStdout([&]() { gameBST.displayInOrder(); });
    vector<int> inOrderIds = parseBSTIdsFromOutput(inOrderText);
    json << "\"bstInOrder\":[";
    bool firstIn = true;
    for (size_t i = 0; i < inOrderIds.size(); i++) {
        Game* g = gameBST.search(inOrderIds[i]);
        if (g != nullptr) {
            if (!firstIn) json << ",";
            firstIn = false;
            json << gameToJson(g);
        }
    }
    json << "],";

    // 3. BST Pre-Order (GameBST::displayPreOrder -> reconstructs exact tree!)
    string preOrderText = captureStdout([&]() { gameBST.displayPreOrder(); });
    vector<int> preOrderIds = parseBSTIdsFromOutput(preOrderText);
    json << "\"bstPreOrder\":[";
    bool firstPre = true;
    for (size_t i = 0; i < preOrderIds.size(); i++) {
        Game* g = gameBST.search(preOrderIds[i]);
        if (g != nullptr) {
            if (!firstPre) json << ",";
            firstPre = false;
            json << gameToJson(g);
        }
    }
    json << "],";

    // 4. Alphabetical Order via Manual Insertion Sort on temporary Game** array
    json << "\"sortedByTitle\":[";
    if (count > 0) {
        Game** games = new Game*[count];
        curr = gameList.getHead();
        for (int i = 0; i < count; i++) {
            games[i] = &(curr->data);
            curr = curr->next;
        }
        for (int i = 1; i < count; i++) {
            Game* key = games[i];
            int j = i - 1;
            while (j >= 0 && games[j]->title > key->title) {
                games[j + 1] = games[j];
                j--;
            }
            games[j + 1] = key;
        }
        for (int i = 0; i < count; i++) {
            if (i > 0) json << ",";
            json << gameToJson(games[i]);
        }
        delete[] games;
    }
    json << "],";

    // 5. FIFO Waitlist Queue (WaitQueue)
    string waitText = captureStdout([&]() { waitQueue.display(); });
    vector<LoanRecord> waiters = parseWaitlistOutput(waitText);
    json << "\"waitlistSize\":" << waitQueue.size() << ",\"waitlist\":[";
    for (size_t i = 0; i < waiters.size(); i++) {
        if (i > 0) json << ",";
        Game* g = gameBST.search(waiters[i].gameId);
        string title = (g != nullptr) ? g->title : "Removed Game";
        json << "{\"gameId\":" << waiters[i].gameId
             << ",\"gameTitle\":\"" << jsonEscape(title) << "\""
             << ",\"memberName\":\"" << jsonEscape(waiters[i].memberName) << "\"}";
    }
    json << "],";

    // 6. LIFO Return Stack (ReturnStack)
    string stackText = captureStdout([&]() { returnStack.display(); });
    vector<LoanRecord> returns = parseReturnStackOutput(stackText);
    json << "\"returnStackSize\":" << returnStack.size() << ",\"returnStack\":[";
    for (size_t i = 0; i < returns.size(); i++) {
        if (i > 0) json << ",";
        Game* g = gameBST.search(returns[i].gameId);
        string title = (g != nullptr) ? g->title : "Removed Game";
        json << "{\"gameId\":" << returns[i].gameId
             << ",\"gameTitle\":\"" << jsonEscape(title) << "\""
             << ",\"memberName\":\"" << jsonEscape(returns[i].memberName) << "\"}";
    }
    json << "]}";
    return json.str();
}

static void addSampleGames(GameList& list, GameBST& bst) {
    int sampleIds[5] = { 105, 102, 108, 101, 104 };
    string sampleTitles[5] = { "Uno", "Catan", "Monopoly", "Chess", "Azul" };
    for (int i = 0; i < 5; i++) {
        if (list.addGame(sampleIds[i], sampleTitles[i])) {
            Game* ptr = list.findGame(sampleIds[i]);
            bst.insert(ptr);
        }
    }
}

// ============================================================================
// Embedded Professional Dashboard UI (Split into chunks < 10 KB for MSVC C2026)
// ============================================================================

static const char* HTML_PART_1 = R"GUI(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Board Game Lending Desk — C++ Data Structures Engine</title>
<style>
  :root {
    --bg: #070b14;
    --bg-card: #0f172a;
    --bg-elev: #151f38;
    --border: rgba(148, 163, 184, 0.14);
    --border-hi: rgba(99, 102, 241, 0.45);
    --text: #f1f5f9;
    --muted: #94a3b8;
    --accent: #6366f1;
    --accent-2: #8b5cf6;
    --green: #10b981;
    --amber: #f59e0b;
    --red: #ef4444;
    --cyan: #06b6d4;
    --mono: ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, monospace;
    --sans: "Segoe UI", system-ui, -apple-system, Roboto, sans-serif;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    font-family: var(--sans);
    background:
      radial-gradient(900px 500px at 10% -10%, rgba(99, 102, 241, 0.18), transparent 60%),
      radial-gradient(700px 450px at 95% 0%, rgba(6, 182, 212, 0.12), transparent 55%),
      var(--bg);
    color: var(--text);
    min-height: 100vh;
    line-height: 1.5;
  }
  .shell { max-width: 1420px; margin: 0 auto; padding: 20px 24px 36px; }
  header {
    display: flex; align-items: center; justify-content: space-between; gap: 16px;
    flex-wrap: wrap; padding-bottom: 18px; border-bottom: 1px solid var(--border);
    margin-bottom: 20px;
  }
  .brand { display: flex; align-items: center; gap: 14px; }
  .logo {
    width: 46px; height: 46px; border-radius: 13px;
    background: linear-gradient(135deg, var(--accent), var(--cyan));
    display: grid; place-items: center; font-weight: 800; font-size: 20px;
    box-shadow: 0 8px 28px rgba(99, 102, 241, 0.35);
  }
  .brand h1 { font-size: 20px; font-weight: 700; letter-spacing: -0.02em; }
  .brand-sub { font-size: 12px; color: var(--muted); display: flex; align-items: center; gap: 8px; flex-wrap: wrap; }
  .live-pill {
    display: inline-flex; align-items: center; gap: 6px; padding: 2px 9px;
    border-radius: 999px; background: rgba(16, 185, 129, 0.13);
    border: 1px solid rgba(16, 185, 129, 0.32); color: #34d399; font-size: 11px; font-weight: 600;
  }
  .dot { width: 7px; height: 7px; border-radius: 50%; background: var(--green); box-shadow: 0 0 8px var(--green); animation: pulse 1.8s infinite; }
  @keyframes pulse { 0%,100%{opacity:1} 50%{opacity:.4} }
  .top-actions { display: flex; gap: 10px; flex-wrap: wrap; }
  button {
    font-family: inherit; cursor: pointer; border: 1px solid var(--border);
    background: var(--bg-elev); color: var(--text); padding: 9px 14px;
    border-radius: 10px; font-size: 13px; font-weight: 600; transition: all .15s ease;
    display: inline-flex; align-items: center; gap: 7px;
  }
  button:hover:not(:disabled) { border-color: var(--border-hi); transform: translateY(-1px); background: #1c2947; }
  button:disabled { opacity: 0.42; cursor: not-allowed; }
  .btn-primary {
    background: linear-gradient(135deg, var(--accent), var(--accent-2));
    border-color: transparent; box-shadow: 0 6px 20px rgba(99, 102, 241, 0.32);
  }
  .btn-primary:hover:not(:disabled) { filter: brightness(1.08); background: linear-gradient(135deg, var(--accent), var(--accent-2)); }
  .btn-amber { background: rgba(245, 158, 11, 0.14); border-color: rgba(245, 158, 11, 0.35); color: #fbbf24; }
  .btn-green { background: rgba(16, 185, 129, 0.14); border-color: rgba(16, 185, 129, 0.35); color: #34d399; }
  .btn-red { background: rgba(239, 68, 68, 0.12); border-color: rgba(239, 68, 68, 0.3); color: #f87171; }
  .btn-sm { padding: 5px 10px; font-size: 12px; border-radius: 8px; }
  .kpis { display: grid; grid-template-columns: repeat(4, 1fr); gap: 14px; margin-bottom: 20px; }
  @media (max-width: 900px) { .kpis { grid-template-columns: repeat(2, 1fr); } }
  .kpi {
    background: var(--bg-card); border: 1px solid var(--border); border-radius: 14px;
    padding: 15px 18px; position: relative; overflow: hidden;
  }
  .kpi-label { font-size: 11px; text-transform: uppercase; letter-spacing: .07em; color: var(--muted); font-weight: 600; }
  .kpi-val { font-size: 28px; font-weight: 800; margin-top: 4px; letter-spacing: -0.02em; }
  .kpi-meta { font-size: 12px; color: var(--muted); margin-top: 4px; font-family: var(--mono); }
  .grid { display: grid; grid-template-columns: 1.25fr 1fr; gap: 18px; align-items: start; }
  @media (max-width: 1080px) { .grid { grid-template-columns: 1fr; } }
  .panel {
    background: var(--bg-card); border: 1px solid var(--border); border-radius: 16px;
    overflow: hidden; box-shadow: 0 12px 32px rgba(0,0,0,0.28);
  }
  .panel-head {
    padding: 14px 18px; border-bottom: 1px solid var(--border);
    display: flex; align-items: center; justify-content: space-between; gap: 10px; flex-wrap: wrap;
    background: rgba(255,255,255,0.015);
  }
  .panel-title { font-size: 14px; font-weight: 700; display: flex; align-items: center; gap: 8px; }
  .badge {
    font-family: var(--mono); font-size: 11px; padding: 2px 8px; border-radius: 6px;
    background: rgba(99, 102, 241, 0.16); color: #a5b4fc; border: 1px solid rgba(99, 102, 241, 0.3);
  }
  .tabs { display: flex; gap: 6px; flex-wrap: wrap; padding: 12px 18px; border-bottom: 1px solid var(--border); background: rgba(0,0,0,0.16); }
  .tab { padding: 6px 12px; font-size: 12px; border-radius: 8px; background: transparent; border-color: transparent; color: var(--muted); }
  .tab.active { background: rgba(99, 102, 241, 0.2); border-color: rgba(99, 102, 241, 0.45); color: #e0e7ff; }
  .search-bar { display: flex; gap: 8px; padding: 12px 18px; border-bottom: 1px solid var(--border); }
  input {
    font-family: inherit; background: #090f1d; border: 1px solid var(--border); color: var(--text);
    padding: 9px 12px; border-radius: 9px; font-size: 13px; outline: none; width: 100%;
  }
  input:focus { border-color: var(--accent); box-shadow: 0 0 0 3px rgba(99, 102, 241, 0.18); }
  .game-list { padding: 14px 18px; display: flex; flex-direction: column; gap: 10px; max-height: 520px; overflow-y: auto; }
  .game-card {
    display: flex; align-items: center; justify-content: space-between; gap: 12px; flex-wrap: wrap;
    padding: 13px 15px; border-radius: 12px; background: var(--bg-elev);
    border: 1px solid var(--border); transition: all .2s ease;
  }
  .game-card.highlight { border-color: var(--cyan); box-shadow: 0 0 0 2px rgba(6, 182, 212, 0.35); background: #142642; }
  .game-info { display: flex; align-items: center; gap: 12px; min-width: 200px; }
  .id-chip {
    font-family: var(--mono); font-weight: 800; font-size: 14px; min-width: 54px; text-align: center;
    padding: 7px 9px; border-radius: 10px; background: rgba(99, 102, 241, 0.16); color: #c7d2fe;
    border: 1px solid rgba(99, 102, 241, 0.3);
  }
  .game-title { font-weight: 700; font-size: 15px; }
  .game-meta { font-family: var(--mono); font-size: 11px; color: var(--muted); display: flex; gap: 8px; align-items: center; margin-top: 2px; }
  .pill { font-size: 11px; font-weight: 700; padding: 2px 8px; border-radius: 999px; }
  .pill-ok { background: rgba(16, 185, 129, 0.15); color: #34d399; border: 1px solid rgba(16, 185, 129, 0.3); }
  .pill-out { background: rgba(245, 158, 11, 0.15); color: #fbbf24; border: 1px solid rgba(245, 158, 11, 0.3); }
  .card-actions { display: flex; gap: 6px; flex-wrap: wrap; }
)GUI";

static const char* HTML_PART_2 = R"GUI(
  .viz-body { padding: 16px 18px; min-height: 360px; }
  .bst-box {
    background: #080d1a; border: 1px solid var(--border); border-radius: 12px;
    min-height: 300px; display: grid; place-items: center; overflow: auto; padding: 8px;
  }
  .bst-legend { display: flex; gap: 14px; font-size: 11px; color: var(--muted); margin-top: 10px; flex-wrap: wrap; }
  .queue-flow { display: flex; flex-direction: column; gap: 10px; }
  .ds-node {
    display: flex; align-items: center; justify-content: space-between; padding: 11px 14px;
    border-radius: 11px; background: var(--bg-elev); border: 1px solid var(--border);
  }
  .ds-node.first { border-color: rgba(6, 182, 212, 0.5); background: rgba(6, 182, 212, 0.08); }
  .ds-tag { font-family: var(--mono); font-size: 10px; font-weight: 800; padding: 2px 7px; border-radius: 5px; background: rgba(6, 182, 212, 0.2); color: #67e8f9; }
  .ds-tag-top { background: rgba(139, 92, 246, 0.22); color: #c4b5fd; }
  .arrow-down { text-align: center; color: var(--muted); font-size: 13px; line-height: 1; }
  .empty-state { text-align: center; padding: 44px 16px; color: var(--muted); font-size: 13px; }
  .log-panel { margin-top: 18px; }
  .log-list {
    font-family: var(--mono); font-size: 12px; padding: 12px 18px; max-height: 165px;
    overflow-y: auto; background: #060a12; display: flex; flex-direction: column; gap: 6px;
  }
  .log-row { display: flex; gap: 10px; align-items: baseline; color: #cbd5e1; }
  .log-time { color: #64748b; font-size: 11px; flex-shrink: 0; }
  .log-o { color: #38bdf8; font-weight: 700; flex-shrink: 0; }
  .modal-bg {
    position: fixed; inset: 0; background: rgba(2, 6, 23, 0.76); backdrop-filter: blur(5px);
    display: none; place-items: center; z-index: 50; padding: 16px;
  }
  .modal-bg.open { display: grid; }
  .modal {
    width: 100%; max-width: 420px; background: var(--bg-card); border: 1px solid var(--border-hi);
    border-radius: 16px; padding: 20px; box-shadow: 0 24px 64px rgba(0,0,0,0.55);
  }
  .modal h3 { font-size: 16px; margin-bottom: 6px; }
  .modal p { font-size: 12px; color: var(--muted); margin-bottom: 14px; }
  .field { margin-bottom: 12px; }
  .field label { display: block; font-size: 12px; color: var(--muted); margin-bottom: 5px; font-weight: 600; }
  .modal-foot { display: flex; justify-content: flex-end; gap: 8px; margin-top: 16px; }
  .toast {
    position: fixed; bottom: 22px; right: 22px; max-width: 420px; z-index: 90;
    background: #13203b; border: 1px solid var(--border-hi); color: var(--text);
    padding: 12px 16px; border-radius: 12px; font-size: 13px; box-shadow: 0 16px 40px rgba(0,0,0,0.5);
    transform: translateY(120px); opacity: 0; transition: all .22s ease;
  }
  .toast.show { transform: translateY(0); opacity: 1; }
  .toast.err { border-color: rgba(239, 68, 68, 0.6); background: #2a121b; }
  .toast.ok { border-color: rgba(16, 185, 129, 0.55); background: #0e2824; }
</style>
</head>
<body>
<div class="shell">
  <header>
    <div class="brand">
      <div class="logo">BG</div>
      <div>
        <h1>Board Game Lending Desk</h1>
        <div class="brand-sub">
          <span class="live-pill"><span class="dot"></span>C++ Engine Live</span>
          <span>Manual Linked List &bull; BST &bull; FIFO Queue &bull; LIFO Stack &bull; Insertion Sort</span>
        </div>
      </div>
    </div>
    <div class="top-actions">
      <button class="btn-primary" onclick="openAddModal()">+ Add Game</button>
      <button class="btn-amber" id="undoTopBtn" onclick="doUndo()">&#8634; Undo Last Return</button>
      <button class="btn-red" onclick="shutdownServer()">&#9211; Stop Server</button>
    </div>
  </header>

  <section class="kpis">
    <div class="kpi">
      <div class="kpi-label">Total Inventory (GameList)</div>
      <div class="kpi-val" id="kTotal">0</div>
      <div class="kpi-meta" id="kAvail">0 Available &bull; 0 Borrowed</div>
    </div>
    <div class="kpi">
      <div class="kpi-label">BST Root (GameBST)</div>
      <div class="kpi-val" id="kRoot">—</div>
      <div class="kpi-meta">Lookup: O(log n) avg &bull; Shared Game*</div>
    </div>
    <div class="kpi">
      <div class="kpi-label">Waitlist Queue (FIFO)</div>
      <div class="kpi-val" id="kWait">0</div>
      <div class="kpi-meta" id="kWaitNext">Next: None</div>
    </div>
    <div class="kpi">
      <div class="kpi-label">Return History (LIFO)</div>
      <div class="kpi-val" id="kStack">0</div>
      <div class="kpi-meta" id="kStackTop">Top: Empty</div>
    </div>
  </section>

  <main class="grid">
    <section class="panel">
      <div class="panel-head">
        <div class="panel-title">Game Catalog <span class="badge" id="viewBadge">GameList::displayGames()</span></div>
        <span style="font-size:12px;color:var(--muted)">Shared RAM Pointer <code style="color:#a5b4fc">Game*</code></span>
      </div>
      <div class="tabs">
        <button class="tab active" data-view="linkedList" onclick="setView('linkedList')">Linked List Order</button>
        <button class="tab" data-view="bstInOrder" onclick="setView('bstInOrder')">BST In-Order (ID &uarr;)</button>
        <button class="tab" data-view="bstPreOrder" onclick="setView('bstPreOrder')">BST Pre-Order</button>
        <button class="tab" data-view="sortedByTitle" onclick="setView('sortedByTitle')">Insertion Sort (A–Z)</button>
      </div>
      <div class="search-bar">
        <input id="searchId" type="number" placeholder="Search Game ID via GameBST::search(id) — O(log n)..." onkeydown="if(event.key==='Enter') doSearch()">
        <button class="btn-primary" onclick="doSearch()">BST Search</button>
        <button onclick="clearSearch()">Clear</button>
      </div>
      <div class="game-list" id="gameList"></div>
    </section>

    <section class="panel">
      <div class="panel-head">
        <div class="panel-title">Live Data Structures Inspector <span class="badge" id="vizBadge">Real-Time Memory</span></div>
      </div>
      <div class="tabs">
        <button class="tab active" data-viz="bst" onclick="setViz('bst')">BST Tree Diagram</button>
        <button class="tab" data-viz="queue" onclick="setViz('queue')">FIFO Waitlist (<span id="tWait">0</span>)</button>
        <button class="tab" data-viz="stack" onclick="setViz('stack')">LIFO Return Stack (<span id="tStack">0</span>)</button>
      </div>
      <div class="viz-body" id="vizBody"></div>
    </section>
  </main>

  <section class="panel log-panel">
    <div class="panel-head">
      <div class="panel-title">C++ Execution &amp; Complexity Log <span class="badge">Live Trace</span></div>
      <button class="btn-sm" onclick="clearLogs()">Clear Log</button>
    </div>
    <div class="log-list" id="logList"></div>
  </section>
</div>

<div class="modal-bg" id="modalBg" onclick="if(event.target===this) closeModal()">
  <div class="modal">
    <h3 id="mTitle">Action</h3>
    <p id="mDesc"></p>
    <div id="mFields"></div>
    <div class="modal-foot">
      <button onclick="closeModal()">Cancel</button>
      <button class="btn-primary" id="mConfirm">Confirm</button>
    </div>
  </div>
</div>
<div class="toast" id="toast"></div>
)GUI";

static const char* HTML_PART_3 = R"GUI(<script>
let state = null;
let currentView = 'linkedList';
let currentViz = 'bst';
let highlightedId = null;

const viewBadges = {
  linkedList: 'GameList (Insertion Order) — O(n)',
  bstInOrder: 'GameBST::displayInOrder() — Sorted by ID',
  bstPreOrder: 'GameBST::displayPreOrder() — Root->L->R',
  sortedByTitle: 'Manual Insertion Sort (Game**) — O(n^2)'
};

function esc(s) {
  return String(s).replace(/[&<>"']/g, m => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]));
}

function showToast(msg, type='ok') {
  const t = document.getElementById('toast');
  t.textContent = msg;
  t.className = 'toast show ' + type;
  clearTimeout(t._tm);
  t._tm = setTimeout(() => t.className = 'toast', 3400);
}

function addLog(tag, complexity, msg) {
  const box = document.getElementById('logList');
  const now = new Date().toLocaleTimeString();
  const row = document.createElement('div');
  row.className = 'log-row';
  row.innerHTML = `<span class="log-time">[${now}]</span><span class="log-o">${esc(tag)} (${esc(complexity)})</span><span>${esc(msg)}</span>`;
  box.prepend(row);
}

function clearLogs() { document.getElementById('logList').innerHTML = ''; }

async function api(url) {
  const res = await fetch(url, { cache: 'no-store' });
  return await res.json();
}

async function refresh() {
  state = await api('/api/state');
  renderAll();
}

function setView(v) {
  currentView = v;
  document.querySelectorAll('[data-view]').forEach(b => b.classList.toggle('active', b.dataset.view === v));
  document.getElementById('viewBadge').textContent = viewBadges[v];
  addLog('VIEW', v === 'sortedByTitle' ? 'O(n^2)' : 'O(n)', 'Switched catalog view to ' + viewBadges[v]);
  renderGames();
}

function setViz(v) {
  currentViz = v;
  document.querySelectorAll('[data-viz]').forEach(b => b.classList.toggle('active', b.dataset.viz === v));
  renderViz();
}

function renderAll() {
  if (!state) return;
  const total = state.linkedList.length;
  const avail = state.linkedList.filter(g => g.available).length;
  const borrowed = total - avail;
  document.getElementById('kTotal').textContent = total;
  document.getElementById('kAvail').textContent = `${avail} Available • ${borrowed} Borrowed`;
  const root = state.bstPreOrder[0];
  document.getElementById('kRoot').textContent = root ? `#${root.id} ${root.title}` : 'Empty';
  document.getElementById('kWait').textContent = state.waitlistSize;
  document.getElementById('tWait').textContent = state.waitlistSize;
  document.getElementById('kWaitNext').textContent = state.waitlist[0]
    ? `Next: ${state.waitlist[0].memberName} (#${state.waitlist[0].gameId})` : 'Next: None';
  document.getElementById('kStack').textContent = state.returnStackSize;
  document.getElementById('tStack').textContent = state.returnStackSize;
  document.getElementById('kStackTop').textContent = state.returnStack[0]
    ? `Top: ${state.returnStack[0].memberName} (#${state.returnStack[0].gameId})` : 'Top: Empty';
  document.getElementById('undoTopBtn').disabled = state.returnStackSize === 0;
  renderGames();
  renderViz();
}

function renderGames() {
  const list = state[currentView] || [];
  const box = document.getElementById('gameList');
  if (!list.length) {
    box.innerHTML = '<div class="empty-state">No games in inventory. Click "+ Add Game" to insert into GameList &amp; GameBST.</div>';
    return;
  }
  box.innerHTML = list.map(g => {
    const hi = highlightedId === g.id ? ' highlight' : '';
    const statusPill = g.available
      ? '<span class="pill pill-ok">Available</span>'
      : '<span class="pill pill-out">Borrowed</span>';
    const safeTitle = JSON.stringify(g.title).replace(/"/g, '&quot;');
    const primaryBtn = g.available
      ? `<button class="btn-sm btn-green" onclick="doBorrow(${g.id})">Borrow</button>`
      : `<button class="btn-sm btn-amber" onclick="openReturnModal(${g.id}, ${safeTitle})">Return</button>
         <button class="btn-sm" onclick="openWaitModal(${g.id}, ${safeTitle})">+ Waitlist</button>`;
    const delBtn = g.available
      ? `<button class="btn-sm btn-red" onclick="doDelete(${g.id}, ${safeTitle})">Delete</button>`
      : `<button class="btn-sm btn-red" disabled title="Cannot remove while borrowed">Delete</button>`;
    return `<div class="game-card${hi}">
      <div class="game-info">
        <div class="id-chip">#${g.id}</div>
        <div>
          <div class="game-title">${esc(g.title)} ${statusPill}</div>
          <div class="game-meta"><span>Game* ${esc(g.addr)}</span></div>
        </div>
      </div>
      <div class="card-actions">
        ${primaryBtn}
        <button class="btn-sm" onclick="openRenameModal(${g.id}, ${safeTitle})">Rename</button>
        ${delBtn}
      </div>
    </div>`;
  }).join('');
}

function buildTreeFromPreorder(items) {
  let i = 0;
  function build(min, max) {
    if (i >= items.length) return null;
    const v = items[i].id;
    if (v <= min || v >= max) return null;
    const node = { ...items[i++], left: null, right: null };
    node.left = build(min, v);
    node.right = build(v, max);
    return node;
  }
  return build(-Infinity, Infinity);
}

function renderBSTSvg() {
  const items = state.bstPreOrder;
  if (!items.length) return '<div class="empty-state">BST is empty (root == nullptr).</div>';
  const root = buildTreeFromPreorder(items);
  let xStep = 0;
  let maxDepth = 0;
  function layout(n, depth) {
    if (!n) return;
    layout(n.left, depth + 1);
    n.x = 52 + xStep * 82;
    n.y = 48 + depth * 78;
    xStep++;
    if (depth > maxDepth) maxDepth = depth;
    layout(n.right, depth + 1);
  }
  layout(root, 0);
  const W = Math.max(460, xStep * 82 + 40);
  const H = Math.max(260, (maxDepth + 1) * 78 + 44);
  let edges = '', nodes = '';
  function draw(n) {
    if (!n) return;
    if (n.left) {
      edges += `<line x1="${n.x}" y1="${n.y}" x2="${n.left.x}" y2="${n.left.y}" stroke="#475569" stroke-width="2"/>`;
      draw(n.left);
    }
    if (n.right) {
      edges += `<line x1="${n.x}" y1="${n.y}" x2="${n.right.x}" y2="${n.right.y}" stroke="#475569" stroke-width="2"/>`;
      draw(n.right);
    }
    const isHi = highlightedId === n.id;
    const fill = isHi ? '#0e7490' : (n.available ? '#064e3b' : '#78350f');
    const stroke = isHi ? '#22d3ee' : (n.available ? '#10b981' : '#f59e0b');
    const label = n.title.length > 9 ? n.title.slice(0, 8) + '…' : n.title;
    nodes += `<g style="cursor:pointer" onclick="focusNode(${n.id})">
      <title>ID ${n.id}: ${esc(n.title)} (${n.available?'Available':'Borrowed'}) | Game* ${esc(n.addr)}</title>
      <circle cx="${n.x}" cy="${n.y}" r="24" fill="${fill}" stroke="${stroke}" stroke-width="${isHi?3.5:2.2}"/>
      <text x="${n.x}" y="${n.y+4}" text-anchor="middle" fill="#f8fafc" font-family="monospace" font-size="13" font-weight="700">${n.id}</text>
      <text x="${n.x}" y="${n.y+38}" text-anchor="middle" fill="#94a3b8" font-size="11">${esc(label)}</text>
    </g>`;
  }
  draw(root);
  return `<div class="bst-box"><svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">${edges}${nodes}</svg></div>
    <div class="bst-legend">
      <span>&#128994; Available</span><span>&#128992; Borrowed</span><span>&#128309; Search Hit</span>
      <span>Reconstructed live from <code>GameBST::displayPreOrder()</code></span>
    </div>`;
}

)GUI";

static const char* HTML_PART_4 = R"GUI(function renderViz() {
  const box = document.getElementById('vizBody');
  if (currentViz === 'bst') {
    box.innerHTML = renderBSTSvg();
  } else if (currentViz === 'queue') {
    if (!state.waitlist.length) {
      box.innerHTML = '<div class="empty-state">WaitQueue is empty (front == rear == nullptr). Borrow a game, then click "+ Waitlist".</div>';
      return;
    }
    box.innerHTML = '<div class="queue-flow">' + state.waitlist.map((w, i) => `
      <div class="ds-node ${i===0?'first':''}">
        <div>
          <strong>${i+1}. ${esc(w.memberName)}</strong>
          <div style="font-size:12px;color:var(--muted)">Waiting for #${w.gameId} (${esc(w.gameTitle)})</div>
        </div>
        <div style="display:flex;gap:6px">
          ${i===0?'<span class="ds-tag">FRONT</span>':''}
          ${i===state.waitlist.length-1?'<span class="ds-tag">REAR</span>':''}
        </div>
      </div>${i < state.waitlist.length-1 ? '<div class="arrow-down">&darr; next</div>' : ''}`).join('') + '</div>';
  } else {
    if (!state.returnStack.length) {
      box.innerHTML = '<div class="empty-state">ReturnStack is empty (top == nullptr). Return a borrowed game to push onto the stack.</div>';
      return;
    }
    box.innerHTML = '<div class="queue-flow">' + state.returnStack.map((r, i) => `
      <div class="ds-node ${i===0?'first':''}">
        <div>
          <strong>${esc(r.memberName)}</strong>
          <div style="font-size:12px;color:var(--muted)">Returned #${r.gameId} (${esc(r.gameTitle)})</div>
        </div>
        ${i===0?'<span class="ds-tag ds-tag-top">TOP (LIFO)</span>':''}
      </div>${i < state.returnStack.length-1 ? '<div class="arrow-down">&darr; next</div>' : ''}`).join('') + '</div>';
  }
}

function focusNode(id) {
  highlightedId = id;
  document.getElementById('searchId').value = id;
  renderGames();
  renderViz();
}

function clearSearch() {
  highlightedId = null;
  document.getElementById('searchId').value = '';
  renderGames();
  renderViz();
}

async function doSearch() {
  const id = document.getElementById('searchId').value.trim();
  if (!id) return showToast('Enter a Game ID to search.', 'err');
  const r = await api('/api/search?id=' + encodeURIComponent(id));
  if (r.ok) {
    highlightedId = r.game.id;
    showToast(`Found #${r.game.id} "${r.game.title}" at ${r.game.addr}`, 'ok');
    addLog('BST::search', 'O(log n)', `Hit #${r.game.id} (${r.game.title}) -> Game* ${r.game.addr}`);
    renderGames();
    renderViz();
  } else {
    highlightedId = null;
    showToast(r.message, 'err');
    addLog('BST::search', 'O(log n)', r.message);
    renderGames();
    renderViz();
  }
}

async function doBorrow(id) {
  const r = await api('/api/borrow?id=' + id);
  showToast(r.message, r.ok ? 'ok' : 'err');
  addLog('BORROW', 'O(log n)', r.message);
  await refresh();
}

async function doDelete(id, title) {
  const r = await api('/api/remove?id=' + id);
  showToast(r.message, r.ok ? 'ok' : 'err');
  addLog('SAFE DELETE', 'O(log n)+O(n)', r.ok ? `gameBST.remove(${id}) BEFORE gameList.removeGame(${id}) — "${title}"` : r.message);
  if (highlightedId === id) highlightedId = null;
  await refresh();
}

async function doUndo() {
  const r = await api('/api/undo');
  showToast(r.message, r.ok ? 'ok' : 'err');
  addLog('STACK::undo', 'O(1)+O(log n)', r.message);
  await refresh();
}

function openModal(title, desc, fieldsHtml, onConfirm) {
  document.getElementById('mTitle').textContent = title;
  document.getElementById('mDesc').textContent = desc;
  document.getElementById('mFields').innerHTML = fieldsHtml;
  const btn = document.getElementById('mConfirm');
  btn.onclick = onConfirm;
  document.getElementById('modalBg').classList.add('open');
  const inp = document.querySelector('#mFields input');
  if (inp) inp.focus();
}

function closeModal() { document.getElementById('modalBg').classList.remove('open'); }

function openAddModal() {
  openModal('Add New Board Game', 'Inserts into GameList first, then passes its Game* pointer into GameBST.',
    `<div class="field"><label>Game ID (1 – 99999)</label><input id="fId" type="number" placeholder="e.g. 103"></div>
     <div class="field"><label>Game Title (max 40 chars)</label><input id="fTitle" type="text" maxlength="40" placeholder="e.g. Ticket to Ride"></div>`,
    async () => {
      const id = document.getElementById('fId').value.trim();
      const title = document.getElementById('fTitle').value.trim();
      const r = await api(`/api/add?id=${encodeURIComponent(id)}&title=${encodeURIComponent(title)}`);
      if (r.ok) { closeModal(); showToast(r.message, 'ok'); addLog('ADD', 'O(n)+O(log n)', r.message); await refresh(); }
      else showToast(r.message, 'err');
    });
}

function openWaitModal(id, title) {
  openModal(`Join FIFO Waitlist — #${id}`, `"${title}" is currently borrowed. Add a member to WaitQueue.`,
    `<div class="field"><label>Member Name (letters &amp; spaces only, max 30 chars)</label><input id="fMem" type="text" maxlength="30" placeholder="e.g. Ali"></div>`,
    async () => {
      const m = document.getElementById('fMem').value.trim();
      const r = await api(`/api/waitlist?id=${id}&member=${encodeURIComponent(m)}`);
      if (r.ok) { closeModal(); showToast(r.message, 'ok'); addLog('QUEUE::enqueue', 'O(1)', r.message); setViz('queue'); await refresh(); }
      else showToast(r.message, 'err');
    });
}

function openReturnModal(id, title) {
  openModal(`Return Game — #${id}`, `Logs return to ReturnStack (LIFO) and checks WaitQueue::dequeueForGame(${id}).`,
    `<div class="field"><label>Returning Member Name (letters &amp; spaces only)</label><input id="fMem" type="text" maxlength="30" placeholder="e.g. Omar"></div>`,
    async () => {
      const m = document.getElementById('fMem').value.trim();
      const r = await api(`/api/return?id=${id}&member=${encodeURIComponent(m)}`);
      if (r.ok) { closeModal(); showToast(r.message, 'ok'); addLog('RETURN', 'O(1)+O(w)', r.message); await refresh(); }
      else showToast(r.message, 'err');
    });
}

function openRenameModal(id, oldTitle) {
  openModal(`Update Title — #${id}`, 'Finds Game* in GameBST and edits title in-place (instant sync with GameList).',
    `<div class="field"><label>New Title (max 40 chars)</label><input id="fTitle" type="text" maxlength="40" value="${esc(oldTitle)}"></div>`,
    async () => {
      const t = document.getElementById('fTitle').value.trim();
      const r = await api(`/api/update?id=${id}&title=${encodeURIComponent(t)}`);
      if (r.ok) { closeModal(); showToast(r.message, 'ok'); addLog('UPDATE', 'O(log n)', r.message); await refresh(); }
      else showToast(r.message, 'err');
    });
}

async function shutdownServer() {
  try { await api('/api/shutdown'); } catch(e) {}
  showToast('C++ server stopped cleanly (all destructors executed).', 'ok');
}

addLog('INIT', 'O(1)', 'Loaded 5 startup games into GameList & GameBST (shared Game* pointers)');
refresh();
</script>
</body>
</html>
)GUI";

static string buildDashboardHtml() {
    string html;
    html.reserve(28000);
    html += HTML_PART_1;
    html += HTML_PART_2;
    html += HTML_PART_3;
    html += HTML_PART_4;
    return html;
}

// ============================================================================
// HTTP Response & Route Handling
// ============================================================================

static void sendHttpResponse(SocketHandle client, const string& contentType, const string& body) {
    ostringstream resp;
    resp << "HTTP/1.1 200 OK\r\n"
         << "Content-Type: " << contentType << "; charset=utf-8\r\n"
         << "Content-Length: " << body.size() << "\r\n"
         << "Cache-Control: no-store\r\n"
         << "Connection: close\r\n\r\n"
         << body;
    string data = resp.str();
    size_t totalSent = 0;
    while (totalSent < data.size()) {
        int sent = send(client, data.c_str() + totalSent, static_cast<int>(data.size() - totalSent), 0);
        if (sent <= 0) break;
        totalSent += static_cast<size_t>(sent);
    }
}

static string jsonResult(bool ok, const string& message, const string& extra = "") {
    ostringstream oss;
    oss << "{\"ok\":" << (ok ? "true" : "false")
        << ",\"message\":\"" << jsonEscape(message) << "\"";
    if (!extra.empty()) oss << "," << extra;
    oss << "}";
    return oss.str();
}

static string handleApiRequest(
    const string& path,
    const string& query,
    GameList& gameList,
    GameBST& gameBST,
    WaitQueue& waitQueue,
    ReturnStack& returnStack,
    bool& running
) {
    if (path == "/api/state") {
        return buildFullStateJson(gameList, gameBST, waitQueue, returnStack);
    }

    if (path == "/api/add") {
        int id = 0;
        if (!parseStrictInt(getQueryParam(query, "id"), 1, 99999, id)) {
            return jsonResult(false, "Invalid Game ID. Enter a whole number between 1 and 99999.");
        }
        string title = trimText(getQueryParam(query, "title"));
        if (title.empty() || title.length() > 40) {
            return jsonResult(false, "Title must be between 1 and 40 characters.");
        }
        if (!gameList.addGame(id, title)) {
            return jsonResult(false, "Duplicate ID: Game #" + to_string(id) + " already exists.");
        }
        Game* ptr = gameList.findGame(id);
        gameBST.insert(ptr);
        return jsonResult(true, "Added #" + to_string(id) + " \"" + title + "\" at " + ptrToHex(ptr));
    }

    if (path == "/api/remove") {
        int id = 0;
        if (!parseStrictInt(getQueryParam(query, "id"), 1, 99999, id)) {
            return jsonResult(false, "Invalid Game ID.");
        }
        Game* game = gameBST.search(id);
        if (game == nullptr) {
            return jsonResult(false, "Game #" + to_string(id) + " was not found.");
        }
        if (!game->available) {
            return jsonResult(false, "Cannot remove \"" + game->title + "\" because it is currently borrowed.");
        }
        string title = game->title;
        // CRITICAL: Remove from BST BEFORE GameList to prevent dangling pointers
        gameBST.remove(id);
        gameList.removeGame(id);
        return jsonResult(true, "Removed #" + to_string(id) + " \"" + title + "\" safely (BST -> List).");
    }

    if (path == "/api/search") {
        int id = 0;
        if (!parseStrictInt(getQueryParam(query, "id"), 1, 99999, id)) {
            return jsonResult(false, "Enter a valid Game ID (1 - 99999).");
        }
        Game* game = gameBST.search(id);
        if (game == nullptr) {
            return jsonResult(false, "Game #" + to_string(id) + " was not found in GameBST.");
        }
        return jsonResult(true, "Found #" + to_string(id) + " \"" + game->title + "\".", "\"game\":" + gameToJson(game));
    }

    if (path == "/api/borrow") {
        int id = 0;
        if (!parseStrictInt(getQueryParam(query, "id"), 1, 99999, id)) {
            return jsonResult(false, "Invalid Game ID.");
        }
        Game* game = gameBST.search(id);
        if (game == nullptr) {
            return jsonResult(false, "Game #" + to_string(id) + " does not exist.");
        }
        if (!game->available) {
            return jsonResult(false, "\"" + game->title + "\" is already borrowed. Use + Waitlist.");
        }
        game->available = false;
        return jsonResult(true, "Borrowed \"" + game->title + "\" (#" + to_string(id) + ").");
    }

    if (path == "/api/waitlist") {
        int id = 0;
        if (!parseStrictInt(getQueryParam(query, "id"), 1, 99999, id)) {
            return jsonResult(false, "Invalid Game ID.");
        }
        Game* game = gameBST.search(id);
        if (game == nullptr) {
            return jsonResult(false, "Game #" + to_string(id) + " does not exist.");
        }
        if (game->available) {
            return jsonResult(false, "\"" + game->title + "\" is available — borrow it directly!");
        }
        string member = trimText(getQueryParam(query, "member"));
        if (!isLettersAndSpacesOnly(member) || member.length() > 30) {
            return jsonResult(false, "Member name must use letters and spaces only (max 30 chars).");
        }
        LoanRecord req;
        req.gameId = id;
        req.memberName = member;
        waitQueue.enqueue(req);
        return jsonResult(true, member + " added to FIFO WaitQueue for #" + to_string(id) + " (" + game->title + ").");
    }

    if (path == "/api/return") {
        int id = 0;
        if (!parseStrictInt(getQueryParam(query, "id"), 1, 99999, id)) {
            return jsonResult(false, "Invalid Game ID.");
        }
        Game* game = gameBST.search(id);
        if (game == nullptr) {
            return jsonResult(false, "Game #" + to_string(id) + " does not exist.");
        }
        if (game->available) {
            return jsonResult(false, "\"" + game->title + "\" is already available.");
        }
        string member = trimText(getQueryParam(query, "member"));
        if (!isLettersAndSpacesOnly(member) || member.length() > 30) {
            return jsonResult(false, "Member name must use letters and spaces only (max 30 chars).");
        }
        LoanRecord rec;
        rec.gameId = id;
        rec.memberName = member;
        returnStack.push(rec);

        LoanRecord nextBorrower;
        if (waitQueue.dequeueForGame(id, nextBorrower)) {
            return jsonResult(true, "Returned by " + member + " -> Waitlist match! Auto-lent to " + nextBorrower.memberName + ".");
        }
        game->available = true;
        return jsonResult(true, "Returned \"" + game->title + "\" by " + member + ". Now Available.");
    }

    if (path == "/api/undo") {
        LoanRecord lastReturn;
        if (!returnStack.peek(lastReturn)) {
            return jsonResult(false, "Cannot undo: ReturnStack is empty.");
        }
        Game* game = gameBST.search(lastReturn.gameId);
        if (game == nullptr) {
            return jsonResult(false, "Cannot undo: Game #" + to_string(lastReturn.gameId) + " no longer exists.");
        }
        if (!game->available) {
            return jsonResult(false, "Cannot undo: \"" + game->title + "\" is currently borrowed (record kept safe via peek()).");
        }
        returnStack.pop(lastReturn);
        game->available = false;
        return jsonResult(true, "Undo successful! \"" + game->title + "\" (returned by " + lastReturn.memberName + ") is Borrowed again.");
    }

    if (path == "/api/update") {
        int id = 0;
        if (!parseStrictInt(getQueryParam(query, "id"), 1, 99999, id)) {
            return jsonResult(false, "Invalid Game ID.");
        }
        Game* game = gameBST.search(id);
        if (game == nullptr) {
            return jsonResult(false, "Game #" + to_string(id) + " was not found.");
        }
        string newTitle = trimText(getQueryParam(query, "title"));
        if (newTitle.empty() || newTitle.length() > 40) {
            return jsonResult(false, "New title must be between 1 and 40 characters.");
        }
        game->title = newTitle;
        return jsonResult(true, "Updated #" + to_string(id) + " to \"" + newTitle + "\" (synced in BST & List).");
    }

    if (path == "/api/shutdown") {
        running = false;
        return jsonResult(true, "Shutting down server cleanly.");
    }

    return jsonResult(false, "Unknown API endpoint.");
}

// ============================================================================
// Main Localhost Server Entry Point
// ============================================================================

int main() {
    GameList gameList;
    GameBST gameBST;
    WaitQueue waitQueue;
    ReturnStack returnStack;

    addSampleGames(gameList, gameBST);

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup failed.\n";
        return 1;
    }
#endif

    SocketHandle serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock == INVALID_SOCK) {
        cerr << "Failed to create socket.\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    int port = 8080;
    bool bound = false;
    for (int p = 8080; p <= 8095; p++) {
        sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(static_cast<unsigned short>(p));
        if (bind(serverSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0) {
            port = p;
            bound = true;
            break;
        }
    }

    if (!bound || listen(serverSock, 16) != 0) {
        cerr << "Failed to bind/listen on localhost ports 8080-8095.\n";
        closeSocket(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    string url = "http://127.0.0.1:" + to_string(port);
    string dashboardHtml = buildDashboardHtml();

    cout << "=========================================================\n";
    cout << "  Board Game Lending Desk — Professional C++ GUI Server  \n";
    cout << "=========================================================\n";
    cout << "  Running at: " << url << "\n";
    cout << "  Press 'Stop Server' in the browser or Ctrl+C to exit.\n";
    cout << "=========================================================\n";

#ifdef _WIN32
    ShellExecuteA(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
#endif

    bool running = true;
    while (running) {
        SocketHandle client = accept(serverSock, nullptr, nullptr);
        if (client == INVALID_SOCK) continue;

        char buffer[4096];
        int bytes = recv(client, buffer, sizeof(buffer) - 1, 0);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            string req(buffer, static_cast<size_t>(bytes));
            size_t lineEnd = req.find("\r\n");
            string firstLine = (lineEnd == string::npos) ? req : req.substr(0, lineEnd);

            // Parse: GET /path?query HTTP/1.1
            size_t sp1 = firstLine.find(' ');
            size_t sp2 = (sp1 == string::npos) ? string::npos : firstLine.find(' ', sp1 + 1);
            string target = (sp1 != string::npos && sp2 != string::npos)
                ? firstLine.substr(sp1 + 1, sp2 - sp1 - 1) : "/";

            size_t qPos = target.find('?');
            string path = (qPos == string::npos) ? target : target.substr(0, qPos);
            string query = (qPos == string::npos) ? "" : target.substr(qPos + 1);

            if (path == "/" || path == "/index.html") {
                sendHttpResponse(client, "text/html", dashboardHtml);
            } else if (path.rfind("/api/", 0) == 0) {
                string body = handleApiRequest(path, query, gameList, gameBST, waitQueue, returnStack, running);
                sendHttpResponse(client, "application/json", body);
            } else {
                sendHttpResponse(client, "text/plain", "Not Found");
            }
        }
        closeSocket(client);
    }

    closeSocket(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    cout << "Server stopped cleanly. All C++ destructors executed.\n";
    return 0;
}
