#ifndef LIBRARY_SYSTEM_H
#define LIBRARY_SYSTEM_H

#include "book_reader.h"
#include "search_sort.h"
#include "queue_stack.h"
#include "category_tree.h"

// =============================================================================
// MODULE 5: TANG LOGIC NGHIEP VU DONG BO & DOC/GHI FILE (TICH HOP HE THONG)
// =============================================================================

struct LibrarySystem {
    ListBook listBook;
    ListReader listReader;
    SearchManager mgr;
    WaitQueue waitQueue;
    UndoStack undoStack;
    Category* catRoot = nullptr;
    int totalBorrowed = 0;
};

// Khoi tao, dung chi muc va giai phong toan he thong
void initSystem(LibrarySystem &sys);
void buildIndexes(LibrarySystem &sys);
void freeSystem(LibrarySystem &sys);

// Luong CRUD Sach dong bo
bool addBookFlow(LibrarySystem &sys, const Book &b, bool recordUndo = true);
bool editBookFlow(LibrarySystem &sys, const string &id, const string &newTitle,
                  const string &newAuthor, const string &newCategory,
                  int newPubYear, int newQuantity, bool recordUndo = true);
bool deleteBookFlow(LibrarySystem &sys, const string &id, bool recordUndo = true);

// Luong CRUD Doc gia
bool addReaderFlow(LibrarySystem &sys, const Reader &r);
bool editReaderFlow(LibrarySystem &sys, const string &id, const string &newName,
                    const string &newClass, const string &newPhone);
bool deleteReaderFlow(LibrarySystem &sys, const string &id);

// Luong Muon / Tra / Phuc vu Hang doi / Hoan tac
bool borrowBookFlow(LibrarySystem &sys, const string &readerId, const string &bookId, bool recordUndo = true);
bool returnBookFlow(LibrarySystem &sys, const string &bookId, const string &readerId = "", bool recordUndo = true);
bool serveNextInQueueFlow(LibrarySystem &sys, bool recordUndo = true);
int serveAllAvailableInQueueFlow(LibrarySystem &sys, bool recordUndo = true);
bool undoFlow(LibrarySystem &sys);

// Doc / Ghi file van ban toi uu O(N log N)
void docFileSach(LibrarySystem &sys, const string &tenFile = "data.txt");
void luuFileSach(const LibrarySystem &sys, const string &tenFile = "data.txt");
void docFileDocGia(LibrarySystem &sys, const string &tenFile = "readers.txt");
void luuFileDocGia(const LibrarySystem &sys, const string &tenFile = "readers.txt");

// Hien thi Console va thong ke nhanh
string fitColumn(const string &s, int width);
void inChiTietSachConsole(const Book* b);
void inDanhSachSachConsole(Node* head);
void inDanhSachDocGiaConsole(NodeReader* head);
void inKetQuaMangDong(const DynArray &da);
void inHangDoiChiTietConsole(const LibrarySystem &sys);
int demTongSachDangMuon(Node* head);

#endif // LIBRARY_SYSTEM_H
