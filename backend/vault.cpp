// vault.cpp - every status change goes through heap.extractMin().
#include "vault.h"
#include "date_utils.h"
#include <fstream>
#include <cctype>
using namespace std;

const char* DB_FILE = "vault.db";

Vault::Vault() { archiveCount = 0; nextId = 1; }

// THE UNLOCK WORKFLOW. Root = earliest date, so we stop at the first future root.
// O(k log n) for k newly unlocked capsules.
void Vault::refresh() {
    int today = todayDayNumber();
    Capsule c;
    while (heap.peekMin(c) && c.unlockDay <= today) {
        heap.extractMin(c);
        c.status = UNLOCKED;
        archive[archiveCount++] = c;
    }
}

static bool validCategory(const string& c) {
    return c == "Memories" || c == "Dreams" || c == "Goals" ||
           c == "Letters to Future Self" || c == "Predictions";
}

// A photo must be a JPEG data URL (made by the browser) with only base64 characters.
static bool validPhoto(const string& p) {
    const string prefix = "data:image/jpeg;base64,";
    if (p.size() > 600000 || p.compare(0, prefix.size(), prefix) != 0) return false;
    for (size_t i = prefix.size(); i < p.size(); i++) {
        char ch = p[i];
        if (!isalnum((unsigned char)ch) && ch != '+' && ch != '/' && ch != '=') return false;
    }
    return true;
}

string Vault::create(const string& title, const string& msg, const string& cat, const string& photo,
                     int d, int m, int y, int& newId) {
    refresh();
    if (title.empty() || msg.empty()) return "Please give your capsule a title and a message.";
    if (title.size() > 100 || msg.size() > 5000) return "Title or message is too long.";
    if (!validCategory(cat)) return "Please choose a valid category.";
    if (!photo.empty() && !validPhoto(photo)) return "The photo is invalid or too large.";
    if (!isValidDate(d, m, y)) return "That is not a real calendar date.";
    int unlock = toDayNumber(d, m, y), today = todayDayNumber();
    if (unlock <= today) return "The unlock date must be in the future.";
    if (heap.getSize() + archiveCount >= MAX_CAPSULES) return "The vault is full.";

    Capsule c;
    c.id = nextId; c.title = title; c.message = msg; c.category = cat; c.photo = photo;
    c.creationDay = today; c.unlockDay = unlock; c.status = LOCKED;
    InsertResult r = heap.insert(c);
    if (r == INSERT_DUPLICATE_ID) return "Duplicate capsule ID.";
    if (r == INSERT_FULL) return "The vault is full.";
    newId = nextId++;
    save();
    return "";
}

// Locked capsules are refused here, on the server, so the browser cannot bypass it.
int Vault::open(int id, Capsule& out) {
    refresh();
    for (int i = 0; i < archiveCount; i++)
        if (archive[i].id == id) { out = archive[i]; return 0; }
    int idx = heap.findIndexById(id);
    if (idx == -1) return 1;
    heap.getAt(idx, out);
    return 2;
}

bool Vault::find(int id, Capsule& out) { return open(id, out) != 1; }   // O(n)

bool Vault::remove(int id) {
    refresh();
    Capsule removed;
    if (heap.deleteById(id, removed)) { save(); return true; }
    for (int i = 0; i < archiveCount; i++) {
        if (archive[i].id == id) {
            for (int j = i; j < archiveCount - 1; j++) archive[j] = archive[j + 1];
            archiveCount--; save(); return true;
        }
    }
    return false;
}

bool Vault::nextUnlock(Capsule& out) { refresh(); return heap.peekMin(out); }  // O(1)
int  Vault::count() { return heap.getSize() + archiveCount; }
bool Vault::getCapsule(int i, Capsule& out) {
    if (i < heap.getSize()) return heap.getAt(i, out);
    i -= heap.getSize();
    if (i < archiveCount) { out = archive[i]; return true; }
    return false;
}

// ---- persistence: one line per capsule, fields separated by '|' ----
static string enc(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\') o += "\\\\";
        else if (s[i] == '|') o += "\\p";
        else if (s[i] == '\n') o += "\\n";
        else if (s[i] != '\r') o += s[i];
    }
    return o;
}
static string dec(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            i++;
            o += (s[i] == 'n') ? '\n' : (s[i] == 'p') ? '|' : s[i];
        } else o += s[i];
    }
    return o;
}

void Vault::save() {
    ofstream f(DB_FILE);
    Capsule c;
    for (int i = 0; i < count(); i++) {
        getCapsule(i, c);
        f << c.id << '|' << c.creationDay << '|' << c.unlockDay << '|'
          << enc(c.title) << '|' << enc(c.category) << '|' << enc(c.message) << '|' << enc(c.photo) << '\n';
    }
}

void Vault::load() {
    ifstream f(DB_FILE);
    string line;
    while (getline(f, line)) {
        string fld[7]; int n = 0; size_t start = 0;
        for (size_t i = 0; i <= line.size() && n < 7; i++)
            if (i == line.size() || line[i] == '|') { fld[n++] = line.substr(start, i - start); start = i + 1; }
        if (n < 6) continue;                       // skip damaged lines
        Capsule c;
        c.id = atoi(fld[0].c_str()); c.creationDay = atoi(fld[1].c_str());
        c.unlockDay = atoi(fld[2].c_str());
        c.title = dec(fld[3]); c.category = dec(fld[4]); c.message = dec(fld[5]);
        c.photo = (n >= 7) ? dec(fld[6]) : "";
        c.status = LOCKED;
        if (heap.insert(c) == INSERT_OK && c.id >= nextId) nextId = c.id + 1;
    }
    refresh();   // the heap releases everything whose date has already arrived
}
