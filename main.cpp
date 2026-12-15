#include "common.h"
#include <iostream>
#include <string>

using namespace std;

// Helper: remove leading and trailing whitespace from a string
string trimText(const string& text) {
    int start = 0;
    int end = static_cast<int>(text.length()) - 1;

    while (start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r' || text[start] == '\n')) {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r' || text[end] == '\n')) {
        end--;
    }

    if (start > end) {
        return "";
    }
    return text.substr(start, end - start + 1);
}

// Helper: check if text contains only English letters (A-Z, a-z) and spaces
bool isLettersAndSpacesOnly(const string& text) {
    for (int i = 0; i < static_cast<int>(text.length()); i++) {
        char c = text[i];
        bool isUpper = (c >= 'A' && c <= 'Z');
        bool isLower = (c >= 'a' && c <= 'z');
        bool isSpace = (c == ' ');
        if (!isUpper && !isLower && !isSpace) {
            return false;
        }
    }
    return true;
}

// Required by common.h: display the main menu options
void showMenu() {
    cout << "\n===== Board Game Lending Desk =====\n";
    cout << "1.  Add a game\n";
    cout << "2.  Remove a game\n";
    cout << "3.  Display all games (linked list order)\n";
    cout << "4.  Display games sorted by ID (BST in-order)\n";
    cout << "5.  Search for a game by ID\n";
    cout << "6.  Borrow a game\n";
    cout << "7.  Return a game\n";
    cout << "8.  Undo last return\n";
    cout << "9.  Show waitlist with its size\n";
    cout << "10. Show return history with its size\n";
    cout << "11. Update a game's title\n";
    cout << "12. Display games sorted by title (insertion sort)\n";
    cout << "13. Display games in BST pre-order\n";
    cout << "0.  Exit\n";
    cout << "===================================\n";
}

// Required by common.h: read a validated whole number within [minValue, maxValue]
int readInt(const string& prompt, int minValue, int maxValue) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            return minValue - 1; // Return out-of-range sentinel on EOF
        }

        string trimmed = trimText(line);
        if (trimmed.empty()) {
            cout << "Invalid input. Input cannot be empty.\n";
            continue;
        }

        int startIndex = 0;
        bool isNegative = false;
        if (trimmed[0] == '-') {
            if (trimmed.length() == 1) {
                cout << "Invalid input. Please enter a whole number.\n";
                continue;
            }
            isNegative = true;
            startIndex = 1;
        }

        bool validDigits = true;
        for (int i = startIndex; i < static_cast<int>(trimmed.length()); i++) {
            if (trimmed[i] < '0' || trimmed[i] > '9') {
                validDigits = false;
                break;
            }
        }

        if (!validDigits) {
            cout << "Invalid input. Please enter a whole number (no letters or decimals).\n";
            continue;
        }

        long long value = 0;
        bool overflow = false;
        for (int i = startIndex; i < static_cast<int>(trimmed.length()); i++) {
            value = value * 10 + (trimmed[i] - '0');
            if (value > 1000000000LL) {
                overflow = true;
                break;
            }
        }

        if (isNegative) {
            value = -value;
        }

        if (overflow || value < minValue || value > maxValue) {
            cout << "Out of range. Please enter a number between "
                 << minValue << " and " << maxValue << ".\n";
            continue;
        }

        return static_cast<int>(value);
    }
}

// Required by common.h: read a trimmed non-empty line of text
string readText(const string& prompt) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            return ""; // Return empty string on EOF
        }

        string trimmed = trimText(line);
        if (trimmed.empty()) {
            cout << "Input cannot be empty. Please try again.\n";
            continue;
        }

        return trimmed;
    }
}

// Helper: read a validated member name (letters & spaces only, max 30 chars)
string readName(const string& prompt) {
    while (true) {
        string name = readText(prompt);
        if (cin.eof() || name.empty()) {
            return "";
        }
        if (!isLettersAndSpacesOnly(name)) {
            cout << "Invalid name. Please use letters and spaces only.\n";
            continue;
        }
        if (name.length() > 30) {
            cout << "Name is too long. Maximum 30 characters allowed.\n";
            continue;
        }
        return name;
    }
}

// Helper: read a validated game title (non-empty, max 40 chars)
string readTitle(const string& prompt) {
    while (true) {
        string title = readText(prompt);
        if (cin.eof() || title.empty()) {
            return "";
        }
        if (title.length() > 40) {
            cout << "Title is too long. Maximum 40 characters allowed.\n";
            continue;
        }
        return title;
    }
}

// Helper: read a yes/no response (accepts y, Y, n, N only)
bool readYesNo(const string& prompt) {
    while (true) {
        string answer = readText(prompt);
        if (cin.eof() || answer.empty()) {
            return false;
        }
        if (answer.length() == 1) {
            if (answer[0] == 'y' || answer[0] == 'Y') {
                return true;
            }
            if (answer[0] == 'n' || answer[0] == 'N') {
                return false;
            }
        }
        cout << "Invalid choice. Please enter y or n only.\n";
    }
}

