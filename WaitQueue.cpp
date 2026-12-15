#include "common.h"
#include <iostream>

using namespace std;


WaitQueue::WaitQueue() {
    front = nullptr;
    rear = nullptr;
    count = 0;
}

WaitQueue::~WaitQueue() {
    Node* current = front;
    while (current != nullptr) {
        Node* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    front = nullptr;
    rear = nullptr;
    count = 0;
}
bool WaitQueue::isEmpty() const {
    return front == nullptr;
}

int WaitQueue::size() const {
    return count;
}

void WaitQueue::enqueue(const LoanRecord& request) {
    Node* newNode = new Node;
    newNode->data = request;
    newNode->next = nullptr;

    if (isEmpty()) {
        front = newNode;
        rear = newNode;
    }
    else {
        rear->next = newNode;
        rear = newNode;
    }
    count++;
}

bool WaitQueue::dequeueForGame(int gameId, LoanRecord& out) {
    if (isEmpty()) {
        return false;
    }

    if (front->data.gameId == gameId) {
        Node* temp = front;
        out = temp->data;
        front = front->next;
        if (front == nullptr) {
            rear = nullptr;
        }
        delete temp;
        count--;
        return true;
    }

    Node* prev = front;
    Node* curr = front->next;
    while (curr != nullptr && curr->data.gameId != gameId) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == nullptr) {
        return false;
    }

    out = curr->data;
    prev->next = curr->next;
    if (curr == rear) {
        rear = prev;
    }
    delete curr;
    count--;
    return true;
}

void WaitQueue::peekFront() const {
    if (isEmpty()) {
        cout << "The waitlist is empty.\n";
        return;
    }
    cout << "Next in line -> Member: " << front->data.memberName
        << " | Game ID: " << front->data.gameId << "\n";
}

void WaitQueue::display() const {
    if (isEmpty()) {
        cout << "The waitlist is empty.\n";
        return;
    }
    cout << "\n--- Borrower Waitlist (FIFO) ---\n";
    Node* current = front;
    int number = 1;
    while (current != nullptr) {
        cout << number << ". Member: " << current->data.memberName
            << " | Game ID: " << current->data.gameId << "\n";
        current = current->next;
        number++;
    }
    cout << "Total Waiting: " << count << "\n";
}
