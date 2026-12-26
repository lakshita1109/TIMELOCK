# TIMELOCK – Your Digital Time Capsule

> *Some memories are meant for the future.*

A digital time capsule built in C++ with a hand-made **Min-Heap** and a web interface.

<p align="center">
  <img src="image.png" alt="TIMELOCK preview" width="800">
</p>

<!-- HOW TO ADD THE PREVIEW IMAGE:
1. Take a screenshot of the app and save it as preview.png
2. Put it in a folder named "screenshots" inside this repo, then use:  screenshots/preview.png
   (or drag the image into the GitHub editor to get a link)
3. Replace PASTE_YOUR_IMAGE_LINK_HERE above with that path or link -->

TIMELOCK lets you write a message (with an optional photo), choose a future unlock date and seal it in a digital capsule. The capsule stays locked until that date, then opens like a personal letter.

**Why a Min-Heap?** Many capsules have different unlock dates, and the app must always know which one unlocks next. A Min-Heap keeps the earliest unlock date at the root, so the next unlock is found in O(1).

---

## Features

Create capsule · View all · Next unlock · Open (only after the date) · Delete · Unlocked memories · Countdown · Search by ID · Photo attachment · Print or save letter as PDF

Categories: Memories, Dreams, Goals, Letters to Future Self, Predictions.

## 1. System architecture

```mermaid
flowchart TB
    B["Browser - frontend/index.html<br/>Landing, Dashboard, Create, My Capsules, Reveal, Details"]
    S["C++ Server - main.cpp<br/>Routes: create, capsules, next, open, search, delete"]
    V["Vault - vault.cpp<br/>Validation rules and the refresh unlock workflow"]
    H[("Min-Heap<br/>locked capsules")]
    A[("Archive array<br/>unlocked capsules")]
    F[/"vault.db<br/>saved on disk"/]
    B -->|"HTTP + JSON on localhost:8080"| S
    S -->|"function calls"| V
    V --> H
    V --> A
    V <-->|"save and load"| F
```

## 2. Min-Heap structure

The same data is viewed as a tree and as an array. Values are unlock dates, and the earliest date is always at the root (index 0).

```mermaid
flowchart TD
    n0["01 Mar 2027 - index 0 (root, next to unlock)"]
    n1["15 Sep 2027 - index 1"]
    n2["20 Jun 2027 - index 2"]
    n3["10 Dec 2028 - index 3"]
    n4["05 Jan 2029 - index 4"]
    n0 --> n1
    n0 --> n2
    n1 --> n3
    n1 --> n4
```

| Relation | Formula |
|---|---|
| Parent of index i | `(i - 1) / 2` |
| Left child | `2i + 1` |
| Right child | `2i + 2` |

A heap is not fully sorted. Only the parent-to-child order is guaranteed (above, Sep 27 sits before Jun 27, which is allowed).

## 3. Insert capsule (heapify up)

```mermaid
flowchart TD
    A(["Start: insert capsule"]) --> B{"Heap full?"}
    B -->|Yes| B1(["Reject: vault is full"])
    B -->|No| C{"Duplicate ID?"}
    C -->|Yes| C1(["Reject: duplicate ID"])
    C -->|No| D["Place at the end of the array"]
    D --> E{"Smaller than its parent?"}
    E -->|Yes| F["Swap with parent, move up"]
    F --> E
    E -->|No| G(["Done: heap rule restored"])
```

## 4. Extract Min (heapify down)

```mermaid
flowchart TD
    A(["Start: extractMin"]) --> B{"Heap empty?"}
    B -->|Yes| B1(["Return: nothing to unlock"])
    B -->|No| C["Save the root, the earliest unlock"]
    C --> D["Move the last item to the root, size minus 1"]
    D --> E{"Larger than its smaller child?"}
    E -->|Yes| F["Swap with the smaller child, move down"]
    F --> E
    E -->|No| G(["Return the saved capsule"])
```

## 5. Delete by ID

```mermaid
flowchart TD
    A(["Start: deleteById"]) --> B["Scan the array to find the index"]
    B --> C{"ID found?"}
    C -->|No| C1(["Return: not found"])
    C -->|Yes| D["Replace it with the last item, size minus 1"]
    D --> E["Heapify up"]
    E --> F["Heapify down"]
    F --> G(["Done: heap rule restored"])
```

The moved item can break the rule in either direction, so both heapify steps are called. Only one of them will actually move it.

## 6. The unlock workflow (how the heap drives the app)

`refresh()` runs before every request. A capsule becomes **Unlocked** only by leaving the heap through `extractMin()`.

```mermaid
flowchart TD
    A(["Any request arrives"]) --> B{"Is the heap empty?"}
    B -->|Yes| Z(["Request continues"])
    B -->|No| C{"Root date is today or earlier?"}
    C -->|No| Y(["All others stay locked, request continues"])
    C -->|Yes| D["extractMin: remove root, mark UNLOCKED, add to archive"]
    D --> B
```

