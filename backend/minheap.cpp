// minheap.cpp
// Implementation of the manual Min-Heap. Time complexity is noted on each function.
#include "minheap.h"
#include "date_utils.h"
#include <iostream>
using namespace std;

// Start with an empty heap.  O(1)
MinHeap::MinHeap() {
    size = 0;
}

// Swap two capsules in the array.  O(1)
void MinHeap::swapCapsules(int i, int j) {
    Capsule temp = data[i];
    data[i] = data[j];
    data[j] = temp;
}

// Compare unlock dates (day numbers are ints, so this is a subtraction).  O(1)
int MinHeap::compareDates(const Capsule& a, const Capsule& b) const {
    return a.unlockDay - b.unlockDay;
}

bool MinHeap::isEmpty() const { return size == 0; }            // O(1)
bool MinHeap::isFull()  const { return size == MAX_CAPSULES; } // O(1)
int  MinHeap::getSize() const { return size; }                 // O(1)

// HEAPIFY UP: used after inserting at the bottom.
// While the node is earlier than its parent, swap them and move up.
// Worst case it climbs the full height of the tree.  O(log n)
void MinHeap::heapifyUp(int index) {
    while (index > 0 && compareDates(data[index], data[parent(index)]) < 0) {
        swapCapsules(index, parent(index));
        index = parent(index);
    }
}

// HEAPIFY DOWN: used after the root is replaced.
// Find the smallest among node, left child, right child.
// If a child is smaller, swap with it and continue downward.
// Worst case it descends the full height of the tree.  O(log n)
void MinHeap::heapifyDown(int index) {
    while (true) {
        int left = leftChild(index);
        int right = rightChild(index);
        int smallest = index;

        if (left < size && compareDates(data[left], data[smallest]) < 0)
            smallest = left;
        if (right < size && compareDates(data[right], data[smallest]) < 0)
            smallest = right;

        if (smallest == index) break;      // heap rule satisfied, stop

        swapCapsules(index, smallest);
        index = smallest;
    }
}

// INSERT: reject if full or duplicate ID; otherwise place at the end
// and heapify up.
// The heap step is O(log n). The duplicate-ID check is a linear scan, O(n),
// so insert as a whole is O(n).
InsertResult MinHeap::insert(const Capsule& c) {
    if (isFull()) return INSERT_FULL;
    if (findIndexById(c.id) != -1) return INSERT_DUPLICATE_ID;

    data[size] = c;       // put at the first free slot
    size++;
    heapifyUp(size - 1);  // restore heap order
    return INSERT_OK;
}

// PEEK MIN: look at the root without removing it.  O(1)
// Returns false (and does nothing) if the heap is empty.
bool MinHeap::peekMin(Capsule& out) const {
    if (isEmpty()) return false;
    out = data[0];
    return true;
}

// EXTRACT MIN: remove and return the root (earliest unlock date).
// Move the last element to the root, shrink the heap, heapify down.  O(log n)
bool MinHeap::extractMin(Capsule& out) {
    if (isEmpty()) return false;
    out = data[0];
    data[0] = data[size - 1];
    size--;
    if (size > 0) heapifyDown(0);
    return true;
}

// FIND INDEX BY ID: a heap is ordered by date, not ID, so we must scan.  O(n)
// Returns -1 if not found.
int MinHeap::findIndexById(int id) const {
    for (int i = 0; i < size; i++) {
        if (data[i].id == id) return i;
    }
    return -1;
}

// DELETE BY ID: find the capsule, replace it with the last element, shrink,
// then fix the heap. The moved element might be smaller than its new parent
// (heapify up) OR larger than its new children (heapify down); only one of
// them will actually move it, so we call both.
// O(n) to find + O(log n) to fix = O(n) overall.
bool MinHeap::deleteById(int id, Capsule& removed) {
    int index = findIndexById(id);
    if (index == -1) return false;          // missing ID (also covers empty heap)

    removed = data[index];
    data[index] = data[size - 1];
    size--;

    if (index < size) {                     // skip if we deleted the last slot
        heapifyUp(index);
        heapifyDown(index);
    }
    return true;
}

// Safe read access by array index (used later by the vault to list capsules). O(1)
bool MinHeap::getAt(int index, Capsule& out) const {
    if (index < 0 || index >= size) return false;
    out = data[index];
    return true;
}

// DISPLAY: print the heap array in order.  O(n)
void MinHeap::display() const {
    if (isEmpty()) {
        cout << "  (heap is empty)\n";
        return;
    }
    for (int i = 0; i < size; i++) {
        cout << "  [" << i << "] ID " << data[i].id
             << " | " << data[i].title
             << " | unlocks " << dayNumberToString(data[i].unlockDay) << "\n";
    }
}

// VALIDATE: every node must be >= its parent. Used by the tests.  O(n)
bool MinHeap::isValidHeap() const {
    for (int i = 1; i < size; i++) {
        if (compareDates(data[i], data[parent(i)]) < 0) return false;
    }
    return true;
}
