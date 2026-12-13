#include "library_system.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>

using namespace std;

typedef chrono::high_resolution_clock::time_point TimePoint;

double elapsedMs(TimePoint startTime, TimePoint endTime) {
    chrono::duration<double, milli> diff = endTime - startTime;
    return diff.count();
}

struct TestSuiteStats {
    string groupName;
    int total;
    int passed;
};

static TestSuiteStats suiteStats[10];
static int suiteCount = 0;
static int totalPassed = 0;
static int totalRun = 0;

void beginGroup(const string &name) {
    suiteStats[suiteCount].groupName = name;
    suiteStats[suiteCount].total = 0;
    suiteStats[suiteCount].passed = 0;
    suiteCount++;
}

void runTest(const string &name, bool (*fn)()) {
    totalRun++;
    suiteStats[suiteCount - 1].total++;
    streambuf* oldBuf = cout.rdbuf();
    ostringstream sink;
    cout.rdbuf(sink.rdbuf());
    bool ok = fn();
    cout.rdbuf(oldBuf);
    if (ok) {
        totalPassed++;
        suiteStats[suiteCount - 1].passed++;
        cout << "  [PASS] " << name << "\n";
    } else {
        cout << "  [FAIL] " << name << "\n";
    }
}

void setupSample(LibrarySystem &sys) {
    initSystem(sys);
    sys.catRoot = createCategory("Thu Vien");
    addCategory(sys.catRoot, "Thu Vien", "Khoa Hoc Tu Nhien");
    addCategory(sys.catRoot, "Khoa Hoc Tu Nhien", "Toan Hoc");
    addCategory(sys.catRoot, "Thu Vien", "Cong Nghe Thong Tin");
    addBookBack(sys.listBook, {"IT02", "Cau truc du lieu", "Nguyen Van A", "Cong Nghe Thong Tin", 2022, 1, 1, 50});
    addBookBack(sys.listBook, {"MI01", "Giai tich 1", "Tran Van B", "Toan Hoc", 2020, 3, 3, 95});
    addBookBack(sys.listBook, {"IT01", "Ky thuat lap trinh", "Le Van C", "Cong Nghe Thong Tin", 2021, 2, 2, 70});
    addReaderBack(sys.listReader, {"202518702", "Ho Van Thien", "Toan Tin 01 - K70", "0912345678", 0});
    addReaderBack(sys.listReader, {"202518756", "Dinh Minh Hieu", "Toan Tin 01 - K70", "0987654321", 0});
    buildIndexes(sys);
}

// === GROUP 1: BookLinkedListAndCRUDTests (5 tests) ===
bool t1_add_valid_book() {
    LibrarySystem sys; setupSample(sys);
    bool ok = addBookFlow(sys, {"CS101", "Co so du lieu", "Pham D", "Cong Nghe Thong Tin", 2023, 5, 5, 0});
    ok = ok && sys.listBook.count == 4 && sys.mgr.idList.size == 4 && sys.mgr.titleList.size == 4;
    freeSystem(sys); return ok;
}
bool t1_reject_duplicate_and_blank_id() {
    LibrarySystem sys; setupSample(sys);
    bool dup = addBookFlow(sys, {"it01", "Trung ma", "A", "Toan Hoc", 2022, 2, 2, 0});
    bool blank = addBookFlow(sys, {"   ", "Ma rong", "A", "Toan Hoc", 2022, 2, 2, 0});
    bool ok = (!dup) && (!blank) && sys.listBook.count == 3;
    freeSystem(sys); return ok;
}
bool t1_edit_book_and_sync_indexes() {
    LibrarySystem sys; setupSample(sys);
    bool ok = editBookFlow(sys, "IT02", "An toan thong tin", "Tac gia moi", "Toan Hoc", 2024, 4);
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "IT02");
    Book* b = sys.mgr.idList.arr[idx];
    ok = ok && b->title == "An toan thong tin" && b->pubYear == 2024 && b->quantity == 4 && b->available == 4;
    ok = ok && binarySearchTitleExact(sys.mgr.titleList, b) == 0;
    Category* toan = findCategory(sys.catRoot, "Toan Hoc");
    ok = ok && toan != nullptr && toan->books.size == 2;
    freeSystem(sys); return ok;
}
bool t1_reject_quantity_below_borrowed() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "MI01");
    borrowBookFlow(sys, "202518756", "MI01");
    bool bad = editBookFlow(sys, "MI01", "", "", "", 0, 1);
    bool good = editBookFlow(sys, "MI01", "", "", "", 0, 5);
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "MI01");
    bool ok = (!bad) && good && sys.mgr.idList.arr[idx]->available == 3;
    freeSystem(sys); return ok;
}
bool t1_delete_book_and_block_when_borrowed() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "IT02");
    bool blocked = deleteBookFlow(sys, "IT02");
    returnBookFlow(sys, "IT02", "202518702");
    bool deleted = deleteBookFlow(sys, "IT02");
    bool ok = (!blocked) && deleted && sys.listBook.count == 2 && binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "IT02") == -1;
    freeSystem(sys); return ok;
}