// Helper: wait for Enter so the result stays on screen before the menu reprints
void waitForEnter() {
    cout << "\nPress Enter to return to the menu...";
    string pauseLine;
    getline(cin, pauseLine);
}

// Helper: print one game's details
void printGame(const Game* game) {
    if (game == nullptr) {
        return;
    }
    cout << "ID: " << game->id
         << " | Title: " << game->title
         << " | Status: " << (game->available ? "Available" : "Borrowed")
         << "\n";
}

// Startup helper: add 5 sample games so the demo is ready to test
void addSampleGames(GameList& list, GameBST& bst) {
    int sampleIds[5] = { 105, 102, 108, 101, 104 };
    string sampleTitles[5] = { "Uno", "Catan", "Monopoly", "Chess", "Azul" };

    for (int i = 0; i < 5; i++) {
        if (list.addGame(sampleIds[i], sampleTitles[i])) {
            Game* ptr = list.findGame(sampleIds[i]);
            bst.insert(ptr);
        }
    }
}

// Menu option 1: add a new game to the list and BST
void handleAddGame(GameList& list, GameBST& bst) {
    int id = readInt("Enter game ID (1 - 99999): ", 1, 99999);
    if (cin.eof()) return;

    string title = readTitle("Enter game title (max 40 characters): ");
    if (cin.eof()) return;

    if (list.addGame(id, title)) {
        Game* gamePtr = list.findGame(id);
        bst.insert(gamePtr);
        cout << "Game added successfully: ";
        printGame(gamePtr);
    } else {
        cout << "Error: A game with ID " << id << " already exists.\n";
    }
}

// Menu option 2: remove a game from the BST first, then from the list
void handleRemoveGame(GameList& list, GameBST& bst) {
    int id = readInt("Enter game ID to remove (1 - 99999): ", 1, 99999);
    if (cin.eof()) return;

    Game* game = bst.search(id);
    if (game == nullptr) {
        cout << "Game with ID " << id << " was not found.\n";
        return;
    }

    if (!game->available) {
        cout << "Cannot remove \"" << game->title << "\" because it is currently borrowed.\n";
        return;
    }

    // Remove from BST first because BST nodes hold pointers into the linked list
    bst.remove(id);
    list.removeGame(id);
    cout << "Game ID " << id << " removed successfully.\n";
}

// Menu option 5: search for a game by ID using the BST
void handleSearchGame(const GameBST& bst) {
    int id = readInt("Enter game ID to search (1 - 99999): ", 1, 99999);
    if (cin.eof()) return;

    Game* game = bst.search(id);
    if (game == nullptr) {
        cout << "Game with ID " << id << " was not found.\n";
    } else {
        cout << "Game found -> ";
        printGame(game);
    }
}

// Menu option 6: borrow a game or join the waitlist if already borrowed
void handleBorrowGame(GameBST& bst, WaitQueue& waitQueue) {
    int id = readInt("Enter game ID to borrow (1 - 99999): ", 1, 99999);
    if (cin.eof()) return;

    Game* game = bst.search(id);
    if (game == nullptr) {
        cout << "Error: Game with ID " << id << " does not exist.\n";
        return;
    }

    if (game->available) {
        game->available = false;
        cout << "You have borrowed \"" << game->title << "\" (ID " << id << ").\n";
    } else {
        cout << "\"" << game->title << "\" is currently borrowed.\n";
        bool join = readYesNo("Would you like to join the waitlist? (y/n): ");
        if (cin.eof()) return;

        if (join) {
            string memberName = readName("Enter member name (letters only, max 30 chars): ");
            if (cin.eof()) return;

            LoanRecord request;
            request.gameId = id;
            request.memberName = memberName;
            waitQueue.enqueue(request);
            cout << memberName << " has been added to the waitlist for game ID " << id << ".\n";
        } else {
            cout << "No waitlist entry added.\n";
        }
    }
}

// Menu option 7: return a borrowed game, record it, and lend to waitlist if any
void handleReturnGame(GameBST& bst, WaitQueue& waitQueue, ReturnStack& returnStack) {
    int id = readInt("Enter game ID to return (1 - 99999): ", 1, 99999);
    if (cin.eof()) return;

    Game* game = bst.search(id);
    if (game == nullptr) {
        cout << "Error: Game with ID " << id << " does not exist.\n";
        return;
    }

    if (game->available) {
        cout << "Error: \"" << game->title << "\" is already available (not borrowed).\n";
        return;
    }

    string memberName = readName("Enter returning member name (letters only, max 30 chars): ");
    if (cin.eof()) return;

    LoanRecord record;
    record.gameId = id;
    record.memberName = memberName;
    returnStack.push(record);

    LoanRecord nextBorrower;
    if (waitQueue.dequeueForGame(id, nextBorrower)) {
        // Keep game->available = false because it is lent directly to the waiting member
        cout << "Game \"" << game->title << "\" returned by " << memberName << ".\n";
        cout << "Waitlist match! Directly lent to: " << nextBorrower.memberName << ".\n";
    } else {
        game->available = true;
        cout << "Game \"" << game->title << "\" returned by " << memberName << " and is now available.\n";
    }
}

