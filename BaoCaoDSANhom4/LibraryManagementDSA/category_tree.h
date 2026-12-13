#ifndef CATEGORY_TREE_H
#define CATEGORY_TREE_H

#include "search_sort.h"

// =============================================================================
// MODULE 4: CAY PHAN LOAI THE LOAI TONG QUAT (LCRS TREE)
// - Bieu dien Con trai nhat - Anh em ke phai (Left-Child Right-Sibling)
// - Duyet Pre-order hien thi muc luc va Post-order giai phong bo nho
// =============================================================================

struct Category {
    string name;
    DynArray books;                  // Con tro Book* thuoc truc tiep the loai nay
    Category* firstChild = nullptr;
    Category* nextSibling = nullptr;
};

Category* createCategory(const string &name);
Category* findCategory(Category* root, const string &name);
bool addCategory(Category* root, const string &parentName, const string &childName);
bool assignBookPtrToCategory(Category* root, const string &catName, Book* target, bool checkDup = true);
bool assignBookToCategory(Category* root, const SearchManager &mgr, const string &catName, const string &bookId);
bool removeBookFromSingleNode(Category* cat, Book* target);
void removeBookFromTreeFallback(Category* root, Book* target);
void removeBookFromTree(Category* root, Book* target, const string &catHint = "");
void initCategoryTreeFromList(Category* root, Node* head);
void printCategory(Category* root, int level = 0);
void freeCategoryTree(Category* root);

#endif // CATEGORY_TREE_H
