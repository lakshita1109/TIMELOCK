// main.cpp - tiny HTTP server (sockets only) connecting the web UI to the Vault.
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include "vault.h"
#include "date_utils.h"
#ifdef _WIN32
  #include <winsock2.h>
  typedef SOCKET sock_t;
  #define CLOSESOCK closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <unistd.h>
  typedef int sock_t;
  #define CLOSESOCK close
#endif
using namespace std;

Vault vault;

string esc(const string& s) {            // make text safe inside JSON
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        char ch = s[i];
        if (ch == '"' || ch == '\\') { o += '\\'; o += ch; }
        else if (ch == '\n') o += "\\n";
        else if ((unsigned char)ch < 32) o += ' ';
        else o += ch;
    }
    return o;
}
string capJson(const Capsule& c, int today) {
    ostringstream o;
    o << "{\"id\":" << c.id << ",\"title\":\"" << esc(c.title) << "\",\"category\":\"" << esc(c.category)
      << "\",\"createdDay\":" << c.creationDay << ",\"unlockDay\":" << c.unlockDay
      << ",\"status\":\"" << (c.status == LOCKED ? "locked" : "unlocked")
      << "\",\"hasPhoto\":" << (c.photo.empty() ? "false" : "true") << ",\"daysLeft\":" << (c.status == LOCKED ? c.unlockDay - today : 0) << "}";
    return o.str();
}
string errJson(const string& m) { return "{\"ok\":false,\"error\":\"" + esc(m) + "\"}"; }

string urlDecode(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') o += ' ';
        else if (s[i] == '%' && i + 2 < s.size()) { o += (char)strtol(s.substr(i + 1, 2).c_str(), 0, 16); i += 2; }
        else o += s[i];
    }
    return o;
}
// read key from "a=1&b=2" text
string param(const string& data, const string& key) {
    size_t pos = 0;
    while (pos <= data.size()) {
        size_t amp = data.find('&', pos);
        if (amp == string::npos) amp = data.size();
        string pair = data.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        if (eq != string::npos && pair.substr(0, eq) == key) return urlDecode(pair.substr(eq + 1));
        pos = amp + 1;
    }
    return "";
}
string readFile(const string& path) {
    ifstream f(path.c_str(), ios::binary);
    stringstream ss; ss << f.rdbuf(); return ss.str();
}

string route(const string& method, const string& path, const string& query, const string& body, string& ctype, int& status) {
    ctype = "application/json; charset=utf-8"; status = 200;
    string data = (method == "POST") ? body : query;
    int today = todayDayNumber();

    if (path == "/") {
        ctype = "text/html; charset=utf-8";
        string html = readFile("../frontend/index.html");
        if (html.empty()) html = readFile("frontend/index.html");
        if (html.empty()) { status = 404; return "frontend/index.html not found"; }
        return html;
    }
    if (path == "/api/capsules") {
        vault.refresh();
        string out = "{\"ok\":true,\"today\":" + to_string(today) + ",\"capsules\":[";
        Capsule c;
        for (int i = 0; i < vault.count(); i++) {
            vault.getCapsule(i, c);
            out += (i ? "," : "") + capJson(c, today);
        }
        return out + "]}";
    }
    if (path == "/api/next") {
        Capsule c;
        if (!vault.nextUnlock(c)) return "{\"ok\":true,\"capsule\":null}";
        return "{\"ok\":true,\"capsule\":" + capJson(c, today) + "}";
    }
    if (path == "/api/create" && method == "POST") {
        int id = 0;
        string e = vault.create(param(data, "title"), param(data, "message"), param(data, "category"), param(data, "photo"),
                                atoi(param(data, "day").c_str()), atoi(param(data, "month").c_str()),
                                atoi(param(data, "year").c_str()), id);
        if (!e.empty()) return errJson(e);
        return "{\"ok\":true,\"id\":" + to_string(id) + "}";
    }
    if (path == "/api/open" || path == "/api/search") {
        int id = atoi(param(data, "id").c_str());
        Capsule c;
        int r = vault.open(id, c);
        if (r == 1) return errJson("No capsule found with that ID.");
        if (path == "/api/search") return "{\"ok\":true,\"capsule\":" + capJson(c, today) + "}";
        if (r == 2) return errJson("This capsule is still sealed. " + to_string(c.unlockDay - today) + " day(s) remain.");
        return "{\"ok\":true,\"capsule\":" + capJson(c, today) + ",\"message\":\"" + esc(c.message) + "\",\"photo\":\"" + esc(c.photo) + "\"}";
    }
    if (path == "/api/delete" && method == "POST") {
        if (!vault.remove(atoi(param(data, "id").c_str()))) return errJson("No capsule found with that ID.");
        return "{\"ok\":true}";
    }
    status = 404;
    return errJson("Unknown route.");
}

void handleClient(sock_t client) {
    string req; char buf[4096];
    size_t headEnd = string::npos, bodyLen = 0;
    while (true) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        req.append(buf, n);
        headEnd = req.find("\r\n\r\n");
        if (headEnd == string::npos) continue;
        string head = req.substr(0, headEnd);
        for (size_t i = 0; i < head.size(); i++) head[i] = tolower(head[i]);
        size_t p = head.find("content-length:");
        if (p != string::npos) bodyLen = atoi(head.c_str() + p + 15);
        if (req.size() >= headEnd + 4 + bodyLen) break;
    }
    if (headEnd == string::npos) { CLOSESOCK(client); return; }

    istringstream line(req.substr(0, req.find("\r\n")));
    string method, target; line >> method >> target;
    string path = target, query;
    size_t q = target.find('?');
    if (q != string::npos) { path = target.substr(0, q); query = target.substr(q + 1); }

    string ctype; int status;
    string body = route(method, path, query, req.substr(headEnd + 4, bodyLen), ctype, status);

    ostringstream res;
    res << "HTTP/1.1 " << status << (status == 200 ? " OK" : " Not Found") << "\r\nContent-Type: " << ctype
        << "\r\nContent-Length: " << body.size() << "\r\nConnection: close\r\n\r\n" << body;
    string out = res.str();
    size_t sent = 0;
    while (sent < out.size()) {
        int n = send(client, out.c_str() + sent, (int)(out.size() - sent), 0);
        if (n <= 0) break;
        sent += n;
    }
    CLOSESOCK(client);
}

int main() {
#ifdef _WIN32
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    vault.load();
    sock_t server = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
    sockaddr_in addr; addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // this computer only
    addr.sin_port = htons(8080);
    for (size_t i = 0; i < sizeof(addr.sin_zero); i++) addr.sin_zero[i] = 0;
    if (bind(server, (sockaddr*)&addr, sizeof(addr)) < 0 || listen(server, 10) < 0) {
        cout << "Could not start on port 8080 (is it already in use?)\n"; return 1;
    }
    cout << "TIMELOCK is running. Open http://localhost:8080 in your browser.\n";
    while (true) {
        sock_t client = accept(server, 0, 0);
        if (client < 0) continue;
        handleClient(client);
    }
}
