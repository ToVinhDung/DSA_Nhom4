#include "library_system.h"
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

void initSystem(LibrarySystem &sys) {
    initListBook(sys.listBook);
    initListReader(sys.listReader);
    initWaitQueue(sys.waitQueue);
    initUndoStack(sys.undoStack);
    sys.mgr.idList.arr = nullptr;
    sys.mgr.idList.size = 0;
    sys.mgr.idList.cap = 0;
    sys.mgr.titleList.arr = nullptr;
    sys.mgr.titleList.size = 0;
    sys.mgr.titleList.cap = 0;
    sys.mgr.viewList.arr = nullptr;
    sys.mgr.viewList.size = 0;
    sys.mgr.viewList.cap = 0;
    sys.catRoot = nullptr;
    sys.totalBorrowed = 0;
}

void buildIndexes(LibrarySystem &sys) {
    initManager(sys.mgr, sys.listBook.head);
    initCategoryTreeFromList(sys.catRoot, sys.listBook.head);
    sys.totalBorrowed = demTongSachDangMuon(sys.listBook.head);
}

void freeSystem(LibrarySystem &sys) {
    freeManager(sys.mgr);
    freeCategoryTree(sys.catRoot);
    sys.catRoot = nullptr;
    freeWaitQueue(sys.waitQueue);
    freeUndoStack(sys.undoStack);
    freeListBook(sys.listBook);
    freeListReader(sys.listReader);
    sys.totalBorrowed = 0;
}

// --- Luong CRUD Sach ---

bool addBookFlow(LibrarySystem &sys, const Book &b, bool recordUndo) {
    string cleanId = sanitizeField(b.id);
    if (cleanId.empty()) {
        cout << "  [!] Ma sach khong duoc de trong.\n";
        return false;
    }
    if (binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, cleanId) != -1) {
        cout << "  [!] Ma sach [" << cleanId << "] da ton tai.\n";
        return false;
    }
    Book* ptr = addBookBack(sys.listBook, b);
    insertNewBook(sys.mgr, ptr);
    assignBookPtrToCategory(sys.catRoot, ptr->category, ptr, true);
    sys.totalBorrowed += (ptr->quantity - ptr->available);
    if (recordUndo) pushUndo(sys.undoStack, "ADD", *ptr);
    return true;
}

bool editBookFlow(LibrarySystem &sys, const string &id, const string &newTitle,
                  const string &newAuthor, const string &newCategory,
                  int newPubYear, int newQuantity, bool recordUndo) {
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, id);
    if (idx == -1) {
        cout << "  [!] Khong tim thay ma sach [" << id << "].\n";
        return false;
    }
    Book* target = sys.mgr.idList.arr[idx];
    Book oldState = *target;
    int oldTitlePos = binarySearchTitleExact(sys.mgr.titleList, target);

    if (!updateBookFields(target, newTitle, newAuthor, newCategory, newPubYear, newQuantity)) {
        return false;
    }
    if (toLowerStr(target->title) != toLowerStr(oldState.title)) {
        updateBookTitle(sys.mgr, target, oldTitlePos);
    }
    if (toLowerStr(target->category) != toLowerStr(oldState.category)) {
        removeBookFromTree(sys.catRoot, target, oldState.category);
        assignBookPtrToCategory(sys.catRoot, target->category, target, true);
    }
    if (recordUndo) pushUndo(sys.undoStack, "EDIT", oldState);
    return true;
}

bool deleteBookFlow(LibrarySystem &sys, const string &id, bool recordUndo) {
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, id);
    if (idx == -1) {
        cout << "  [!] Khong tim thay ma sach [" << id << "].\n";
        return false;
    }
    Book* target = sys.mgr.idList.arr[idx];
    int borrowed = target->quantity - target->available;
    if (borrowed > 0) {
        cout << "  [!] Khong the xoa sach [" << target->id << "] vi van con "
             << borrowed << " cuon dang duoc muon chua tra.\n";
        return false;
    }
    removeBookFromManager(sys.mgr, target);
    removeBookFromTree(sys.catRoot, target, target->category);
    Book backup;
    if (removeBookById(sys.listBook, target->id, backup)) {
        if (recordUndo) pushUndo(sys.undoStack, "DELETE", backup);
        return true;
    }
    return false;
}

