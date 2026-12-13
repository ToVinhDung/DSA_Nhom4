#include "category_tree.h"
#include <iostream>

using namespace std;

Category* createCategory(const string &name) {
    Category* node = new Category;
    node->name = sanitizeField(name);
    initArray(node->books, 4);
    node->firstChild = nullptr;
    node->nextSibling = nullptr;
    return node;
}

Category* findCategory(Category* root, const string &name) {
    if (root == nullptr) return nullptr;
    if (toLowerStr(root->name) == toLowerStr(trimStr(name))) return root;
    Category* found = findCategory(root->firstChild, name);
    if (found != nullptr) return found;
    return findCategory(root->nextSibling, name);
}

bool addCategory(Category* root, const string &parentName, const string &childName) {
    string cleanChild = sanitizeField(childName);
    if (cleanChild.empty()) return false;
    Category* parent = findCategory(root, parentName);
    if (parent == nullptr || findCategory(root, cleanChild) != nullptr) return false;
    Category* child = createCategory(cleanChild);
    if (parent->firstChild == nullptr) {
        parent->firstChild = child;
    } else {
        Category* p = parent->firstChild;
        while (p->nextSibling != nullptr) p = p->nextSibling;
        p->nextSibling = child;
    }
    return true;
}

bool assignBookPtrToCategory(Category* root, const string &catName, Book* target, bool checkDup) {
    string cleanCat = sanitizeField(catName);
    if (root == nullptr || target == nullptr || cleanCat.empty()) return false;
    Category* cat = findCategory(root, cleanCat);
    if (cat == nullptr) {
        addCategory(root, root->name, cleanCat);
        cat = findCategory(root, cleanCat);
    }
    if (cat == nullptr) return false;
    if (checkDup) {
        for (int i = 0; i < cat->books.size; i++) {
            if (cat->books.arr[i] == target) return false;
        }
    }
    pushArray(cat->books, target);
    return true;
}

bool assignBookToCategory(Category* root, const SearchManager &mgr, const string &catName, const string &bookId) {
    int idx = binarySearchId(mgr.idList, 0, mgr.idList.size - 1, bookId);
    if (idx == -1) return false;
    return assignBookPtrToCategory(root, catName, mgr.idList.arr[idx], true);
}

bool removeBookFromSingleNode(Category* cat, Book* target) {
    if (cat == nullptr || target == nullptr) return false;
    for (int i = 0; i < cat->books.size; i++) {
        if (cat->books.arr[i] == target) {
            cat->books.arr[i] = cat->books.arr[--cat->books.size];
            return true;
        }
    }
    return false;
}

void removeBookFromTreeFallback(Category* root, Book* target) {
    if (root == nullptr || target == nullptr) return;
    if (removeBookFromSingleNode(root, target)) return;
    removeBookFromTreeFallback(root->firstChild, target);
    removeBookFromTreeFallback(root->nextSibling, target);
}

void removeBookFromTree(Category* root, Book* target, const string &catHint) {
    if (root == nullptr || target == nullptr) return;
    string hint = catHint.empty() ? target->category : catHint;
    if (!hint.empty()) {
        Category* cat = findCategory(root, hint);
        if (cat != nullptr && removeBookFromSingleNode(cat, target)) return;
    }
    removeBookFromTreeFallback(root, target);
}

void initCategoryTreeFromList(Category* root, Node* head) {
    for (Node* p = head; p != nullptr; p = p->next) {
        assignBookPtrToCategory(root, p->data.category, &(p->data), false);
    }
}

void printCategory(Category* root, int level) {
    if (root == nullptr) return;
    cout << string((size_t)(level * 4), ' ') << "|-- " << root->name;
    if (root->books.size > 0) {
        cout << " (" << root->books.size << " dau sach)";
    }
    cout << "\n";
    const int MAX_SHOW = 5;
    int showCount = (root->books.size < MAX_SHOW) ? root->books.size : MAX_SHOW;
    for (int i = 0; i < showCount; i++) {
        cout << string((size_t)((level + 1) * 4), ' ') << "* [" << root->books.arr[i]->id
             << "] " << root->books.arr[i]->title << "\n";
    }
    if (root->books.size > MAX_SHOW) {
        cout << string((size_t)((level + 1) * 4), ' ') << "... (con them "
             << (root->books.size - MAX_SHOW) << " dau sach khac)\n";
    }
    printCategory(root->firstChild, level + 1);
    printCategory(root->nextSibling, level);
}

void freeCategoryTree(Category* root) {
    if (root == nullptr) return;
    freeCategoryTree(root->firstChild);
    freeCategoryTree(root->nextSibling);
    freeArray(root->books);
    delete root;
}
