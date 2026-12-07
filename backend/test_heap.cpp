// test_heap.cpp
// Console test for Stage 1. Compile: g++ test_heap.cpp minheap.cpp -o test_heap
#include <iostream>
#include "minheap.h"
#include "date_utils.h"
using namespace std;

int passed = 0, failed = 0;

void check(bool condition, const string& name) {
    if (condition) { cout << "  PASS: " << name << "\n"; passed++; }
    else           { cout << "  FAIL: " << name << "\n"; failed++; }
}

Capsule makeCapsule(int id, const string& title, int d, int m, int y) {
    Capsule c;
    c.id = id; c.title = title; c.message = "msg"; c.category = "Memories";
    c.creationDay = toDayNumber(1, 1, 2026);
    c.unlockDay = toDayNumber(d, m, y);
    c.status = LOCKED;
    return c;
}

int main() {
    Capsule out;

    cout << "\n--- Date utilities ---\n";
    check(isValidDate(29, 2, 2028), "29 Feb 2028 is valid (leap year)");
    check(!isValidDate(29, 2, 2027), "29 Feb 2027 is invalid");
    check(!isValidDate(31, 4, 2027), "31 Apr is invalid");
    check(!isValidDate(1, 13, 2027), "month 13 is invalid");
    check(dayNumberToString(toDayNumber(15, 8, 2030)) == "15-08-2030", "date round trip");
    check(toDayNumber(2, 1, 2026) == toDayNumber(1, 1, 2026) + 1, "consecutive days differ by 1");

    cout << "\n--- Empty heap ---\n";
    MinHeap h;
    check(h.isEmpty(), "new heap is empty");
    check(!h.peekMin(out), "peekMin on empty returns false");
    check(!h.extractMin(out), "extractMin on empty returns false");
    check(!h.deleteById(1, out), "deleteById on empty returns false");

    cout << "\n--- Insert (out of order) ---\n";
    check(h.insert(makeCapsule(1, "Wedding",   10, 6, 2030)) == INSERT_OK, "insert id 1");
    check(h.insert(makeCapsule(2, "Graduation", 1, 3, 2027)) == INSERT_OK, "insert id 2");
    check(h.insert(makeCapsule(3, "Trip",      20, 12, 2028)) == INSERT_OK, "insert id 3");
    check(h.insert(makeCapsule(4, "Goal",       5, 1, 2027)) == INSERT_OK, "insert id 4");
    check(h.insert(makeCapsule(5, "Letter",     9, 9, 2029)) == INSERT_OK, "insert id 5");
    check(h.isValidHeap(), "heap rule holds after inserts");
    check(h.insert(makeCapsule(3, "Dup", 1, 1, 2031)) == INSERT_DUPLICATE_ID, "duplicate ID rejected");
    check(h.getSize() == 5, "size is 5 (duplicate not added)");

    cout << "\nHeap array now:\n";
    h.display();

    cout << "\n--- Peek ---\n";
    check(h.peekMin(out) && out.id == 4, "root is earliest capsule (id 4, 5 Jan 2027)");
    check(h.getSize() == 5, "peek does not remove");

    cout << "\n--- Delete ---\n";
    check(h.deleteById(1, out) && out.id == 1, "delete id 1 (a leaf/middle node)");
    check(h.isValidHeap(), "heap rule holds after delete");
    check(!h.deleteById(99, out), "deleting missing ID returns false");
    check(h.deleteById(4, out), "delete the root (id 4)");
    check(h.isValidHeap(), "heap rule holds after deleting root");
    check(h.getSize() == 3, "size is 3");

    cout << "\n--- Extract in order ---\n";
    int prev = -1;
    bool sorted = true;
    while (h.extractMin(out)) {
        if (out.unlockDay < prev) sorted = false;
        prev = out.unlockDay;
        cout << "  extracted ID " << out.id << " (" << out.title << ") "
             << dayNumberToString(out.unlockDay) << "\n";
    }
    check(sorted, "extractMin returns dates in ascending order");
    check(h.isEmpty(), "heap empty after extracting everything");

    cout << "\n--- Full heap ---\n";
    MinHeap big;
    for (int i = 0; i < MAX_CAPSULES; i++)
        big.insert(makeCapsule(i + 1, "x", 1 + (i % 28), 1 + (i % 12), 2030 + (i % 5)));
    check(big.isFull(), "heap fills to MAX_CAPSULES");
    check(big.isValidHeap(), "heap rule holds when full");
    check(big.insert(makeCapsule(9999, "y", 1, 1, 2040)) == INSERT_FULL, "insert into full heap rejected");

    cout << "\nResult: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
