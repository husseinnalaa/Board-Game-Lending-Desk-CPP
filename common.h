#ifndef COMMON_H
#define COMMON_H

#include <string>

// ===== Shared data (do not rename) =====
struct Game {
    int id;
    std::string title;
    bool available;
};

struct LoanRecord {
    int gameId;
    std::string memberName;
};

struct ListNode {
    Game data;
    ListNode* next;
};

struct TreeNode {
    Game* game;          // points to the Game inside the linked list
    TreeNode* left;
    TreeNode* right;
};

// ===== Linked List: Abdulmuhsen =====
class GameList {
public:
    GameList();
    ~GameList();
    bool addGame(int id, const std::string& title);   // false if id exists
    bool removeGame(int id);                          // false if not found
    Game* findGame(int id);                           // nullptr if not found
    ListNode* getHead() const;
    void displayGames() const;
private:
    ListNode* head;
};

// ===== BST (keyed by id): Alhussien =====
class GameBST {
public:
    GameBST();
    ~GameBST();
    void insert(Game* game);
    Game* search(int id) const;                       // nullptr if not found
    void remove(int id);                              // call BEFORE GameList::removeGame
    void displayInOrder() const;
    void displayPreOrder() const;
private:
    TreeNode* root;
};

// ===== Queue (waiting list): Sarah =====
class WaitQueue {
public:
    WaitQueue();
    ~WaitQueue();
    void enqueue(const LoanRecord& request);
    bool dequeueForGame(int gameId, LoanRecord& out); // first request for this game
    void peekFront() const;
    bool isEmpty() const;
    int size() const;
    void display() const;
private:
    struct Node { LoanRecord data; Node* next; };
    Node* front;
    Node* rear;
    int count;
};

// ===== Stack (return history): Malak =====
class ReturnStack {
public:
    ReturnStack();
    ~ReturnStack();
    void push(const LoanRecord& record);
    bool pop(LoanRecord& out);                        // false if empty
    bool peek(LoanRecord& out) const;                 // false if empty
    bool isEmpty() const;
    int size() const;
    void display() const;
private:
    struct Node { LoanRecord data; Node* next; };
    Node* top;
};

// ===== Menu + Validation: Jana =====
void showMenu();
int readInt(const std::string& prompt, int minValue, int maxValue);
std::string readText(const std::string& prompt);      // rejects empty input

#endif