// --- Luong CRUD Doc gia ---

bool addReaderFlow(LibrarySystem &sys, const Reader &r) {
    string cleanId = sanitizeField(r.id);
    if (cleanId.empty()) {
        cout << "  [!] Ma doc gia khong duoc de trong.\n";
        return false;
    }
    if (findReaderById(sys.listReader, cleanId) != nullptr) {
        cout << "  [!] Ma doc gia [" << cleanId << "] da ton tai.\n";
        return false;
    }
    return addReaderBack(sys.listReader, r) != nullptr;
}

bool editReaderFlow(LibrarySystem &sys, const string &id, const string &newName,
                    const string &newClass, const string &newPhone) {
    Reader* r = findReaderById(sys.listReader, id);
    if (r == nullptr) {
        cout << "  [!] Khong tim thay doc gia [" << id << "].\n";
        return false;
    }
    return updateReaderFields(r, newName, newClass, newPhone);
}

bool deleteReaderFlow(LibrarySystem &sys, const string &id) {
    Reader backup;
    if (!removeReaderById(sys.listReader, id, backup)) {
        if (findReaderById(sys.listReader, id) == nullptr) {
            cout << "  [!] Khong tim thay doc gia [" << id << "].\n";
        }
        return false;
    }
    return true;
}

// --- Luong Muon / Tra / Phuc vu Hang doi / Hoan tac ---

bool borrowBookFlow(LibrarySystem &sys, const string &readerId, const string &bookId, bool recordUndo) {
    string cleanReader = trimStr(readerId);
    string cleanBook = trimStr(bookId);
    if (cleanReader.empty() || cleanBook.empty()) {
        cout << "  [!] Ma doc gia va ma sach khong duoc de trong.\n";
        return false;
    }
    Reader* reader = findReaderById(sys.listReader, cleanReader);
    if (reader == nullptr) {
        cout << "  [!] Khong tim thay doc gia [" << cleanReader << "].\n";
        return false;
    }
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, cleanBook);
    if (idx == -1) {
        cout << "  [!] Khong tim thay sach [" << cleanBook << "].\n";
        return false;
    }
    Book* book = sys.mgr.idList.arr[idx];
    int waiting = countWaitForBook(sys.waitQueue, book->id);

    if (book->available > 0) {
        bool claimedFromQueue = false;
        if (waiting > 0 && book->available <= waiting) {
            if (isFirstWaitForBook(sys.waitQueue, cleanReader, book->id)) {
                string servedReader = "";
                popFirstForBook(sys.waitQueue, book->id, servedReader);
                claimedFromQueue = true;
            } else {
                bool added = enqueueWait(sys.waitQueue, cleanReader, book->id);
                int pos = getWaitPositionForBook(sys.waitQueue, cleanReader, book->id);
                cout << "  [*] Hien co " << waiting << " doc gia dang dat cho sach [" << book->id
                     << "] (so ban con lai: " << book->available << " duoc giu cho hang doi).\n";
                if (added) {
                    cout << "  [*] Da dua [" << cleanReader << "] vao hang cho (vi tri #" << pos << ").\n";
                } else {
                    cout << "  [*] Doc gia [" << cleanReader << "] da o vi tri #" << pos << " trong hang cho.\n";
                }
                return false;
            }
        }

        book->available--;
        book->borrowCount++;
        reader->borrowedCount++;
        sys.totalBorrowed++;
        if (recordUndo) {
            pushUndo(sys.undoStack, claimedFromQueue ? "SERVE_QUEUE" : "BORROW", *book, cleanReader);
        }
        cout << "  [+] Doc gia [" << cleanReader << "] muon thanh cong [" << book->id
             << " - " << book->title << "].\n";
        cout << "      Trang thai sach: Con lai " << book->available << "/" << book->quantity
             << " | Luot muon: " << book->borrowCount << "\n";
        return true;
    }

    bool added = enqueueWait(sys.waitQueue, cleanReader, book->id);
    int pos = getWaitPositionForBook(sys.waitQueue, cleanReader, book->id);
    if (added) {
        cout << "  [*] Sach [" << book->title << "] da het. Da dua [" << cleanReader
             << "] vao hang cho (vi tri #" << pos << ").\n";
    } else {
        cout << "  [*] Doc gia [" << cleanReader << "] da o vi tri #" << pos
             << " trong hang cho cho sach [" << book->id << "].\n";
    }
    return false;
}

