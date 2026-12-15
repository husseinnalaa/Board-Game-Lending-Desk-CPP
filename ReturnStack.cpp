#include "common.h"
#include <iostream>
using namespace std;

// Constructor: the stack starts empty
ReturnStack::ReturnStack() {
    top = nullptr;
}

// Destructor: delete all nodes so there is no memory leak
ReturnStack::~ReturnStack() {
    LoanRecord temp;
    while (pop(temp)) {
        // pop already deletes the node
    }
}

// push: add a new record on top of the stack
void ReturnStack::push(const LoanRecord& record) {
    Node* newNode = new Node;
    newNode->data = record;
    newNode->next = top;
    top = newNode;
}

// pop: remove the top record and give it back in out
bool ReturnStack::pop(LoanRecord& out) {
    if (isEmpty()) {
        return false;
    }
    Node* temp = top;
    out = temp->data;
    top = top->next;
    delete temp;
    return true;
}

// peek: read the top record without removing it
bool ReturnStack::peek(LoanRecord& out) const {
    if (isEmpty()) {
        return false;
    }
    out = top->data;
    return true;
}

// isEmpty: true if there is nothing in the stack
bool ReturnStack::isEmpty() const {
    return top == nullptr;
}

// size: number of records currently in the stack
int ReturnStack::size() const {
    int count = 0;
    Node* current = top;
    while (current != nullptr) {
        count++;
        current = current->next;
    }
    return count;
}

// display: print the return history, latest return first
void ReturnStack::display() const {
    if (isEmpty()) {
        cout << "No returned games yet." << endl;
        return;
    }
    cout << "Return history (latest first):" << endl;
    Node* current = top;
    int number = 1;
    while (current != nullptr) {
        cout << number << ". Game ID: " << current->data.gameId
             << " | Member: " << current->data.memberName << endl;
        current = current->next;
        number++;
    }
}