// === GROUP 2: ReaderCRUDTests (4 tests) ===
bool t2_add_and_find_reader() {
    LibrarySystem sys; setupSample(sys);
    bool ok = addReaderFlow(sys, {"202518748", "To Vinh Dung", "Toan Tin 01 - K70", "0901234567", 0});
    Reader* r = findReaderById(sys.listReader, "202518748");
    ok = ok && r != nullptr && r->fullName == "To Vinh Dung" && sys.listReader.count == 3;
    freeSystem(sys); return ok;
}
bool t2_reject_duplicate_and_empty_reader() {
    LibrarySystem sys; setupSample(sys);
    bool dup = addReaderFlow(sys, {"202518702", "Trung", "MI1", "0900", 0});
    bool empty = addReaderFlow(sys, {"   ", "Rong", "MI1", "0900", 0});
    bool ok = (!dup) && (!empty) && sys.listReader.count == 2;
    freeSystem(sys); return ok;
}
bool t2_edit_reader_partial_fields() {
    LibrarySystem sys; setupSample(sys);
    bool ok = editReaderFlow(sys, "202518702", "", "Toan Tin 02 - K70", "0999888777");
    Reader* r = findReaderById(sys.listReader, "202518702");
    ok = ok && r->fullName == "Ho Van Thien" && r->className == "Toan Tin 02 - K70" && r->phone == "0999888777";
    freeSystem(sys); return ok;
}
bool t2_block_delete_reader_holding_books() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "MI01");
    bool blocked = deleteReaderFlow(sys, "202518702");
    returnBookFlow(sys, "MI01", "202518702");
    bool deleted = deleteReaderFlow(sys, "202518702");
    bool ok = (!blocked) && deleted && findReaderById(sys.listReader, "202518702") == nullptr;
    freeSystem(sys); return ok;
}

// === GROUP 3: SearchAndSortTests (5 tests) ===
bool t3_binary_search_id_case_insensitive() {
    LibrarySystem sys; setupSample(sys);
    int i1 = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "mi01");
    int i2 = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "  IT01 ");
    int i3 = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "NOPE");
    bool ok = (i1 != -1 && sys.mgr.idList.arr[i1]->id == "MI01") &&
              (i2 != -1 && sys.mgr.idList.arr[i2]->id == "IT01") && (i3 == -1);
    freeSystem(sys); return ok;
}
bool t3_prefix_search_returns_all_matches() {
    LibrarySystem sys; setupSample(sys);
    addBookFlow(sys, {"MI02", "Giai tich 2", "Tran Van B", "Toan Hoc", 2021, 2, 2, 40});
    addBookFlow(sys, {"MI03", "Giai tich 3", "Tran Van B", "Toan Hoc", 2022, 2, 2, 30});
    DynArray res; initArray(res);
    suggestBooks(sys.mgr.titleList, "GIAI", res);
    bool ok = (res.size == 3 && res.arr[0]->id == "MI01" && res.arr[1]->id == "MI02" && res.arr[2]->id == "MI03");
    freeArray(res); freeSystem(sys); return ok;
}
bool t3_keyword_search_title_and_author() {
    LibrarySystem sys; setupSample(sys);
    DynArray r1; initArray(r1);
    searchKeyword(sys.mgr.viewList, "lap trinh", 1, r1);
    DynArray r2; initArray(r2);
    searchKeyword(sys.mgr.viewList, "tran van b", 2, r2);
    bool ok = (r1.size == 1 && r1.arr[0]->id == "IT01") && (r2.size == 1 && r2.arr[0]->id == "MI01");
    freeArray(r1); freeArray(r2); freeSystem(sys); return ok;
}
bool t3_quicksort_all_modes_and_tiebreaker() {
    LibrarySystem sys; setupSample(sys);
    addBookFlow(sys, {"AA01", "Giai tich 1", "Author X", "Toan Hoc", 2020, 2, 2, 95});
    quickSort(sys.mgr.viewList, 0, sys.mgr.viewList.size - 1, 2, 1);
    bool ok = (sys.mgr.viewList.arr[0]->id == "AA01" && sys.mgr.viewList.arr[1]->id == "MI01" &&
               sys.mgr.viewList.arr[2]->id == "IT01" && sys.mgr.viewList.arr[3]->id == "IT02");
    quickSort(sys.mgr.viewList, 0, sys.mgr.viewList.size - 1, 3, -1);
    ok = ok && (sys.mgr.viewList.arr[0]->id == "AA01" && sys.mgr.viewList.arr[1]->id == "MI01");
    freeSystem(sys); return ok;
}
bool t3_top_k_borrowed_boundary() {
    LibrarySystem sys; setupSample(sys);
    DynArray r1; initArray(r1);
    getTopKBorrowed(sys.mgr.viewList, 2, r1);
    DynArray r2; initArray(r2);
    getTopKBorrowed(sys.mgr.viewList, 100, r2);
    bool ok = (r1.size == 2 && r1.arr[0]->id == "MI01" && r1.arr[1]->id == "IT01") && (r2.size == 3);
    freeArray(r1); freeArray(r2); freeSystem(sys); return ok;
}