bool returnBookFlow(LibrarySystem &sys, const string &bookId, const string &readerId, bool recordUndo) {
    string cleanBook = trimStr(bookId);
    string cleanReader = trimStr(readerId);
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, cleanBook);
    if (idx == -1) {
        cout << "  [!] Khong tim thay sach [" << cleanBook << "].\n";
        return false;
    }
    Book* book = sys.mgr.idList.arr[idx];
    if (book->available >= book->quantity) {
        cout << "  [!] Sach [" << book->title << "] da du so luong trong kho.\n";
        return false;
    }
    book->available++;
    if (sys.totalBorrowed > 0) sys.totalBorrowed--;
    if (!cleanReader.empty()) {
        Reader* retReader = findReaderById(sys.listReader, cleanReader);
        if (retReader != nullptr && retReader->borrowedCount > 0) {
            retReader->borrowedCount--;
        }
    }
    cout << "  [+] Da nhan tra sach [" << book->id << " - " << book->title << "].\n";

    string nextReader = "";
    if (popFirstForBook(sys.waitQueue, book->id, nextReader)) {
        book->available--;
        book->borrowCount++;
        sys.totalBorrowed++;
        Reader* waitReader = findReaderById(sys.listReader, nextReader);
        if (waitReader != nullptr) {
            waitReader->borrowedCount++;
        }
        cout << "  [->] Tu dong chuyen giao sach cho doc gia cho som nhat: [" << nextReader << "].\n";
    }
    cout << "      Trang thai sach: Con lai " << book->available << "/" << book->quantity
         << " | Luot muon: " << book->borrowCount << "\n";

    if (recordUndo) {
        pushUndo(sys.undoStack, "RETURN", *book, cleanReader, nextReader);
    }
    return true;
}

bool serveNextInQueueFlow(LibrarySystem &sys, bool recordUndo) {
    if (isWaitQueueEmpty(sys.waitQueue)) {
        cout << "  [!] Hang doi hien dang trong.\n";
        return false;
    }

    WaitNode* cur = sys.waitQueue.frontNode;
    while (cur != nullptr) {
        WaitItem item = cur->data;
        WaitNode* nextNode = cur->next;
        int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, item.bookId);
        if (idx == -1) {
            cout << "  [!] Sach [" << item.bookId << "] khong con ton tai, da go yeu cau cua ["
                 << item.readerId << "] khoi hang doi.\n";
            removeWaitItem(sys.waitQueue, item.readerId, item.bookId);
            cur = nextNode;
            continue;
        }
        Book* book = sys.mgr.idList.arr[idx];
        if (book->available > 0) {
            book->available--;
            book->borrowCount++;
            sys.totalBorrowed++;
            Reader* reader = findReaderById(sys.listReader, item.readerId);
            if (reader != nullptr) {
                reader->borrowedCount++;
            }
            removeWaitItem(sys.waitQueue, item.readerId, item.bookId);
            if (recordUndo) {
                pushUndo(sys.undoStack, "SERVE_QUEUE", *book, item.readerId);
            }
            cout << "  [OK] Da phuc vu doc gia [" << item.readerId
                 << "] muon sach [" << book->id << " - " << book->title << "].\n";
            cout << "       Trang thai sach: Con lai " << book->available << "/" << book->quantity
                 << " | Hang doi con lai: " << waitQueueSize(sys.waitQueue) << "\n";
            return true;
        }
        cur = nextNode;
    }

    cout << "  [!] Khong co yeu cau nao trong hang doi co sach kha dung (available > 0).\n";
    return false;
}

int serveAllAvailableInQueueFlow(LibrarySystem &sys, bool recordUndo) {
    int servedCount = 0;
    while (!isWaitQueueEmpty(sys.waitQueue)) {
        if (!serveNextInQueueFlow(sys, recordUndo)) {
            break;
        }
        servedCount++;
    }
    return servedCount;
}

