# 🎲 Board Game Lending Desk (C++ Data Structures & Live GUI)

**University:** Misr University for Science & Technology (MUST) – College of Information Technology  
**Language:** C++17 (Manual Pointers & Dynamic Memory Management — No STL Containers)

---

## 📌 Overview
A C++ application for managing a board game lending desk, available with both a **13-option interactive Console interface** and a **zero-dependency live Web-Powered GUI Dashboard**.

Every data structure and sorting algorithm is built completely from scratch using raw pointers and manual dynamic memory (`new` / `delete`), without relying on STL containers (`std::list`, `std::stack`, `std::queue`, `std::map`).

---

## 🏗️ Architecture & Data Structures

| Data Structure | Class & File | Role in System |
| :--- | :--- | :--- |
| **Singly Linked List** | `GameList` (`GameList.cpp`) | Primary dynamic storage owning all `Game` objects with duplicate-ID prevention and stable RAM addresses. |
| **Binary Search Tree** | `GameBST` (`GameBST.cpp`) | Fast ID-indexed lookup (`Game*`), In-Order & Pre-Order traversals, and full 3-case deletion (In-Order Successor). |
| **FIFO Queue (Linked)** | `WaitQueue` (`WaitQueue.cpp`) | Fair borrower waitlist with game-specific `dequeueForGame()` for automatic lending upon return. |
| **LIFO Stack (Linked)** | `ReturnStack` (`ReturnStack.cpp`) | Return history log supporting safe Undo (`peek()` validation before `pop()`). |
| **Insertion Sort** | `main.cpp` / `gui_main.cpp` | Manual alphabetical sorting by title using a temporary `Game**` pointer array without modifying the core structures. |

### 🔗 Shared Memory Synchronization (`Game*`)
Instead of duplicating `Game` records across structures, each `TreeNode` in `GameBST` holds a raw pointer (`Game*`) directly to the `Game` stored inside `GameList`:
- Updating a game's availability or title reflects instantly across all views.
- Deleting a game strictly enforces `gameBST.remove(id)` **before** `gameList.removeGame(id)` to guarantee zero dangling pointers.

---

## ✨ Key Features
1. **Inventory Management:** Add and remove games with duplicate-ID rejection and borrowed-game deletion protection.
2. **Multiple Catalog Views:** Linked List insertion order, BST In-Order (sorted by ID), BST Pre-Order (tree structure), and alphabetical Insertion Sort by title.
3. **Fast Lookup:** $O(\log n)$ average search by Game ID via `GameBST`.
4. **Borrowing & Fair Waitlist:** Instant borrowing when available, or joining the FIFO `WaitQueue` when already lent out.
5. **Automated Returns & Safe Undo:** Returning a game logs it to `ReturnStack` and automatically lends it to the earliest waiting member for that specific game ID; Undo safely verifies availability via `peek()` before popping.
6. **Live Interactive GUI (`gui_main.cpp`):** Real-time SVG Binary Search Tree visualizer, shared `Game*` RAM address inspector, live Queue/Stack panels, and a Big-O execution trace log.

---

## 📁 Project Files
- `common.h` – Shared structs (`Game`, `LoanRecord`, `ListNode`, `TreeNode`) and class interfaces.
- `GameList.cpp` – Singly Linked List inventory implementation.
- `GameBST.cpp` – Binary Search Tree implementation.
- `WaitQueue.cpp` – Linked FIFO waitlist queue implementation.
- `ReturnStack.cpp` – Linked LIFO return history stack implementation.
- `main.cpp` – 13-option interactive console menu, strict input validation, and Insertion Sort.
- `gui_main.cpp` – Single-file localhost HTTP server & interactive dashboard powered directly by the C++ engine.

---

## ⚙️ How to Compile & Run

> **Note:** Both `main.cpp` and `gui_main.cpp` contain a `main()` entry point—compile **one** of them at a time with the 4 core `.cpp` files.

### Option 1: Interactive GUI Dashboard (Recommended)

**Using g++ (Windows / MinGW):**
```bash
g++ -std=c++17 gui_main.cpp GameList.cpp GameBST.cpp WaitQueue.cpp ReturnStack.cpp -lws2_32 -o gui.exe
./gui.exe
```

**Using Visual Studio Community:**
1. Create a **C++ Empty Project** and add `common.h` under **Header Files**.
2. Add `gui_main.cpp`, `GameList.cpp`, `GameBST.cpp`, `WaitQueue.cpp`, and `ReturnStack.cpp` under **Source Files** (exclude `main.cpp` from build).
3. Press **`Ctrl + F5`** — the dashboard opens automatically in your browser.

---

### Option 2: Classic Console Application

**Using g++:**
```bash
g++ -std=c++17 main.cpp GameList.cpp GameBST.cpp WaitQueue.cpp ReturnStack.cpp -o game.exe
./game.exe
```

**Using Visual Studio Community:**
1. Include `main.cpp` and exclude `gui_main.cpp` from build.
2. Press **`Ctrl + F5`**.

---

## ⏱️ Time Complexity (Big-O)

| Module | Operation | Average | Worst Case |
| :--- | :--- | :---: | :---: |
| **GameList** | `addGame` / `findGame` / `removeGame` / `displayGames` | $O(n)$ | $O(n)$ |
| **GameBST** | `insert` / `search` / `remove` | $O(\log n)$ | $O(n)$ |
| **GameBST** | `displayInOrder` / `displayPreOrder` | $O(n)$ | $O(n)$ |
| **WaitQueue** | `enqueue` / `peekFront` / `size` / `isEmpty` | $O(1)$ | $O(1)$ |
| **WaitQueue** | `dequeueForGame` / `display` | $O(w)$ | $O(w)$ |
| **ReturnStack** | `push` / `pop` / `peek` / `isEmpty` | $O(1)$ | $O(1)$ |
| **ReturnStack** | `size` / `display` | $O(r)$ | $O(r)$ |
| **Sorting** | Insertion Sort by Title | $O(n^2)$ | $O(n^2)$ *(Best: $O(n)$)* |

---

## 👨‍💻 Contributors

**Misr University for Science & Technology (MUST) – College of Information Technology**

| Developer | Responsibilities |
| :--- | :--- |
| **Alhussein Alaa Abdulhadi** | Binary Search Tree (`GameBST.cpp`), LIFO Return Stack (`ReturnStack.cpp`), Interactive C++ GUI Dashboard (`gui_main.cpp`), Shared Header (`common.h`) & System Integration | & Testing
| **Abdul-Muhsin Ahmed Abdul Mohsen** | Singly Linked List Inventory (`GameList.cpp`), FIFO Waitlist Queue (`WaitQueue.cpp`), Console Menu, Input Validation, Insertion Sort (`main.cpp`) & Testing |