// === GROUP 4: BorrowReturnAndQueueTests (4 tests) ===
bool t4_borrow_when_available_updates_counts() {
    LibrarySystem sys; setupSample(sys);
    bool ok = borrowBookFlow(sys, "202518702", "IT01");
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "IT01");
    Reader* r = findReaderById(sys.listReader, "202518702");
    ok = ok && sys.mgr.idList.arr[idx]->available == 1 && sys.mgr.idList.arr[idx]->borrowCount == 71 && r->borrowedCount == 1;
    freeSystem(sys); return ok;
}
bool t4_auto_enqueue_and_prevent_duplicate_wait() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "IT02");
    bool b2 = borrowBookFlow(sys, "202518756", "IT02");
    bool b3 = borrowBookFlow(sys, "202518756", "it02");
    bool ok = (!b2) && (!b3) && waitQueueSize(sys.waitQueue) == 1 && frontWait(sys.waitQueue).readerId == "202518756";
    freeSystem(sys); return ok;
}
bool t4_return_auto_assigns_fifo_for_matching_book() {
    LibrarySystem sys; setupSample(sys);
    addReaderFlow(sys, {"202518637", "Bui Duc Khiem", "Toan Tin 01 - K70", "0900000001", 0});
    borrowBookFlow(sys, "202518702", "IT02");
    borrowBookFlow(sys, "202518756", "IT02");
    borrowBookFlow(sys, "202518637", "IT02");
    returnBookFlow(sys, "IT02", "202518702");
    Reader* r1 = findReaderById(sys.listReader, "202518702");
    Reader* r2 = findReaderById(sys.listReader, "202518756");
    bool ok = (r1->borrowedCount == 0 && r2->borrowedCount == 1 && waitQueueSize(sys.waitQueue) == 1 &&
               frontWait(sys.waitQueue).readerId == "202518637");
    freeSystem(sys); return ok;
}
bool t4_serve_next_in_queue_dequeue() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "IT02");
    borrowBookFlow(sys, "202518756", "IT02");
    bool failWhenZero = serveNextInQueueFlow(sys);
    editBookFlow(sys, "IT02", "", "", "", 0, 2);
    bool served = serveNextInQueueFlow(sys);
    bool ok = (!failWhenZero) && served && isWaitQueueEmpty(sys.waitQueue);
    freeSystem(sys); return ok;
}


bool t4_borrow_respects_wait_queue_reservation() {
    LibrarySystem sys; setupSample(sys);
    addReaderFlow(sys, {"202518637", "Bui Duc Khiem", "Toan Tin 01 - K70", "0900000001", 0});
    borrowBookFlow(sys, "202518702", "IT02"); // IT02 avail: 1 -> 0
    borrowBookFlow(sys, "202518756", "IT02"); // 202518756 enters queue (#1)
    editBookFlow(sys, "IT02", "", "", "", 0, 2); // Increase stock -> avail: 1, waiting: 1

    // Walk-in reader 202518637 cannot cut in front of waiting reader
    bool cutIn = borrowBookFlow(sys, "202518637", "IT02");
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "IT02");
    bool ok = (!cutIn) && sys.mgr.idList.arr[idx]->available == 1 &&
              waitQueueSize(sys.waitQueue) == 2 &&
              getWaitPositionForBook(sys.waitQueue, "202518637", "IT02") == 2;

    // First waiting reader 202518756 can borrow directly and is removed from queue
    bool claimed = borrowBookFlow(sys, "202518756", "IT02");
    ok = ok && claimed && sys.mgr.idList.arr[idx]->available == 0 &&
         waitQueueSize(sys.waitQueue) == 1 &&
         frontWait(sys.waitQueue).readerId == "202518637";
    freeSystem(sys); return ok;
}
bool t4_serve_queue_skips_unavailable_head_and_batch() {
    LibrarySystem sys; setupSample(sys);
    addReaderFlow(sys, {"202518637", "Bui Duc Khiem", "Toan Tin 01 - K70", "0900000001", 0});
    addReaderFlow(sys, {"202518748", "To Vinh Dung", "Toan Tin 01 - K70", "0900000002", 0});
    // Exhaust IT02 (qty 1) and IT01 (qty 2)
    borrowBookFlow(sys, "202518702", "IT02");
    borrowBookFlow(sys, "202518702", "IT01");
    borrowBookFlow(sys, "202518756", "IT01");

    // Queue: head waits for IT02 (still 0), next two wait for IT01
    borrowBookFlow(sys, "202518756", "IT02");
    borrowBookFlow(sys, "202518637", "IT01");
    borrowBookFlow(sys, "202518748", "IT01");

    // Restock IT01 by 2 copies (IT02 stays 0)
    editBookFlow(sys, "IT01", "", "", "", 0, 4);

    // Batch serve should skip IT02 at head and serve both IT01 requests
    int served = serveAllAvailableInQueueFlow(sys);
    int idx1 = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "IT01");
    bool ok = (served == 2 && sys.mgr.idList.arr[idx1]->available == 0 &&
               waitQueueSize(sys.waitQueue) == 1 &&
               frontWait(sys.waitQueue).bookId == "IT02");
    freeSystem(sys); return ok;
}