bool undoFlow(LibrarySystem &sys) {
    UndoAction act;
    if (!popUndo(sys.undoStack, act)) {
        cout << "  [!] Khong co thao tac nao de hoan tac.\n";
        return false;
    }
    if (act.type == "ADD") {
        cout << "  [UNDO] Hoan tac them sach -> Xoa [" << act.bookData.id << "]\n";
        return deleteBookFlow(sys, act.bookData.id, false);
    }
    if (act.type == "DELETE") {
        cout << "  [UNDO] Hoan tac xoa sach -> Khoi phuc [" << act.bookData.id << "]\n";
        return addBookFlow(sys, act.bookData, false);
    }
    if (act.type == "EDIT") {
        cout << "  [UNDO] Hoan tac sua sach -> Khoi phuc [" << act.bookData.id << "]\n";
        return editBookFlow(sys, act.bookData.id, act.bookData.title, act.bookData.author,
                            act.bookData.category, act.bookData.pubYear, act.bookData.quantity, false);
    }
    if (act.type == "BORROW") {
        int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, act.bookData.id);
        if (idx == -1) {
            cout << "  [!] Khong the hoan tac muon: sach [" << act.bookData.id << "] khong con ton tai.\n";
            return false;
        }
        Book* book = sys.mgr.idList.arr[idx];
        if (book->available < book->quantity) {
            book->available++;
            if (sys.totalBorrowed > 0) sys.totalBorrowed--;
            if (book->borrowCount > 0) book->borrowCount--;
            Reader* reader = findReaderById(sys.listReader, act.readerId);
            if (reader != nullptr && reader->borrowedCount > 0) {
                reader->borrowedCount--;
            }
            cout << "  [UNDO] Hoan tac muon sach [" << book->id << "] cua doc gia ["
                 << act.readerId << "] -> Con lai " << book->available << "/" << book->quantity << ".\n";
            return true;
        }
        cout << "  [!] Sach [" << book->id << "] da du so luong, khong the hoan tac muon.\n";
        return false;
    }
    if (act.type == "RETURN") {
        int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, act.bookData.id);
        if (idx == -1) {
            cout << "  [!] Khong the hoan tac tra: sach [" << act.bookData.id << "] khong con ton tai.\n";
            return false;
        }
        Book* book = sys.mgr.idList.arr[idx];
        if (!act.autoAssignedReaderId.empty()) {
            if (book->available < book->quantity) {
                book->available++;
                if (sys.totalBorrowed > 0) sys.totalBorrowed--;
                if (book->borrowCount > 0) book->borrowCount--;
            }
            Reader* waitReader = findReaderById(sys.listReader, act.autoAssignedReaderId);
            if (waitReader != nullptr && waitReader->borrowedCount > 0) {
                waitReader->borrowedCount--;
            }
            enqueueWaitFront(sys.waitQueue, act.autoAssignedReaderId, book->id);
            cout << "  [UNDO] Da dua doc gia [" << act.autoAssignedReaderId << "] tro lai dau hang doi.\n";
        }
        if (book->available > 0) {
            book->available--;
            sys.totalBorrowed++;
            if (!act.readerId.empty()) {
                Reader* retReader = findReaderById(sys.listReader, act.readerId);
                if (retReader != nullptr) retReader->borrowedCount++;
            }
            cout << "  [UNDO] Hoan tac tra sach [" << book->id << "] -> Con lai "
                 << book->available << "/" << book->quantity << ".\n";
            return true;
        }
        return false;
    }
    if (act.type == "SERVE_QUEUE") {
        int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, act.bookData.id);
        if (idx == -1) return false;
        Book* book = sys.mgr.idList.arr[idx];
        if (book->available < book->quantity) {
            book->available++;
            if (sys.totalBorrowed > 0) sys.totalBorrowed--;
            if (book->borrowCount > 0) book->borrowCount--;
            Reader* reader = findReaderById(sys.listReader, act.readerId);
            if (reader != nullptr && reader->borrowedCount > 0) {
                reader->borrowedCount--;
            }
            enqueueWaitFront(sys.waitQueue, act.readerId, book->id);
            cout << "  [UNDO] Hoan tac phuc vu hang doi -> Dua [" << act.readerId
                 << "] tro lai dau hang doi cho sach [" << book->id << "].\n";
            return true;
        }
        return false;
    }
    return false;
}

