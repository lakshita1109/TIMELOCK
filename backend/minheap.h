// minheap.h
// Manual array-based Min-Heap of Capsules, ordered by unlockDay.
// The capsule with the EARLIEST unlock date is always at index 0 (the root).
// No STL containers are used: the storage is a plain C++ array.
#ifndef MINHEAP_H
#define MINHEAP_H

#include "capsule.h"

const int MAX_CAPSULES = 500;   // fixed heap capacity

// Result codes so callers know exactly why an insert failed.
enum InsertResult { INSERT_OK, INSERT_FULL, INSERT_DUPLICATE_ID };

class MinHeap {
private:
    Capsule data[MAX_CAPSULES];  // the heap, stored as an array
    int     size;                // how many capsules are currently stored

    // Index arithmetic for an array-based binary tree
    int parent(int i) const     { return (i - 1) / 2; }
    int leftChild(int i) const  { return 2 * i + 1; }
    int rightChild(int i) const { return 2 * i + 2; }

    void swapCapsules(int i, int j);
    void heapifyUp(int index);
    void heapifyDown(int index);

public:
    MinHeap();

    // Compare two capsules by unlock date.
    // returns <0 if a is earlier, 0 if same day, >0 if a is later.
    int compareDates(const Capsule& a, const Capsule& b) const;

    bool isEmpty() const;
    bool isFull() const;
    int  getSize() const;

    InsertResult insert(const Capsule& c);
    bool peekMin(Capsule& out) const;
    bool extractMin(Capsule& out);
    bool deleteById(int id, Capsule& removed);
    int  findIndexById(int id) const;
    bool getAt(int index, Capsule& out) const;  // read-only access by array index

    void display() const;            // prints the array (for testing/viva)
    bool isValidHeap() const;        // checks the heap rule (for testing)
};

#endif
