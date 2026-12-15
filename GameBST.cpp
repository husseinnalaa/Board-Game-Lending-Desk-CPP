#include "common.h"
#include <iostream>

using namespace std;

// deletes all tree nodes
void destroyTree(TreeNode* node) {
    if (node == nullptr) {
        return;
    }
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

// inserts a game pointer into the BST
TreeNode* insertHelper(TreeNode* node, Game* game) {
    // Base case: reached an empty spot, create a new node here
    if (node == nullptr) {
        TreeNode* newNode = new TreeNode;
        newNode->game = game;
        newNode->left = nullptr;
        newNode->right = nullptr;
        return newNode;
    }

    // Smaller ID goes left & larger ID goes right
    if (game->id < node->game->id) {
        node->left = insertHelper(node->left, game);
    }
    else if (game->id > node->game->id) {
        node->right = insertHelper(node->right, game);
    }
    // Duplicate IDs ignored

    return node;
}

// searches for game by ID
Game* searchHelper(TreeNode* node, int id) {
    if (node == nullptr) {
        return nullptr;
    }
    if (id == node->game->id) {
        return node->game;
    }
    if (id < node->game->id) {
        return searchHelper(node->left, id);
    }
    return searchHelper(node->right, id);
}

// prints games sorted by ID (In-Order: Left -> Root -> Right)
void inOrderHelper(TreeNode* node) {
    if (node == nullptr) {
        return;
    }
    inOrderHelper(node->left);
    cout << "ID: " << node->game->id
         << " | Title: " << node->game->title
         << " | Status: " << (node->game->available ? "Available" : "Borrowed")
         << "\n";
    inOrderHelper(node->right);
}

// prints games in Pre-Order (Root -> Left -> Right)
void preOrderHelper(TreeNode* node) {
    if (node == nullptr) {
        return;
    }
    cout << "ID: " << node->game->id
         << " | Title: " << node->game->title
         << " | Status: " << (node->game->available ? "Available" : "Borrowed")
         << "\n";
    preOrderHelper(node->left);
    preOrderHelper(node->right);
}

// finds the node with the smallest ID in a subtree
TreeNode* findMinNode(TreeNode* node) {
    while (node != nullptr && node->left != nullptr) {
        node = node->left;
    }
    return node;
}

// removes a node by ID
TreeNode* removeHelper(TreeNode* node, int id) {
    if (node == nullptr) {
        return nullptr;
    }

    // Step 1: find the node
    if (id < node->game->id) {
        node->left = removeHelper(node->left, id);
    }
    else if (id > node->game->id) {
        node->right = removeHelper(node->right, id);
    }
    else {
        // Step 2: found the node & handle the 3 cases

        // Case 1: (no children) & Case 2: (only right child)
        if (node->left == nullptr) {
            TreeNode* temp = node->right;
            delete node; // delete only the tree node, NOT the Game
            return temp;
        }
        // Case 2: (only left child)
        if (node->right == nullptr) {
            TreeNode* temp = node->left;
            delete node;
            return temp;
        }

        // Case 3: (two children): replace with smallest node in right subtree
        TreeNode* successor = findMinNode(node->right);
        node->game = successor->game;
        node->right = removeHelper(node->right, successor->game->id);
    }

    return node;
}

// Class Methods:

// Constructor: starts with an empty tree
GameBST::GameBST() {
    root = nullptr;
}

// Destructor: frees all tree nodes when the program ends
GameBST::~GameBST() {
    destroyTree(root);
    root = nullptr;
}

// Public insert function
void GameBST::insert(Game* game) {
    if (game == nullptr) {
        return;
    }
    root = insertHelper(root, game);
}

// Public search function
Game* GameBST::search(int id) const {
    return searchHelper(root, id);
}

// Public remove function
void GameBST::remove(int id) {
    root = removeHelper(root, id);
}

// Public display function (sorted by ID)
void GameBST::displayInOrder() const {
    if (root == nullptr) {
        cout << "No games in BST \n";
        return;
    }
    cout << "\n Games Sorted by ID (BST In-Order)\n";
    inOrderHelper(root);
}

// Public display function (Root -> Left -> Right)
void GameBST::displayPreOrder() const {
    if (root == nullptr) {
        cout << "No games in BST \n";
        return;
    }
    cout << "\n Games in Pre-Order (BST Root -> Left -> Right)\n";
    preOrderHelper(root);
}
