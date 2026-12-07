# TIMELOCK - Your Digital Time Capsule

## Run it
1. Install a C++ compiler (g++). Windows: MinGW-w64 / MSYS2.
2. Open a terminal in the `backend` folder.
3. Windows: double-click `build.bat`  (or run it).  Mac/Linux: `sh build.sh`
4. Open http://localhost:8080 in your browser.

Manual compile: `g++ -std=c++11 main.cpp vault.cpp minheap.cpp -o timelock` (Windows: add `-lws2_32`).
Heap-only test: `g++ test_heap.cpp minheap.cpp -o test_heap`

## How the heap drives everything
- Locked capsules live ONLY in the Min-Heap (key = unlock day number).
- `Vault::refresh()` runs before every request: while the root's date <= today, `extractMin()`
  moves it to the unlocked archive. A capsule can never unlock any other way.
- Next Unlock = `peekMin()` O(1). Open/delete/search by ID = O(n) scan. Insert = O(n) (duplicate check) + O(log n) heapify.

## Files
backend/minheap.*  manual array Min-Heap | vault.*  unlock workflow + save/load (vault.db)
Photos: attach one image per capsule (resized in the browser, hidden until unlock). Reveal screen: Print / Save as PDF.
backend/main.cpp   socket HTTP server    | frontend/index.html  the whole UI