// === GROUP 5: UndoStackTests (4 tests) ===
bool t5_undo_add_edit_delete_lifo() {
    LibrarySystem sys; setupSample(sys);
    addBookFlow(sys, {"PHY1", "Vat ly 1", "A", "Khoa Hoc Tu Nhien", 2021, 3, 3, 0});
    editBookFlow(sys, "PHY1", "Vat ly Dai cuong", "", "", 2022, 5);
    deleteBookFlow(sys, "PHY1");
    bool ok = (sys.listBook.count == 3);
    ok = ok && undoFlow(sys) && (sys.listBook.count == 4);
    ok = ok && undoFlow(sys);
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "PHY1");
    ok = ok && (idx != -1 && sys.mgr.idList.arr[idx]->title == "Vat ly 1" && sys.mgr.idList.arr[idx]->quantity == 3);
    ok = ok && undoFlow(sys) && (sys.listBook.count == 3);
    ok = ok && (!undoFlow(sys));
    freeSystem(sys); return ok;
}
bool t5_undo_borrow_restores_stock_and_reader() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "MI01");
    bool ok = undoFlow(sys);
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "MI01");
    Reader* r = findReaderById(sys.listReader, "202518702");
    ok = ok && sys.mgr.idList.arr[idx]->available == 3 && sys.mgr.idList.arr[idx]->borrowCount == 95 && r->borrowedCount == 0;
    freeSystem(sys); return ok;
}
bool t5_undo_return_with_auto_transfer_restores_queue_front() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "IT02");
    borrowBookFlow(sys, "202518756", "IT02");
    returnBookFlow(sys, "IT02", "202518702");
    bool ok = undoFlow(sys);
    Reader* r1 = findReaderById(sys.listReader, "202518702");
    Reader* r2 = findReaderById(sys.listReader, "202518756");
    ok = ok && r1->borrowedCount == 1 && r2->borrowedCount == 0 && waitQueueSize(sys.waitQueue) == 1 &&
         frontWait(sys.waitQueue).readerId == "202518756";
    freeSystem(sys); return ok;
}
bool t5_undo_serve_queue() {
    LibrarySystem sys; setupSample(sys);
    borrowBookFlow(sys, "202518702", "IT02");
    borrowBookFlow(sys, "202518756", "IT02");
    editBookFlow(sys, "IT02", "", "", "", 0, 2);
    serveNextInQueueFlow(sys);
    bool ok = undoFlow(sys);
    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "IT02");
    ok = ok && sys.mgr.idList.arr[idx]->available == 1 && waitQueueSize(sys.waitQueue) == 1 &&
         frontWait(sys.waitQueue).readerId == "202518756";
    freeSystem(sys); return ok;
}

// === GROUP 6: CategoryTreeAndFileIOTests (4 tests) ===
bool t6_lcrs_add_find_and_auto_branch() {
    LibrarySystem sys; setupSample(sys);
    bool a1 = addCategory(sys.catRoot, "Cong Nghe Thong Tin", "Tri Tue Nhan Tao");
    bool dup = addCategory(sys.catRoot, "Thu Vien", "Toan Hoc");
    addBookFlow(sys, {"AI01", "Hoc may co ban", "TG", "Tri Tue Nhan Tao", 2025, 2, 2, 0});
    addBookFlow(sys, {"EC01", "Kinh te vi mo", "TG", "Kinh Te", 2023, 2, 2, 0});
    Category* ai = findCategory(sys.catRoot, "Tri Tue Nhan Tao");
    Category* ec = findCategory(sys.catRoot, "Kinh Te");
    bool ok = a1 && (!dup) && ai != nullptr && ai->books.size == 1 && ec != nullptr && ec->books.size == 1;
    freeSystem(sys); return ok;
}
bool t6_save_and_load_8_fields_and_readers() {
    LibrarySystem sys1; setupSample(sys1);
    luuFileSach(sys1, "tmp_ut_books.txt");
    luuFileDocGia(sys1, "tmp_ut_readers.txt");
    freeSystem(sys1);

    LibrarySystem sys2;
    initSystem(sys2);
    sys2.catRoot = createCategory("Thu Vien");
    docFileSach(sys2, "tmp_ut_books.txt");
    docFileDocGia(sys2, "tmp_ut_readers.txt");
    buildIndexes(sys2);
    int idx = binarySearchId(sys2.mgr.idList, 0, sys2.mgr.idList.size - 1, "MI01");
    bool ok = (sys2.listBook.count == 3 && sys2.listReader.count == 2 &&
               idx != -1 && sys2.mgr.idList.arr[idx]->author == "Tran Van B" && sys2.mgr.idList.arr[idx]->pubYear == 2020);
    freeSystem(sys2);
    remove("tmp_ut_books.txt");
    remove("tmp_ut_readers.txt");
    return ok;
}
bool t6_file_io_legacy_6_fields_and_dirty_data() {
    ofstream f("tmp_ut_dirty.txt");
    f << "OLD1|Sach 6 truong|Van Hoc|4|2|15\n";
    f << "old1|Trung ma bi bo qua|Van Hoc|4|2|15\n";
    f << "BAD1|Avail > Qty|TG|Toan|2022|2|9|0\n";
    f << "BAD2|So luong am|TG|Toan|2022|-3|0|0\n";
    f << "MALFORMED_LINE\n";
    f.close();
    LibrarySystem sys;
    initSystem(sys);
    sys.catRoot = createCategory("Thu Vien");
    docFileSach(sys, "tmp_ut_dirty.txt");
    buildIndexes(sys);
    int i1 = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "OLD1");
    int i2 = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, "BAD1");
    bool ok = (sys.listBook.count == 2 && i1 != -1 && sys.mgr.idList.arr[i1]->author == "Chua cap nhat" &&
               i2 != -1 && sys.mgr.idList.arr[i2]->available == 2);
    freeSystem(sys);
    remove("tmp_ut_dirty.txt");
    return ok;
}
bool t6_pipe_character_sanitization() {
    LibrarySystem sys; setupSample(sys);
    addBookFlow(sys, {"P01", "C++ | CTDL", "Tac gia | X", "CNTT", 2025, 2, 2, 0});
    luuFileSach(sys, "tmp_ut_pipe.txt");
    freeSystem(sys);
    LibrarySystem sys2;
    initSystem(sys2);
    sys2.catRoot = createCategory("Thu Vien");
    docFileSach(sys2, "tmp_ut_pipe.txt");
    buildIndexes(sys2);
    int idx = binarySearchId(sys2.mgr.idList, 0, sys2.mgr.idList.size - 1, "P01");
    bool ok = (sys2.listBook.count == 4 && idx != -1 && sys2.mgr.idList.arr[idx]->title == "C++ - CTDL");
    freeSystem(sys2);
    remove("tmp_ut_pipe.txt");
    return ok;
}