// --- Doc / Ghi File toi uu O(N log N) ---

void docFileSach(LibrarySystem &sys, const string &tenFile) {
    ifstream file(tenFile);
    if (!file.is_open()) return;
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trimStr(line).empty()) continue;

        string parts[10];
        int count = splitLineByPipe(line, parts, 10);

        Book b;
        try {
            if (count == 8) {
                b.id = sanitizeField(parts[0]);
                b.title = sanitizeField(parts[1]);
                b.author = sanitizeField(parts[2]);
                b.category = sanitizeField(parts[3]);
                b.pubYear = stoi(parts[4]);
                b.quantity = stoi(parts[5]);
                b.available = stoi(parts[6]);
                b.borrowCount = stoi(parts[7]);
            } else if (count == 6) {
                b.id = sanitizeField(parts[0]);
                b.title = sanitizeField(parts[1]);
                b.author = "Chua cap nhat";
                b.category = sanitizeField(parts[2]);
                b.pubYear = 2023;
                b.quantity = stoi(parts[3]);
                b.available = stoi(parts[4]);
                b.borrowCount = stoi(parts[5]);
            } else {
                continue;
            }
        } catch (...) {
            continue;
        }

        if (b.id.empty() || b.title.empty()) continue;
        if (b.pubYear <= 0 || b.quantity < 0 || b.available < 0 || b.borrowCount < 0) continue;
        if (b.available > b.quantity) b.available = b.quantity;

        addBookBack(sys.listBook, b);
    }
    file.close();
    deduplicateListBook(sys.listBook);
}

void luuFileSach(const LibrarySystem &sys, const string &tenFile) {
    ofstream file(tenFile);
    if (!file.is_open()) {
        cout << "  [!] Khong the mo file '" << tenFile << "' de luu.\n";
        return;
    }
    for (Node* p = sys.listBook.head; p != nullptr; p = p->next) {
        file << sanitizeField(p->data.id) << "|"
             << sanitizeField(p->data.title) << "|"
             << sanitizeField(p->data.author) << "|"
             << sanitizeField(p->data.category) << "|"
             << p->data.pubYear << "|"
             << p->data.quantity << "|"
             << p->data.available << "|"
             << p->data.borrowCount << "\n";
    }
    file.close();
    cout << "  [OK] Da luu thanh cong " << sys.listBook.count << " dau sach ra file '" << tenFile << "'.\n";
}

void docFileDocGia(LibrarySystem &sys, const string &tenFile) {
    ifstream file(tenFile);
    if (!file.is_open()) return;
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trimStr(line).empty()) continue;

        string parts[8];
        int count = splitLineByPipe(line, parts, 8);
        if (count != 5) continue;

        Reader r;
        r.id = sanitizeField(parts[0]);
        r.fullName = sanitizeField(parts[1]);
        r.className = sanitizeField(parts[2]);
        r.phone = sanitizeField(parts[3]);
        try {
            r.borrowedCount = stoi(parts[4]);
        } catch (...) {
            continue;
        }
        if (r.id.empty() || r.borrowedCount < 0) continue;
        appendReaderRaw(sys.listReader, r);
    }
    file.close();
    deduplicateListReader(sys.listReader);
}

void luuFileDocGia(const LibrarySystem &sys, const string &tenFile) {
    ofstream file(tenFile);
    if (!file.is_open()) {
        cout << "  [!] Khong the mo file '" << tenFile << "' de luu.\n";
        return;
    }
    for (NodeReader* p = sys.listReader.head; p != nullptr; p = p->next) {
        file << sanitizeField(p->data.id) << "|"
             << sanitizeField(p->data.fullName) << "|"
             << sanitizeField(p->data.className) << "|"
             << sanitizeField(p->data.phone) << "|"
             << p->data.borrowedCount << "\n";
    }
    file.close();
    cout << "  [OK] Da luu thanh cong " << sys.listReader.count << " doc gia ra file '" << tenFile << "'.\n";
}

// --- Hien thi Console (Can cot an toan & Phan trang) ---

string fitColumn(const string &s, int width) {
    if (width <= 1) return "";
    int maxLen = width - 1;
    if ((int)s.size() <= maxLen) return s;
    if (maxLen <= 3) return s.substr(0, maxLen);
    return s.substr(0, maxLen - 3) + "...";
}

