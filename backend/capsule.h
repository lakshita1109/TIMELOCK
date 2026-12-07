// capsule.h
// The Capsule record. This is the "item" stored inside the Min-Heap.
#ifndef CAPSULE_H
#define CAPSULE_H

#include <string>

// Status of a capsule. A capsule starts LOCKED and becomes UNLOCKED
// only when the heap releases it (extractMin) on/after its unlock date.
enum CapsuleStatus { LOCKED = 0, UNLOCKED = 1 };

struct Capsule {
    int         id;           // unique capsule ID
    std::string title;        // capsule title
    std::string message;      // the personal message (hidden until unlocked)
    std::string photo;        // optional photo as a JPEG data URL (hidden until unlocked)
    std::string category;     // Memories, Dreams, Goals, Letters to Future Self, Predictions
    int         creationDay;  // creation date as a day number (see date_utils.h)
    int         unlockDay;    // unlock date as a day number  <-- the heap key
    CapsuleStatus status;     // LOCKED or UNLOCKED
};

#endif
