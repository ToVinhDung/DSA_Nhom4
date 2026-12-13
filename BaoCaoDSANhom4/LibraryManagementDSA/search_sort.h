#ifndef SEARCH_SORT_H
#define SEARCH_SORT_H

#include "book_reader.h"

// =============================================================================
// MODULE 2: MANG DONG CON TRO, SAP XEP QUICKSORT, TIM KIEM NHI PHAN & TOP-K
// =============================================================================

struct DynArray {
    Book** arr = nullptr;
    int size = 0;
    int cap = 0;
};

struct SearchManager {
    DynArray idList;
    DynArray titleList;
    DynArray viewList;
};

// Thao tac tren mang dong con tro DynArray
void initArray(DynArray &da, int c = 8);
void pushArray(DynArray &da, Book* x);
void freeArray(DynArray &da);
void removeAtPos(DynArray &da, int pos);

// So sanh, sap xep QuickSort va tim kiem
int compareBooks(Book* a, Book* b, int mode, int order);
void quickSort(DynArray &da, int left, int right, int mode, int order);
int binarySearchId(const DynArray &idList, int left, int right, const string &targetId);
int binarySearchTitleExact(const DynArray &titleList, Book* target);
int binarySearchPrefix(const DynArray &titleList, int left, int right,
                       const string &normPre, int bestPos = -1);
void suggestBooks(const DynArray &titleList, const string &prefix, DynArray &res, int maxResults = 0);
void searchKeyword(const DynArray &da, const string &keyword, int field, DynArray &res, int maxResults = 0);
void getTopKBorrowed(DynArray &viewList, int k, DynArray &res);

// Quan ly dong bo 3 mang chi muc SearchManager
void initManager(SearchManager &mgr, Node* head);
void freeManager(SearchManager &mgr);
void insertNewBook(SearchManager &mgr, Book* newBook);
void removeBookFromManager(SearchManager &mgr, Book* target);
void updateBookTitle(SearchManager &mgr, Book* target, int knownPos = -1);

#endif // SEARCH_SORT_H