void inChiTietSachConsole(const Book* b) {
    if (b == nullptr) return;
    cout << "  ------------------------------------------------------------------\n";
    cout << "  Ma sach   : " << b->id << " | Ten sach: " << b->title << "\n";
    cout << "  Tac gia   : " << b->author << " | The loai: " << b->category << " | Nam XB: " << b->pubYear << "\n";
    cout << "  Ton kho   : " << b->available << "/" << b->quantity
         << " | Dang muon: " << (b->quantity - b->available)
         << " | Luot muon: " << b->borrowCount << "\n";
    cout << "  ------------------------------------------------------------------\n";
}

void inDanhSachSachConsole(Node* head) {
    if (head == nullptr) {
        cout << "\n  [!] Hien tai thu vien chua co cuon sach nao.\n";
        return;
    }
    const int PAGE_SIZE = 20;
    int tongDauSach = 0;
    for (Node* p = head; p != nullptr; p = p->next) tongDauSach++;

    cout << "\n========================================================================================================================\n";
    cout << "                                            DANH MUC SACH TRONG THU VIEN                                                \n";
    cout << "========================================================================================================================\n";
    cout << left << setw(10) << "Ma Sach"
         << setw(32) << "Ten Sach"
         << setw(20) << "Tac Gia"
         << setw(18) << "The Loai"
         << setw(8)  << "Nam XB"
         << setw(8)  << "Tong"
         << setw(10) << "Con Lai"
         << setw(14) << "Tinh Trang" << "\n";
    cout << "------------------------------------------------------------------------------------------------------------------------\n";

    int stt = 0;
    for (Node* p = head; p != nullptr; p = p->next) {
        string tinhTrang = (p->data.available > 0) ? "[Con sach]" : "[Het sach]";
        cout << left << setw(10) << fitColumn(p->data.id, 10)
             << setw(32) << fitColumn(p->data.title, 32)
             << setw(20) << fitColumn(p->data.author, 20)
             << setw(18) << fitColumn(p->data.category, 18)
             << setw(8)  << p->data.pubYear
             << setw(8)  << p->data.quantity
             << setw(10) << p->data.available
             << setw(14) << tinhTrang << "\n";
        stt++;
        if (tongDauSach > PAGE_SIZE && stt % PAGE_SIZE == 0 && stt < tongDauSach) {
            cout << "  -- Hien thi " << stt << "/" << tongDauSach
                 << " dau sach (Enter: trang tiep, q: dung) -- ";
            string cmd;
            if (!getline(cin, cmd)) break;
            if (toLowerStr(trimStr(cmd)) == "q") break;
        }
    }
    cout << "========================================================================================================================\n";
    cout << "Tong cong: " << tongDauSach << " dau sach trong kho.\n";
}

void inDanhSachDocGiaConsole(NodeReader* head) {
    if (head == nullptr) {
        cout << "\n  [!] Hien tai chua co doc gia nao trong he thong.\n";
        return;
    }
    const int PAGE_SIZE = 20;
    int tong = 0;
    for (NodeReader* p = head; p != nullptr; p = p->next) tong++;

    cout << "\n========================================================================================================\n";
    cout << "                                        DANH SACH DOC GIA THU VIEN                                      \n";
    cout << "========================================================================================================\n";
    cout << left << setw(15) << "Ma Doc Gia"
         << setw(28) << "Ho va Ten"
         << setw(22) << "Lop / Khoa"
         << setw(18) << "So Dien Thoai"
         << setw(15) << "Dang Muon" << "\n";
    cout << "--------------------------------------------------------------------------------------------------------\n";

    int stt = 0;
    for (NodeReader* p = head; p != nullptr; p = p->next) {
        cout << left << setw(15) << fitColumn(p->data.id, 15)
             << setw(28) << fitColumn(p->data.fullName, 28)
             << setw(22) << fitColumn(p->data.className, 22)
             << setw(18) << fitColumn(p->data.phone, 18)
             << setw(15) << p->data.borrowedCount << "\n";
        stt++;
        if (tong > PAGE_SIZE && stt % PAGE_SIZE == 0 && stt < tong) {
            cout << "  -- Hien thi " << stt << "/" << tong
                 << " doc gia (Enter: trang tiep, q: dung) -- ";
            string cmd;
            if (!getline(cin, cmd)) break;
            if (toLowerStr(trimStr(cmd)) == "q") break;
        }
    }
    cout << "========================================================================================================\n";
    cout << "Tong cong: " << tong << " doc gia.\n";
}