int main() {
    TimePoint tTestStart = chrono::high_resolution_clock::now();

    beginGroup("BookLinkedListAndCRUDTests");
    cout << "[Group 1: BookLinkedListAndCRUDTests]\n";
    runTest("test_add_valid_book_syncs_all_structures", t1_add_valid_book);
    runTest("test_reject_duplicate_and_blank_book_id", t1_reject_duplicate_and_blank_id);
    runTest("test_edit_book_syncs_titleList_and_categoryTree", t1_edit_book_and_sync_indexes);
    runTest("test_reject_quantity_smaller_than_borrowed", t1_reject_quantity_below_borrowed);
    runTest("test_delete_book_blocked_while_borrowed_allowed_after_return", t1_delete_book_and_block_when_borrowed);

    beginGroup("ReaderCRUDTests");
    cout << "[Group 2: ReaderCRUDTests]\n";
    runTest("test_add_and_find_reader_in_linked_list", t2_add_and_find_reader);
    runTest("test_reject_duplicate_and_blank_reader_id", t2_reject_duplicate_and_empty_reader);
    runTest("test_edit_reader_preserves_unspecified_fields", t2_edit_reader_partial_fields);
    runTest("test_block_delete_reader_holding_unreturned_books", t2_block_delete_reader_holding_books);

    beginGroup("SearchAndSortTests");
    cout << "[Group 3: SearchAndSortTests]\n";
    runTest("test_binary_search_id_case_insensitive_and_trimmed", t3_binary_search_id_case_insensitive);
    runTest("test_prefix_search_lower_bound_returns_all_matches", t3_prefix_search_returns_all_matches);
    runTest("test_keyword_search_by_title_and_author", t3_keyword_search_title_and_author);
    runTest("test_quicksort_multi_criteria_with_id_tiebreaker", t3_quicksort_all_modes_and_tiebreaker);
    runTest("test_top_k_borrowed_handles_normal_and_overflow_k", t3_top_k_borrowed_boundary);

    beginGroup("BorrowReturnAndQueueTests");
    cout << "[Group 4: BorrowReturnAndQueueTests]\n";
    runTest("test_borrow_available_book_updates_book_and_reader", t4_borrow_when_available_updates_counts);
    runTest("test_auto_enqueue_when_out_of_stock_and_deduplicate", t4_auto_enqueue_and_prevent_duplicate_wait);
    runTest("test_return_auto_assigns_fifo_for_same_book", t4_return_auto_assigns_fifo_for_matching_book);
    runTest("test_serve_next_in_queue_dequeue_logic", t4_serve_next_in_queue_dequeue);
    runTest("test_borrow_respects_wait_queue_reservation", t4_borrow_respects_wait_queue_reservation);
    runTest("test_serve_queue_skips_unavailable_head_and_batch", t4_serve_queue_skips_unavailable_head_and_batch);

    beginGroup("UndoStackTests");
    cout << "[Group 5: UndoStackTests]\n";
    runTest("test_undo_add_edit_delete_in_lifo_order", t5_undo_add_edit_delete_lifo);
    runTest("test_undo_borrow_restores_available_and_reader_count", t5_undo_borrow_restores_stock_and_reader);
    runTest("test_undo_return_with_auto_transfer_restores_queue_front", t5_undo_return_with_auto_transfer_restores_queue_front);
    runTest("test_undo_serve_queue_returns_reader_to_front", t5_undo_serve_queue);

    beginGroup("CategoryTreeAndFileIOTests");
    cout << "[Group 6: CategoryTreeAndFileIOTests]\n";
    runTest("test_lcrs_tree_add_find_and_auto_branch_creation", t6_lcrs_add_find_and_auto_branch);
    runTest("test_save_and_load_8_field_books_and_5_field_readers", t6_save_and_load_8_fields_and_readers);
    runTest("test_file_io_legacy_6_field_and_dirty_record_filtering", t6_file_io_legacy_6_fields_and_dirty_data);
    runTest("test_pipe_character_sanitization_prevents_corruption", t6_pipe_character_sanitization);

    TimePoint tTestEnd = chrono::high_resolution_clock::now();
    double testMs = elapsedMs(tTestStart, tTestEnd);

    cout << "\n=== TEST SUITE SUMMARY ===\n";
    for (int i = 0; i < suiteCount; i++) {
        cout << left << setw(30) << suiteStats[i].groupName << ": "
             << suiteStats[i].passed << "/" << suiteStats[i].total << " PASS\n";
    }
    cout << "TOTAL: " << totalPassed << "/" << totalRun << " PASS in " << fixed << setprecision(3) << testMs << " ms\n";

    // === LARGE-SCALE BENCHMARK: N = 1,000,000 BOOKS, R = 50,000 READERS ===
    const int N_BOOKS = 1000000;
    const int N_READERS = 50000;
    const unsigned int SEED = 20260520;
    mt19937 rng(SEED);

    const string catNames[10] = {
        "Toan Hoc", "Vat Ly", "Hoa Hoc", "Cong Nghe Thong Tin", "Tri Tue Nhan Tao",
        "Khoa Hoc Du Lieu", "Dien Tu Vien Thong", "Co Khi", "Kinh Te", "Ngoai Ngu"
    };
    const string titlePrefixes[10] = {
        "Giai tich", "Dai so", "Cau truc du lieu", "Lap trinh C++", "Hoc may",
        "Co so du lieu", "Mang may tinh", "He dieu hanh", "Kinh te vi mo", "Vat ly dai cuong"
    };

    string benchBookFile = "data.txt";
    string benchReaderFile = "readers.txt";
    bool useGeneratedTmp = false;

    // Kiem tra xem data.txt & readers.txt hien tai co dung quy mo lon khong; neu nho thi sinh file tam 1M/50k
    {
        ifstream fbChk(benchBookFile);
        ifstream frChk(benchReaderFile);
        long long lineCount = 0;
        string tmpLine;
        while (fbChk.is_open() && lineCount < 100000 && getline(fbChk, tmpLine)) lineCount++;
        if (lineCount < 100000 || !frChk.is_open()) {
            useGeneratedTmp = true;
            benchBookFile = "tmp_bench_books_1m.txt";
            benchReaderFile = "tmp_bench_readers_50k.txt";
        }
    }

    cout << "\n[Dang chay Benchmark quy mo lon: N = 1,000,000 sach, R = 50,000 doc gia...]\n" << flush;
    TimePoint tAll0 = chrono::high_resolution_clock::now();

    if (useGeneratedTmp) {
        ofstream fb(benchBookFile);
        for (int i = 0; i < N_BOOKS; i++) {
            char idBuf[16];
            int perm = (int)(((long long)i * 7919LL + 104729LL) % N_BOOKS);
            snprintf(idBuf, sizeof(idBuf), "BK%07d", perm);
            string title = titlePrefixes[i % 10] + " tap " + to_string((rng() % 5000) + 1);
            string author = "Tac gia " + to_string((rng() % 2000) + 1);
            string cat = catNames[i % 10];
            int year = 1995 + (int)(rng() % 32);
            int qty = 5 + (int)(rng() % 20);
            int avail = qty - (int)(rng() % 5);
            int borrows = (int)(rng() % 5000);
            fb << idBuf << "|" << title << "|" << author << "|" << cat << "|"
               << year << "|" << qty << "|" << avail << "|" << borrows << "\n";
        }
        fb.close();

        ofstream fr(benchReaderFile);
        for (int i = 0; i < N_READERS; i++) {
            char rid[16];
            snprintf(rid, sizeof(rid), "2025%06d", i + 1);
            fr << rid << "|Sinh vien " << (i + 1) << "|Lop K70-" << (i % 50 + 1)
               << "|09" << setw(8) << setfill('0') << (10000000 + i) << setfill(' ') << "|0\n";
        }
        fr.close();
    }

    streambuf* oldBuf = cout.rdbuf();
    ostringstream sink;

    LibrarySystem bench;
    initSystem(bench);
    bench.catRoot = createCategory("Thu Vien");
    addCategory(bench.catRoot, "Thu Vien", "Khoa Hoc Tu Nhien");
    addCategory(bench.catRoot, "Khoa Hoc Tu Nhien", "Toan Hoc");
    addCategory(bench.catRoot, "Khoa Hoc Tu Nhien", "Vat Ly");
    addCategory(bench.catRoot, "Khoa Hoc Tu Nhien", "Hoa Hoc");
    addCategory(bench.catRoot, "Thu Vien", "Cong Nghe Thong Tin");
    addCategory(bench.catRoot, "Cong Nghe Thong Tin", "Tri Tue Nhan Tao");
    addCategory(bench.catRoot, "Cong Nghe Thong Tin", "Khoa Hoc Du Lieu");
    addCategory(bench.catRoot, "Thu Vien", "Ky Thuat");
    addCategory(bench.catRoot, "Ky Thuat", "Dien Tu Vien Thong");
    addCategory(bench.catRoot, "Ky Thuat", "Co Khi");
    addCategory(bench.catRoot, "Thu Vien", "Kinh Te");
    addCategory(bench.catRoot, "Thu Vien", "Ngoai Ngu");

    // 1. Load 1,000,000 books from file + O(N log N) dedup
    TimePoint tLoadBook0 = chrono::high_resolution_clock::now();
    docFileSach(bench, benchBookFile);
    TimePoint tLoadBook1 = chrono::high_resolution_clock::now();

    // 2. Load 50,000 readers from file + O(R log R) dedup + Hash Table build
    TimePoint tLoadReader0 = chrono::high_resolution_clock::now();
    docFileDocGia(bench, benchReaderFile);
    TimePoint tLoadReader1 = chrono::high_resolution_clock::now();

    // 3. Build SearchManager (3 DynArrays + QuickSort x2)
    TimePoint tMgr0 = chrono::high_resolution_clock::now();
    initManager(bench.mgr, bench.listBook.head);
    TimePoint tMgr1 = chrono::high_resolution_clock::now();

    // 4. Build Category LCRS Tree (bulk O(N * C))
    TimePoint tCat0 = chrono::high_resolution_clock::now();
    initCategoryTreeFromList(bench.catRoot, bench.listBook.head);
    TimePoint tCat1 = chrono::high_resolution_clock::now();

    int loadedBooks = bench.listBook.count;
    int loadedReaders = bench.listReader.count;

    // 5. 100,000 Binary Searches by Book ID
    int bsHits = 0;
    TimePoint tBs0 = chrono::high_resolution_clock::now();
    for (int i = 0; i < 100000; i++) {
        char idBuf[16];
        snprintf(idBuf, sizeof(idBuf), "BK%07d", (i * 13) % loadedBooks);
        if (binarySearchId(bench.mgr.idList, 0, bench.mgr.idList.size - 1, idBuf) != -1) bsHits++;
    }
    TimePoint tBs1 = chrono::high_resolution_clock::now();

    // 6. 50,000 Hash Lookups by Reader ID O(1)
    int readerHits = 0;
    TimePoint tRd0 = chrono::high_resolution_clock::now();
    for (int i = 0; i < 50000; i++) {
        char rid[16];
        int rnum = (i % (loadedReaders - 4)) + 5;
        snprintf(rid, sizeof(rid), "2025%06d", rnum);
        if (findReaderById(bench.listReader, rid) != nullptr) readerHits++;
    }
    TimePoint tRd1 = chrono::high_resolution_clock::now();

    // 7. 1,000 Prefix Searches (suggestBooks with top-20 cap)
    int totalPreHits = 0;
    TimePoint tPre0 = chrono::high_resolution_clock::now();
    for (int i = 0; i < 1000; i++) {
        DynArray res; initArray(res, 20);
        suggestBooks(bench.mgr.titleList, "giai tich tap 1", res, 20);
        totalPreHits += res.size;
        freeArray(res);
    }
    TimePoint tPre1 = chrono::high_resolution_clock::now();

    // 8. 10 Keyword Searches (linear scan across 1M books, cap 50)
    int totalKwHits = 0;
    TimePoint tKw0 = chrono::high_resolution_clock::now();
    for (int i = 0; i < 10; i++) {
        DynArray res; initArray(res, 50);
        searchKeyword(bench.mgr.viewList, "tap 1000", 1, res, 50);
        totalKwHits += res.size;
        freeArray(res);
    }
    TimePoint tKw1 = chrono::high_resolution_clock::now();

    // 9. QuickSort 1,000,000 books by pubYear & Top-10 Borrowed
    TimePoint tSortYear0 = chrono::high_resolution_clock::now();
    quickSort(bench.mgr.viewList, 0, bench.mgr.viewList.size - 1, 2, 1);
    TimePoint tSortYear1 = chrono::high_resolution_clock::now();

    DynArray top10; initArray(top10, 10);
    TimePoint tTop0 = chrono::high_resolution_clock::now();
    getTopKBorrowed(bench.mgr.viewList, 10, top10);
    TimePoint tTop1 = chrono::high_resolution_clock::now();
    freeArray(top10);

    // 10. 10,000 Borrow + 10,000 Undo Borrow (with 50,000 readers Hash Table)
    cout.rdbuf(sink.rdbuf());
    TimePoint tBor0 = chrono::high_resolution_clock::now();
    for (int i = 0; i < 10000; i++) {
        char idBuf[16];
        char ridBuf[16];
        snprintf(idBuf, sizeof(idBuf), "BK%07d", i);
        snprintf(ridBuf, sizeof(ridBuf), "2025%06d", (i % (loadedReaders - 4)) + 5);
        borrowBookFlow(bench, ridBuf, idBuf, true);
    }
    TimePoint tBor1 = chrono::high_resolution_clock::now();

    TimePoint tUndo0 = chrono::high_resolution_clock::now();
    for (int i = 0; i < 10000; i++) {
        undoFlow(bench);
    }
    TimePoint tUndo1 = chrono::high_resolution_clock::now();

    // 11. Save 1,000,000 books + 50,000 readers
    TimePoint tSave0 = chrono::high_resolution_clock::now();
    luuFileSach(bench, "tmp_bench_books_out.txt");
    luuFileDocGia(bench, "tmp_bench_readers_out.txt");
    TimePoint tSave1 = chrono::high_resolution_clock::now();
    cout.rdbuf(oldBuf);

    // 12. Free all 1,000,000 books + 50,000 readers
    TimePoint tFree0 = chrono::high_resolution_clock::now();
    freeSystem(bench);
    TimePoint tFree1 = chrono::high_resolution_clock::now();
    TimePoint tAll1 = chrono::high_resolution_clock::now();

    cout << "\n=== LARGE-SCALE BENCHMARK (N = 1,000,000 books, R = 50,000 readers) ===\n";
    cout << fixed << setprecision(3);
    cout << "Input files                      : " << benchBookFile << " & " << benchReaderFile << "\n";
    cout << "Loaded books                     : " << loadedBooks << "\n";
    cout << "Loaded readers                   : " << loadedReaders << "\n";
    cout << "Load 1,000,000 books O(N log N)  : " << elapsedMs(tLoadBook0, tLoadBook1) << " ms\n";
    cout << "Load 50,000 readers + Hash O(R log R): " << elapsedMs(tLoadReader0, tLoadReader1) << " ms\n";
    cout << "Build SearchManager (x2 QS 1M)   : " << elapsedMs(tMgr0, tMgr1) << " ms\n";
    cout << "Build Category LCRS Tree O(N*C)  : " << elapsedMs(tCat0, tCat1) << " ms\n";
    cout << "100,000x BinarySearchId (1M)     : " << elapsedMs(tBs0, tBs1) << " ms (" << (elapsedMs(tBs0, tBs1)/100000.0) << " ms/query, hits=" << bsHits << ")\n";
    cout << "50,000x Hash FindReader O(1)     : " << elapsedMs(tRd0, tRd1) << " ms (" << (elapsedMs(tRd0, tRd1)/50000.0) << " ms/query, hits=" << readerHits << ")\n";
    cout << "1,000x PrefixSearch (top-20)     : " << elapsedMs(tPre0, tPre1) << " ms (" << (elapsedMs(tPre0, tPre1)/1000.0) << " ms/query, hits/q=" << (totalPreHits/1000) << ")\n";
    cout << "10x KeywordSearch (1M linear)    : " << elapsedMs(tKw0, tKw1) << " ms (" << (elapsedMs(tKw0, tKw1)/10.0) << " ms/query, hits/q=" << (totalKwHits/10) << ")\n";
    cout << "QuickSort 1,000,000 (pubYear)    : " << elapsedMs(tSortYear0, tSortYear1) << " ms\n";
    cout << "Top-10 Borrowed (1M QuickSort)   : " << elapsedMs(tTop0, tTop1) << " ms\n";
    cout << "10,000x BorrowFlow (BS+Hash+Undo): " << elapsedMs(tBor0, tBor1) << " ms (" << (elapsedMs(tBor0, tBor1)/10000.0) << " ms/op)\n";
    cout << "10,000x UndoFlow (BORROW)        : " << elapsedMs(tUndo0, tUndo1) << " ms (" << (elapsedMs(tUndo0, tUndo1)/10000.0) << " ms/op)\n";
    cout << "Save 1M books + 50k readers      : " << elapsedMs(tSave0, tSave1) << " ms\n";
    cout << "Free 100% Heap memory            : " << elapsedMs(tFree0, tFree1) << " ms\n";
    cout << "TOTAL END-TO-END ELAPSED TIME    : " << (elapsedMs(tAll0, tAll1) / 1000.0) << " s\n";

    if (useGeneratedTmp) {
        remove("tmp_bench_books_1m.txt");
        remove("tmp_bench_readers_50k.txt");
    }
    remove("tmp_bench_books_out.txt");
    remove("tmp_bench_readers_out.txt");

    return (totalPassed == totalRun) ? 0 : 1;
}
