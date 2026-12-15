#include "common.h"
#include <iostream>

using namespace std;

// Constructor: بنبدأ الـ list فاضية
GameList::GameList() {
    head = nullptr;
}

// Destructor: بنمسح كل الـ nodes عشان ميحصلش memory leak
GameList::~GameList() {
    ListNode* temp = head;
    while (temp != nullptr) {
        ListNode* nextNode = temp->next; // نحفظ الـ next قبل ما نمسح
        delete temp;
        temp = nextNode;
    }
    head = nullptr;
}
// بندور على اللعبة بالـ ID ونرجع pointer عليها (او nullptr لو مش موجودة)
Game* GameList::findGame(int id) {
    ListNode* temp = head;
    while (temp != nullptr) {
        if (temp->data.id == id) {
            return &(temp->data);
        }
        temp = temp->next;
    }
    return nullptr;
}
// اضافة لعبة جديدة في اخر الـ list
bool GameList::addGame(int id, const string& title) {
    // منع تكرار الـ ID
    if (findGame(id) != nullptr) {
        return false;
    }
    ListNode* newNode = new ListNode;
    newNode->data.id = id;
    newNode->data.title = title;
    newNode->data.available = true;
    newNode->next = nullptr;
    // لو الـ list فاضية، الـ newNode تبقى هي الـ head
    if (head == nullptr) {
        head = newNode;
    }
    else {
        // بنمشي لحد اخر node ونربطها بالجديدة
        ListNode* temp = head;
        while (temp->next != nullptr) {
            temp = temp->next;
        }
        temp->next = newNode;
    }

    return true;
}
// حذف لعبة بالـ ID
bool GameList::removeGame(int id) {
    if (head == nullptr) {
        return false;
    }
    // لو اللعبة المطلوبة هي الـ head (اول عنصر)
    if (head->data.id == id) {
        ListNode* toDelete = head;
        head = head->next;
        delete toDelete;
        return true;
    }
    // بنستخدم prev و temp عشان نمسك الـ node اللي قبل اللي هتتمسح
    ListNode* prev = head;
    ListNode* temp = head->next;

    while (temp != nullptr && temp->data.id != id) {
        prev = temp;
        temp = temp->next;
    }

    // لو الـ ID مش موجود
    if (temp == nullptr) {
        return false;
    }

    // بنفك الربط ونمسح الـ node من الـ memory
    prev->next = temp->next;
    delete temp;
    return true;
}
// بترجع الـ head لو احتجنا نلف على الـ list من بره الـ class
ListNode* GameList::getHead() const {
    return head;
}
// عرض كل الالعاب في الـ inventory وعددهم
void GameList::displayGames() const {
    if (head == nullptr) {
        cout << "No games in inventory.\n";
        return;
    }
    ListNode* temp = head;
    int count = 0;

    cout << "\n--- Game Inventory ---\n";
    while (temp != nullptr) {
        cout << "ID: " << temp->data.id
            << " | Title: " << temp->data.title
            << " | Status: " << (temp->data.available ? "Available" : "Borrowed")
            << "\n";
        temp = temp->next;
        count++;
    }
    cout << "Total Games: " << count << "\n";
}