void inKetQuaMangDong(const DynArray &da) {
    if (da.size == 0) {
        cout << "  [!] Khong tim thay cuon sach nao phu hop.\n";
        return;
    }
    const int PAGE_SIZE = 20;
    cout << "\n========================================================================================================================\n";
    cout << left << setw(10) << "Ma Sach"
         << setw(32) << "Ten Sach"
         << setw(20) << "Tac Gia"
         << setw(18) << "The Loai"
         << setw(8)  << "Nam XB"
         << setw(8)  << "Tong"
         << setw(10) << "Con Lai"
         << setw(12) << "Luot Muon" << "\n";
    cout << "------------------------------------------------------------------------------------------------------------------------\n";
    for (int i = 0; i < da.size; i++) {
        cout << left << setw(10) << fitColumn(da.arr[i]->id, 10)
             << setw(32) << fitColumn(da.arr[i]->title, 32)
             << setw(20) << fitColumn(da.arr[i]->author, 20)
             << setw(18) << fitColumn(da.arr[i]->category, 18)
             << setw(8)  << da.arr[i]->pubYear
             << setw(8)  << da.arr[i]->quantity
             << setw(10) << da.arr[i]->available
             << setw(12) << da.arr[i]->borrowCount << "\n";
        if (da.size > PAGE_SIZE && (i + 1) % PAGE_SIZE == 0 && (i + 1) < da.size) {
            cout << "  -- Hien thi " << (i + 1) << "/" << da.size
                 << " ket qua (Enter: trang tiep, q: dung) -- ";
            string cmd;
            if (!getline(cin, cmd)) break;
            if (toLowerStr(trimStr(cmd)) == "q") break;
        }
    }
    cout << "========================================================================================================================\n";
    cout << "Tong so ket qua: " << da.size << " dau sach.\n";
}

void inHangDoiChiTietConsole(const LibrarySystem &sys) {
    if (sys.waitQueue.frontNode == nullptr) {
        cout << "\n  [!] Hang doi dat cho hien dang trong.\n";
        return;
    }
    cout << "\n========================================================================================================\n";
    cout << "                                 HANG DOI DAT CHO CHI TIET (QUEUE FIFO)                                 \n";
    cout << "========================================================================================================\n";
    cout << left << setw(6)  << "STT"
         << setw(16) << "Ma Doc Gia"
         << setw(12) << "Ma Sach"
         << setw(38) << "Ten Sach"
         << setw(14) << "Ton Kho"
         << setw(18) << "Trang Thai" << "\n";
    cout << "--------------------------------------------------------------------------------------------------------\n";

    WaitNode* cur = sys.waitQueue.frontNode;
    int stt = 1;
    while (cur != nullptr) {
        int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, cur->data.bookId);
        string title = "(Khong ton tai)";
        string stock = "-";
        string status = "[Sach da xoa]";
        if (idx != -1) {
            Book* b = sys.mgr.idList.arr[idx];
            title = b->title;
            stock = to_string(b->available) + "/" + to_string(b->quantity);
            status = (b->available > 0) ? "[San sang cap]" : "[Dang cho tra]";
        }
        cout << left << setw(6)  << stt++
             << setw(16) << fitColumn(cur->data.readerId, 16)
             << setw(12) << fitColumn(cur->data.bookId, 12)
             << setw(38) << fitColumn(title, 38)
             << setw(14) << stock
             << setw(18) << status << "\n";
        cur = cur->next;
    }
    cout << "========================================================================================================\n";
    cout << "Tong cong: " << sys.waitQueue.dem << " yeu cau dang cho trong hang doi.\n";
}

int demTongSachDangMuon(Node* head) {
    int total = 0;
    for (Node* p = head; p != nullptr; p = p->next) {
        total += (p->data.quantity - p->data.available);
    }
    return total;
}