Cost: O(k log n) for k newly unlocked capsules. The loop stops at the first future date because the root is always the earliest.

## 7. Create capsule

```mermaid
flowchart TD
    A(["Create capsule"]) --> B{"Title and message filled?"}
    B -->|No| E(["Show error"])
    B -->|Yes| C{"Is it a real calendar date?"}
    C -->|No| E
    C -->|Yes| D{"Is the date in the future?"}
    D -->|No| E
    D -->|Yes| F{"Is the vault full or is the ID a duplicate?"}
    F -->|Yes| E
    F -->|No| G["insert into the heap, save to vault.db"]
    G --> H(["Capsule sealed"])
```

## 8. Open capsule

```mermaid
flowchart TD
    A(["Open capsule with an ID"]) --> B["refresh: release due capsules"]
    B --> C{"In the unlocked archive?"}
    C -->|Yes| D(["Show the letter and photo"])
    C -->|No| E{"Found in the heap?"}
    E -->|Yes| F(["Refuse: still sealed, show days left"])
    E -->|No| G(["ID not found"])
```

Locked capsules are refused by the C++ server, so the browser cannot bypass the check.

## 9. Request sequence (opening a capsule)

```mermaid
sequenceDiagram
    participant U as User
    participant B as Browser
    participant S as C++ Server
    participant V as Vault
    participant H as Min-Heap
    U->>B: Click Unlock My Memory
    B->>S: GET /api/open?id=7
    S->>V: open(7)
    V->>H: peekMin and extractMin while date is due
    H-->>V: due capsules released to archive
    V-->>S: capsule found in archive
    S-->>B: JSON with message and photo
    B-->>U: Envelope animation, then the letter
```

## 10. Data model

```mermaid
classDiagram
    class Capsule {
        +int id
        +string title
        +string message
        +string photo
        +string category
        +int creationDay
        +int unlockDay
        +CapsuleStatus status
    }
    class MinHeap {
        -Capsule data[500]
        -int size
        +insert(capsule)
        +peekMin()
        +extractMin()
        +deleteById(id)
        +findIndexById(id)
        -heapifyUp(index)
        -heapifyDown(index)
        +compareDates(a, b)
        +display()
    }
    class Vault {
        -MinHeap heap
        -Capsule archive[500]
        +refresh()
        +create()
        +open(id)
        +remove(id)
        +nextUnlock()
    }
    Vault o-- MinHeap
    MinHeap o-- Capsule
    Vault o-- Capsule
```

## Time complexity

| Operation | Time | Why |
|---|---|---|
| Insert (heap step) | O(log n) | heapify up |
| Insert (with duplicate-ID check) | O(n) | scan, then insert |
| Peek Min (next unlock) | O(1) | read the root |
| Extract Min | O(log n) | heapify down |
| Heapify up / down | O(log n) | height of the tree |
| Compare unlock dates | O(1) | two whole numbers |
| Delete by ID | O(n) | find O(n) + fix O(log n) |
| Search by ID | O(n) | a heap is not built for lookup |
| Display all | O(n) | visit every item |

## Edge cases handled

Duplicate IDs · invalid dates (31 Feb, month 13) · past or same-day unlock dates · empty heap · missing ID · opening a locked capsule · full vault (500 limit) · invalid photo.

## Folder structure

```
timelock/
├── backend/
│   ├── capsule.h      Capsule struct
│   ├── date_utils.h   date validation and day-number conversion
│   ├── minheap.h/.cpp manual array-based Min-Heap
│   ├── vault.h/.cpp   unlock workflow, validation, save/load
│   ├── main.cpp       small HTTP server (sockets)
│   └── test_heap.cpp  heap tests
└── frontend/
    └── index.html     the whole UI
```

## How to run

Install a C++ compiler (g++), then in the `backend` folder:

**Windows**
```
g++ -std=c++11 main.cpp vault.cpp minheap.cpp -o timelock.exe -lws2_32
.\timelock.exe
```

**Mac / Linux**
```
g++ -std=c++11 main.cpp vault.cpp minheap.cpp -o timelock
./timelock
```

Open **http://localhost:8080** in your browser. Run it from inside the `backend` folder.

Heap-only test: `g++ test_heap.cpp minheap.cpp -o test_heap`

## Tech

C++11 (no STL containers in the heap) · HTML, CSS, JavaScript · Playfair Display, Cormorant Garamond, Manrope
## Team Members

**Project:** TIMELOCK – Your Digital Time Capsule

| S. No. | Name | USN |
|---|---|---|
| 1 | Lakshita Dhoni | 1DS25AI052 |
| 2 | Jozia Raees | 1DS25AI041 |
| 3 | Aashlesha Singh Rajput | 1DS25AI002 |
| 4 | Eliza Deb Roy | 1DS25AI031 |

