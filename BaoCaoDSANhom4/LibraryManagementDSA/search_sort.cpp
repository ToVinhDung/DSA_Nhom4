#include "search_sort.h"
#include <cctype>
#include <utility>

using namespace std;

// So sanh chuoi khong phan biet hoa/thuong tai cho (0 cap phat Heap, toi uu QuickSort 1M sach)
static int compareStrNoCase(const string &a, const string &b) {
    size_t n = (a.size() < b.size()) ? a.size() : b.size();
    for (size_t i = 0; i < n; i++) {
        int ca = tolower((unsigned char)a[i]);
        int cb = tolower((unsigned char)b[i]);
        if (ca != cb) return ca - cb;
    }
    if (a.size() < b.size()) return -1;
    if (a.size() > b.size()) return 1;
    return 0;
}

void initArray(DynArray &da, int c) {
    da.cap = (c > 0) ? c : 8;
    da.size = 0;
    da.arr = new Book*[da.cap];
}

void pushArray(DynArray &da, Book* x) {
    if (da.size == da.cap) {
        int newCap = (da.cap > 0) ? da.cap * 2 : 8;
        Book** t = new Book*[newCap];
        for (int i = 0; i < da.size; i++) t[i] = da.arr[i];
        delete[] da.arr;
        da.arr = t;
        da.cap = newCap;
    }
    da.arr[da.size++] = x;
}

void freeArray(DynArray &da) {
    delete[] da.arr;
    da.arr = nullptr;
    da.size = 0;
    da.cap = 0;
}

void removeAtPos(DynArray &da, int pos) {
    if (pos < 0 || pos >= da.size) return;
    for (int i = pos; i < da.size - 1; i++) da.arr[i] = da.arr[i + 1];
    da.size--;
}

int compareBooks(Book* a, Book* b, int mode, int order) {
    if (mode == 0) return compareStrNoCase(a->id, b->id) * order;
    int res = 0;
    if (mode == 1) res = compareStrNoCase(a->title, b->title);
    else if (mode == 2) res = a->pubYear - b->pubYear;
    else if (mode == 3) res = a->borrowCount - b->borrowCount;
    if (res != 0) return res * order;
    return compareStrNoCase(a->id, b->id);
}

void quickSort(DynArray &da, int left, int right, int mode, int order) {
    if (left >= right) return;
    Book* pivot = da.arr[left + (right - left) / 2];
    int i = left, j = right;
    while (i <= j) {
        while (compareBooks(da.arr[i], pivot, mode, order) < 0) i++;
        while (compareBooks(da.arr[j], pivot, mode, order) > 0) j--;
        if (i <= j) {
            swap(da.arr[i], da.arr[j]);
            i++;
            j--;
        }
    }
    if (left < j) quickSort(da, left, j, mode, order);
    if (i < right) quickSort(da, i, right, mode, order);
}

int binarySearchId(const DynArray &idList, int left, int right, const string &targetId) {
    string key = trimStr(targetId);
    int l = left;
    int r = right;
    while (l <= r) {
        int mid = l + (r - l) / 2;
        int cmp = compareStrNoCase(idList.arr[mid]->id, key);
        if (cmp == 0) return mid;
        if (cmp > 0) r = mid - 1;
        else l = mid + 1;
    }
    return -1;
}

int binarySearchTitleExact(const DynArray &titleList, Book* target) {
    int left = 0, right = titleList.size - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        int cmp = compareBooks(titleList.arr[mid], target, 1, 1);
        if (cmp == 0) return mid;
        if (cmp > 0) right = mid - 1;
        else left = mid + 1;
    }
    return -1;
}

int binarySearchPrefix(const DynArray &titleList, int left, int right,
                       const string &normPre, int bestPos) {
    if (left > right) return bestPos;
    int mid = left + (right - left) / 2;
    if (compareStrNoCase(titleList.arr[mid]->title, normPre) >= 0) {
        return binarySearchPrefix(titleList, left, mid - 1, normPre, mid);
    }
    return binarySearchPrefix(titleList, mid + 1, right, normPre, bestPos);
}

void suggestBooks(const DynArray &titleList, const string &prefix, DynArray &res, int maxResults) {
    string normPre = toLowerStr(trimStr(prefix));
    int startPos = binarySearchPrefix(titleList, 0, titleList.size - 1, normPre);
    if (startPos == -1) return;
    size_t preLen = normPre.length();
    for (int i = startPos; i < titleList.size; i++) {
        if (maxResults > 0 && res.size >= maxResults) break;
        string curTitle = toLowerStr(titleList.arr[i]->title);
        if (curTitle.size() >= preLen && curTitle.compare(0, preLen, normPre) == 0) {
            pushArray(res, titleList.arr[i]);
        } else {
            break;
        }
    }
}

