#include "queue_stack.h"
#include <iomanip>
#include <iostream>

using namespace std;

// --- Hang doi dat cho WaitQueue (FIFO) ---

void initWaitQueue(WaitQueue &q) {
    q.frontNode = nullptr;
    q.rearNode = nullptr;
    q.dem = 0;
}

bool containsWait(const WaitQueue &q, const string &readerId, const string &bookId) {
    string rKey = toLowerStr(trimStr(readerId));
    string bKey = toLowerStr(trimStr(bookId));
    for (WaitNode* cur = q.frontNode; cur != nullptr; cur = cur->next) {
        if (toLowerStr(cur->data.readerId) == rKey && toLowerStr(cur->data.bookId) == bKey) {
            return true;
        }
    }
    return false;
}

int countWaitForBook(const WaitQueue &q, const string &bookId) {
    string bKey = toLowerStr(trimStr(bookId));
    int cnt = 0;
    for (WaitNode* cur = q.frontNode; cur != nullptr; cur = cur->next) {
        if (toLowerStr(cur->data.bookId) == bKey) {
            cnt++;
        }
    }
    return cnt;
}

int getWaitPositionForBook(const WaitQueue &q, const string &readerId, const string &bookId) {
    string rKey = toLowerStr(trimStr(readerId));
    string bKey = toLowerStr(trimStr(bookId));
    int pos = 0;
    for (WaitNode* cur = q.frontNode; cur != nullptr; cur = cur->next) {
        if (toLowerStr(cur->data.bookId) == bKey) {
            pos++;
            if (toLowerStr(cur->data.readerId) == rKey) {
                return pos;
            }
        }
    }
    return -1;
}

bool isFirstWaitForBook(const WaitQueue &q, const string &readerId, const string &bookId) {
    return getWaitPositionForBook(q, readerId, bookId) == 1;
}

bool enqueueWait(WaitQueue &q, const string &readerId, const string &bookId) {
    string cleanR = trimStr(readerId);
    string cleanB = trimStr(bookId);
    if (cleanR.empty() || cleanB.empty()) return false;
    if (containsWait(q, cleanR, cleanB)) return false;

    WaitNode* newNode = new WaitNode;
    newNode->data.readerId = cleanR;
    newNode->data.bookId = cleanB;
    newNode->next = nullptr;

    if (q.rearNode == nullptr) {
        q.frontNode = q.rearNode = newNode;
    } else {
        q.rearNode->next = newNode;
        q.rearNode = newNode;
    }
    q.dem++;
    return true;
}

void enqueueWaitFront(WaitQueue &q, const string &readerId, const string &bookId) {
    WaitNode* newNode = new WaitNode;
    newNode->data.readerId = trimStr(readerId);
    newNode->data.bookId = trimStr(bookId);
    newNode->next = q.frontNode;

    q.frontNode = newNode;
    if (q.rearNode == nullptr) q.rearNode = newNode;
    q.dem++;
}

void dequeueWait(WaitQueue &q) {
    if (q.frontNode == nullptr) return;
    WaitNode* temp = q.frontNode;
    q.frontNode = q.frontNode->next;
    if (q.frontNode == nullptr) q.rearNode = nullptr;
    delete temp;
    q.dem--;
}

bool popFirstForBook(WaitQueue &q, const string &bookId, string &outReaderId) {
    string key = toLowerStr(trimStr(bookId));
    WaitNode* prev = nullptr;
    WaitNode* cur = q.frontNode;
    while (cur != nullptr) {
        if (toLowerStr(cur->data.bookId) == key) {
            outReaderId = cur->data.readerId;
            if (cur == q.frontNode) {
                q.frontNode = cur->next;
                if (q.frontNode == nullptr) q.rearNode = nullptr;
            } else {
                prev->next = cur->next;
                if (cur == q.rearNode) q.rearNode = prev;
            }
            delete cur;
            q.dem--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

bool removeWaitItem(WaitQueue &q, const string &readerId, const string &bookId) {
    string rKey = toLowerStr(trimStr(readerId));
    string bKey = toLowerStr(trimStr(bookId));
    WaitNode* prev = nullptr;
    WaitNode* cur = q.frontNode;
    while (cur != nullptr) {
        if (toLowerStr(cur->data.readerId) == rKey && toLowerStr(cur->data.bookId) == bKey) {
            if (cur == q.frontNode) {
                q.frontNode = cur->next;
                if (q.frontNode == nullptr) q.rearNode = nullptr;
            } else {
                prev->next = cur->next;
                if (cur == q.rearNode) q.rearNode = prev;
            }
            delete cur;
            q.dem--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

WaitItem frontWait(const WaitQueue &q) {
    WaitItem emptyItem = {"", ""};
    if (q.frontNode == nullptr) return emptyItem;
    return q.frontNode->data;
}

bool isWaitQueueEmpty(const WaitQueue &q) {
    return q.frontNode == nullptr;
}

int waitQueueSize(const WaitQueue &q) {
    return q.dem;
}

void printWaitQueue(const WaitQueue &q) {
    if (q.frontNode == nullptr) {
        cout << "\n  [!] Hang doi dat cho hien dang trong!\n";
        return;
    }
    cout << "\n====================================================================\n";
    cout << "                   HANG DOI DAT CHO (QUEUE FIFO)                    \n";
    cout << "====================================================================\n";
    cout << left << setw(8) << "STT"
         << setw(25) << "Ma Doc Gia (MSSV)"
         << setw(25) << "Ma Sach Cho Muon" << "\n";
    cout << "--------------------------------------------------------------------\n";
    WaitNode* cur = q.frontNode;
    int stt = 1;
    while (cur != nullptr) {
        cout << left << setw(8) << stt++
             << setw(25) << cur->data.readerId
             << setw(25) << cur->data.bookId << "\n";
        cur = cur->next;
    }
    cout << "====================================================================\n";
    cout << "Tong cong: " << q.dem << " nguoi dang cho trong hang doi.\n";
}

void freeWaitQueue(WaitQueue &q) {
    while (q.frontNode != nullptr) {
        WaitNode* temp = q.frontNode;
        q.frontNode = q.frontNode->next;
        delete temp;
    }
    q.rearNode = nullptr;
    q.dem = 0;
}

// --- Ngan xep hoan tac UndoStack (LIFO) ---

void initUndoStack(UndoStack &st) {
    st.topNode = nullptr;
    st.dem = 0;
}

void pushUndo(UndoStack &st, const string &type, const Book &b,
              const string &readerId, const string &autoAssignedReaderId) {
    UndoNode* newNode = new UndoNode;
    newNode->data.type = type;
    newNode->data.bookData = b;
    newNode->data.readerId = readerId;
    newNode->data.autoAssignedReaderId = autoAssignedReaderId;
    newNode->next = st.topNode;
    st.topNode = newNode;
    st.dem++;
}

bool popUndo(UndoStack &st, UndoAction &outAction) {
    if (st.topNode == nullptr) return false;
    outAction = st.topNode->data;
    UndoNode* temp = st.topNode;
    st.topNode = st.topNode->next;
    delete temp;
    st.dem--;
    return true;
}

bool isUndoStackEmpty(const UndoStack &st) {
    return st.topNode == nullptr;
}

int undoStackSize(const UndoStack &st) {
    return st.dem;
}

void freeUndoStack(UndoStack &st) {
    while (st.topNode != nullptr) {
        UndoNode* temp = st.topNode;
        st.topNode = st.topNode->next;
        delete temp;
    }
    st.dem = 0;
}
