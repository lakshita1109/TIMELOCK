// vault.h - application layer. The MinHeap decides WHEN capsules unlock.
#ifndef VAULT_H
#define VAULT_H
#include <string>
#include "minheap.h"
using namespace std;

class Vault {
private:
    MinHeap heap;                    // LOCKED capsules, earliest unlock at the root
    Capsule archive[MAX_CAPSULES];   // UNLOCKED capsules (released by the heap)
    int archiveCount;
    int nextId;
    void save();
public:
    Vault();
    void   refresh();                // extractMin while root date <= today
    string create(const string& title, const string& msg, const string& cat, const string& photo,
                  int d, int m, int y, int& newId);   // "" = success, else error text
    int    open(int id, Capsule& out);                // 0 ok, 1 not found, 2 still locked
    bool   remove(int id);
    bool   find(int id, Capsule& out);                // search heap + archive
    bool   nextUnlock(Capsule& out);                  // heap.peekMin
    int    count();                                   // total capsules
    bool   getCapsule(int i, Capsule& out);           // heap first, then archive
    void   load();
};
#endif