void searchKeyword(const DynArray &da, const string &keyword, int field, DynArray &res, int maxResults) {
    string normKey = toLowerStr(trimStr(keyword));
    for (int i = 0; i < da.size; i++) {
        if (maxResults > 0 && res.size >= maxResults) break;
        string target = (field == 1) ? toLowerStr(da.arr[i]->title) : toLowerStr(da.arr[i]->author);
        if (target.find(normKey) != string::npos) pushArray(res, da.arr[i]);
    }
}

void getTopKBorrowed(DynArray &viewList, int k, DynArray &res) {
    if (viewList.size == 0 || k <= 0) return;
    quickSort(viewList, 0, viewList.size - 1, 3, -1);
    int limit = (k < viewList.size) ? k : viewList.size;
    for (int i = 0; i < limit; i++) pushArray(res, viewList.arr[i]);
}

void initManager(SearchManager &mgr, Node* head) {
    int total = 0;
    for (Node* p = head; p != nullptr; p = p->next) total++;
    int initCap = (total > 8) ? total : 8;

    initArray(mgr.idList, initCap);
    initArray(mgr.titleList, initCap);
    initArray(mgr.viewList, initCap);
    for (Node* p = head; p != nullptr; p = p->next) {
        Book* ptr = &(p->data);
        pushArray(mgr.idList, ptr);
        pushArray(mgr.titleList, ptr);
        pushArray(mgr.viewList, ptr);
    }
    if (mgr.idList.size > 1) {
        quickSort(mgr.idList, 0, mgr.idList.size - 1, 0, 1);
        quickSort(mgr.titleList, 0, mgr.titleList.size - 1, 1, 1);
    }
}

void freeManager(SearchManager &mgr) {
    freeArray(mgr.idList);
    freeArray(mgr.titleList);
    freeArray(mgr.viewList);
}

void insertNewBook(SearchManager &mgr, Book* newBook) {
    pushArray(mgr.viewList, newBook);

    pushArray(mgr.idList, newBook);
    int i = mgr.idList.size - 1;
    while (i > 0 && compareBooks(mgr.idList.arr[i - 1], mgr.idList.arr[i], 0, 1) > 0) {
        swap(mgr.idList.arr[i - 1], mgr.idList.arr[i]);
        i--;
    }

    pushArray(mgr.titleList, newBook);
    int j = mgr.titleList.size - 1;
    while (j > 0 && compareBooks(mgr.titleList.arr[j - 1], mgr.titleList.arr[j], 1, 1) > 0) {
        swap(mgr.titleList.arr[j - 1], mgr.titleList.arr[j]);
        j--;
    }
}

void removeBookFromManager(SearchManager &mgr, Book* target) {
    if (target == nullptr) return;

    int idPos = binarySearchId(mgr.idList, 0, mgr.idList.size - 1, target->id);
    if (idPos != -1) removeAtPos(mgr.idList, idPos);

    int titlePos = binarySearchTitleExact(mgr.titleList, target);
    if (titlePos != -1) removeAtPos(mgr.titleList, titlePos);

    for (int i = 0; i < mgr.viewList.size; i++) {
        if (mgr.viewList.arr[i] == target) {
            removeAtPos(mgr.viewList, i);
            break;
        }
    }
}

void updateBookTitle(SearchManager &mgr, Book* target, int knownPos) {
    int pos = knownPos;
    if (pos < 0 || pos >= mgr.titleList.size || mgr.titleList.arr[pos] != target) {
        pos = -1;
        for (int i = 0; i < mgr.titleList.size; i++) {
            if (mgr.titleList.arr[i] == target) {
                pos = i;
                break;
            }
        }
    }
    if (pos == -1) return;
    while (pos > 0 && compareBooks(mgr.titleList.arr[pos - 1], mgr.titleList.arr[pos], 1, 1) > 0) {
        swap(mgr.titleList.arr[pos - 1], mgr.titleList.arr[pos]);
        pos--;
    }
    while (pos < mgr.titleList.size - 1 && compareBooks(mgr.titleList.arr[pos], mgr.titleList.arr[pos + 1], 1, 1) > 0) {
        swap(mgr.titleList.arr[pos], mgr.titleList.arr[pos + 1]);
        pos++;
    }
}
