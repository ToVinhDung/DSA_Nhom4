#ifndef QUEUE_STACK_H
#define QUEUE_STACK_H

#include "book_reader.h"

// =============================================================================
// MODULE 3: HANG DOI DAT CHO (QUEUE FIFO) & NGAN XEP HOAN TAC (STACK LIFO)
// =============================================================================

struct WaitItem {
    string readerId;
    string bookId;
};

struct WaitNode {
    WaitItem data;
    WaitNode* next;
};

struct WaitQueue {
    WaitNode* frontNode = nullptr;
    WaitNode* rearNode = nullptr;
    int dem = 0;
};

struct UndoAction {
    string type;                  // "ADD", "DELETE", "EDIT", "BORROW", "RETURN", "SERVE_QUEUE"
    Book bookData;                // Ban sao doc lap du lieu sach
    string readerId;              // Ma doc gia thuc hien muon/tra
    string autoAssignedReaderId;  // Ma doc gia duoc tu dong chuyen sach tu hang cho
};

struct UndoNode {
    UndoAction data;
    UndoNode* next;
};

struct UndoStack {
    UndoNode* topNode = nullptr;
    int dem = 0;
};

// Cac ham thao tac tren Hang doi dat cho WaitQueue (FIFO)
void initWaitQueue(WaitQueue &q);
bool containsWait(const WaitQueue &q, const string &readerId, const string &bookId);
int countWaitForBook(const WaitQueue &q, const string &bookId);
int getWaitPositionForBook(const WaitQueue &q, const string &readerId, const string &bookId);
bool isFirstWaitForBook(const WaitQueue &q, const string &readerId, const string &bookId);
bool enqueueWait(WaitQueue &q, const string &readerId, const string &bookId);
void enqueueWaitFront(WaitQueue &q, const string &readerId, const string &bookId);
void dequeueWait(WaitQueue &q);
bool popFirstForBook(WaitQueue &q, const string &bookId, string &outReaderId);
bool removeWaitItem(WaitQueue &q, const string &readerId, const string &bookId);
WaitItem frontWait(const WaitQueue &q);
bool isWaitQueueEmpty(const WaitQueue &q);
int waitQueueSize(const WaitQueue &q);
void printWaitQueue(const WaitQueue &q);
void freeWaitQueue(WaitQueue &q);

// Cac ham thao tac tren Ngan xep hoan tac UndoStack (LIFO)
void initUndoStack(UndoStack &st);
void pushUndo(UndoStack &st, const string &type, const Book &b,
              const string &readerId = "", const string &autoAssignedReaderId = "");
bool popUndo(UndoStack &st, UndoAction &outAction);
bool isUndoStackEmpty(const UndoStack &st);
int undoStackSize(const UndoStack &st);
void freeUndoStack(UndoStack &st);

#endif // QUEUE_STACK_H