// Menu option 8: undo the most recent return from the ReturnStack
void handleUndoReturn(GameBST& bst, ReturnStack& returnStack) {
    LoanRecord lastReturn;
    if (!returnStack.peek(lastReturn)) {
        cout << "Cannot undo: Return history stack is empty.\n";
        return;
    }

    Game* game = bst.search(lastReturn.gameId);
    if (game == nullptr) {
        cout << "Cannot undo return for game ID " << lastReturn.gameId
             << ": the game no longer exists in the inventory.\n";
        return;
    }

    if (!game->available) {
        cout << "Cannot undo return for \"" << game->title << "\" (ID " << lastReturn.gameId
             << "): the game is currently borrowed.\n";
        return;
    }

    returnStack.pop(lastReturn);
    game->available = false;
    cout << "Undo successful! \"" << game->title << "\" (returned by "
         << lastReturn.memberName << ") is marked as borrowed again.\n";
}

// Menu option 11: find game in BST and update its title
void handleUpdateTitle(GameBST& bst) {
    int id = readInt("Enter game ID to update (1 - 99999): ", 1, 99999);
    if (cin.eof()) return;

    Game* game = bst.search(id);
    if (game == nullptr) {
        cout << "Game with ID " << id << " was not found.\n";
        return;
    }

    cout << "Current title: " << game->title << "\n";
    string newTitle = readTitle("Enter new title (max 40 characters): ");
    if (cin.eof()) return;

    game->title = newTitle;
    cout << "Title updated successfully!\n";
    printGame(game);
}

// Menu option 12: display games sorted alphabetically by title using insertion sort
void displaySortedByTitle(const GameList& list) {
    ListNode* head = list.getHead();
    if (head == nullptr) {
        cout << "No games in inventory.\n";
        return;
    }

    int count = 0;
    ListNode* curr = head;
    while (curr != nullptr) {
        count++;
        curr = curr->next;
    }

    // Copy Game* pointers into a temporary plain array without modifying list or BST
    Game** games = new Game*[count];
    curr = head;
    for (int i = 0; i < count; i++) {
        games[i] = &(curr->data);
        curr = curr->next;
    }

    // Insertion sort was chosen because it is simple to write and works very well
    // for small lists. Complexity: O(n^2) worst case, O(n) when already sorted.
    for (int i = 1; i < count; i++) {
        Game* key = games[i];
        int j = i - 1;
        while (j >= 0 && games[j]->title > key->title) {
            games[j + 1] = games[j];
            j--;
        }
        games[j + 1] = key;
    }

    cout << "\n--- Games Sorted by Title (Insertion Sort) ---\n";
    for (int i = 0; i < count; i++) {
        printGame(games[i]);
    }
    cout << "Total Games: " << count << "\n";

    delete[] games;
}

int main() {
    GameList gameList;
    GameBST gameBST;
    WaitQueue waitQueue;
    ReturnStack returnStack;

    // Load 5 sample games at startup
    addSampleGames(gameList, gameBST);

    cout << "Welcome to the Board Game Lending Desk!\n";

    while (true) {
        showMenu();
        int choice = readInt("Choose an option (0 - 13): ", 0, 13);

        if (cin.eof()) {
            cout << "\nEnd of input reached. Exiting cleanly.\n";
            break;
        }

        if (choice == 0) {
            cout << "Goodbye!\n";
            break;
        }

        switch (choice) {
            case 1:
                handleAddGame(gameList, gameBST);
                break;
            case 2:
                handleRemoveGame(gameList, gameBST);
                break;
            case 3:
                gameList.displayGames();
                break;
            case 4:
                gameBST.displayInOrder();
                break;
            case 5:
                handleSearchGame(gameBST);
                break;
            case 6:
                handleBorrowGame(gameBST, waitQueue);
                break;
            case 7:
                handleReturnGame(gameBST, waitQueue, returnStack);
                break;
            case 8:
                handleUndoReturn(gameBST, returnStack);
                break;
            case 9:
                cout << "Waitlist size: " << waitQueue.size() << "\n";
                if (!waitQueue.isEmpty()) {
                    waitQueue.peekFront();
                }
                waitQueue.display();
                break;
            case 10:
                cout << "Return history size: " << returnStack.size() << "\n";
                returnStack.display();
                break;
            case 11:
                handleUpdateTitle(gameBST);
                break;
            case 12:
                displaySortedByTitle(gameList);
                break;
            case 13:
                gameBST.displayPreOrder();
                break;
            default:
                cout << "Invalid option. Please choose 0 - 13.\n";
                break;
        }

        if (cin.eof()) {
            cout << "\nEnd of input reached. Exiting cleanly.\n";
            break;
        }

        // Keep the result visible until the user presses Enter
        waitForEnter();
    }

    return 0;
}
