# Board Game Lending Desk (CS212 Data Structures Project)

**University:** Misr University for Science & Technology (MUST) – College of Information Technology  
**Course:** CS212 – Data Structures (Fall 2026–2027)  
**Project Idea:** #60 – Board Game Lending Desk  
**Team:** Team 60 | **CRN:** 7235  

## Overview
A menu-driven C++ console application for managing a board game lending desk. All four data structures and the sorting algorithm are implemented manually using pointers and dynamic memory (`new`/`delete`) without STL containers (`std::list`, `std::stack`, `std::queue`, `std::map`).

## Data Structures & Project Files
- `common.h` – Shared structs (`Game`, `LoanRecord`, `ListNode`, `TreeNode`) and class declarations.
- `GameList.cpp` – Singly Linked List storing the main game inventory.
- `GameBST.cpp` – Binary Search Tree storing `Game*` pointers for fast lookup by ID, In-Order, and Pre-Order traversals.
- `WaitQueue.cpp` – Linked FIFO Queue for the borrower waitlist (`enqueue`, `dequeueForGame`, `peekFront`, `size`, `display`).
- `ReturnStack.cpp` – Linked LIFO Stack for recent return history and Undo support (`push`, `pop`, `peek`, `size`, `display`).
- `main.cpp` – 13-option interactive menu, input validation, 5 startup sample games, cross-module integration, and Insertion Sort by title.

## Team Members (CRN: 7235)
| Name | University ID | Role |
| :--- | :--- | :--- |
| Jana Mahmoud Karam | 200087666 | Menu, Validation, Insertion Sort & Integration (`main.cpp`, `common.h`) |
| Gerges Essam Gerges | 200061879 | Testing, Verification & Documentation |
| Abdul-Muhsin Ahmed Abdul Mohsen | 200067785 | Singly Linked List (`GameList.cpp`) |
| Alhussein Alaa Abdulhadi | 200069049 | Binary Search Tree (`GameBST.cpp`) |
| Sarah Mahmoud Sami | 200071305 | FIFO Waitlist Queue (`WaitQueue.cpp`) |
| Malak Mahmoud Elshaprawy | 200069150 | LIFO Return Stack (`ReturnStack.cpp`) |

## How to Compile and Run

### Using g++ (VS Code / Terminal)
```bash
g++ -std=c++17 main.cpp GameList.cpp GameBST.cpp WaitQueue.cpp ReturnStack.cpp -o game.exe
./game.exe
```
*(On Windows PowerShell/CMD, run `.\game.exe`)*

### Using Visual Studio
1. Create a new **C++ Empty Project**.
2. Add `common.h` under **Header Files**.
3. Add `main.cpp`, `GameList.cpp`, `GameBST.cpp`, `WaitQueue.cpp`, and `ReturnStack.cpp` under **Source Files**.
4. Build and run (`Ctrl + F5`).

## Features
1. Add and remove board games (with duplicate-ID check and safe BST-before-List deletion).
2. Display inventory in Linked List order, BST In-Order (sorted by ID), BST Pre-Order, and alphabetically by title (Insertion Sort).
3. Fast game lookup by ID using BST search.
4. Borrow games or join the FIFO waitlist when a game is currently borrowed.
5. Return games with automatic assignment to the next waiting member for that game ID.
6. View return history (LIFO) and safely undo the last return.
7. Update game titles with instant synchronization between `GameBST` and `GameList`.