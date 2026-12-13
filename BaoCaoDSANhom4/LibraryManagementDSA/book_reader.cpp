#include "book_reader.h"
#include <cctype>
#include <iostream>
#include <utility>

using namespace std;

// --- Ham tien ich chuan hoa chuoi ---

string toLowerStr(string s) {
    for (size_t i = 0; i < s.size(); i++) {
        s[i] = (char)tolower((unsigned char)s[i]);
    }
    return s;
}

string trimStr(const string &s) {
    size_t start = 0;
    while (start < s.size() && isspace((unsigned char)s[start])) start++;
    size_t end = s.size();
    while (end > start && isspace((unsigned char)s[end - 1])) end--;
    return s.substr(start, end - start);
}

string sanitizeField(const string &s) {
    string res = trimStr(s);
    for (size_t i = 0; i < res.size(); i++) {
        if (res[i] == '|') res[i] = '-';
    }
    return res;
}

int splitLineByPipe(const string &line, string outParts[], int maxParts) {
    int count = 0;
    size_t start = 0;
    while (count < maxParts) {
        size_t pos = line.find('|', start);
        if (pos == string::npos) {
            outParts[count++] = line.substr(start);
            break;
        }
        outParts[count++] = line.substr(start, pos - start);
        start = pos + 1;
    }
    return count;
}

// --- Khoi tao va cap phat nut ---

void initListBook(ListBook &list) {
    list.head = nullptr;
    list.tail = nullptr;
    list.count = 0;
}

void initListReader(ListReader &list) {
    list.head = nullptr;
    list.tail = nullptr;
    list.count = 0;
    initReaderHash(list.index, 100003);
}

Node* createNodeBook(const Book &b) {
    Node* newNode = new Node;
    newNode->data = b;
    newNode->next = nullptr;
    return newNode;
}

NodeReader* createNodeReader(const Reader &r) {
    NodeReader* newNode = new NodeReader;
    newNode->data = r;
    newNode->next = nullptr;
    return newNode;
}

// --- Bang bam chi muc doc gia (Separate Chaining O(1)) ---

unsigned int hashReaderKey(const string &normKey, int bucketCount) {
    unsigned int h = 2166136261u;
    for (size_t i = 0; i < normKey.size(); i++) {
        h ^= (unsigned char)normKey[i];
        h *= 16777619u;
    }
    return (bucketCount > 0) ? (h % (unsigned int)bucketCount) : 0u;
}

void initReaderHash(ReaderHashTable &ht, int bucketCount) {
    if (ht.buckets != nullptr) freeReaderHash(ht);
    ht.bucketCount = (bucketCount > 16) ? bucketCount : 100003;
    ht.size = 0;
    ht.buckets = new ReaderHashNode*[ht.bucketCount];
    for (int i = 0; i < ht.bucketCount; i++) {
        ht.buckets[i] = nullptr;
    }
}

void insertReaderHash(ReaderHashTable &ht, Reader* r) {
    if (r == nullptr) return;
    if (ht.buckets == nullptr) initReaderHash(ht, 100003);
    string key = toLowerStr(trimStr(r->id));
    if (key.empty()) return;
    unsigned int b = hashReaderKey(key, ht.bucketCount);
    ReaderHashNode* node = new ReaderHashNode;
    node->ptr = r;
    node->next = ht.buckets[b];
    ht.buckets[b] = node;
    ht.size++;
}

Reader* findReaderHash(const ReaderHashTable &ht, const string &id) {
    if (ht.buckets == nullptr || ht.bucketCount <= 0) return nullptr;
    string key = toLowerStr(trimStr(id));
    if (key.empty()) return nullptr;
    unsigned int b = hashReaderKey(key, ht.bucketCount);
    for (ReaderHashNode* cur = ht.buckets[b]; cur != nullptr; cur = cur->next) {
        if (toLowerStr(cur->ptr->id) == key) return cur->ptr;
    }
    return nullptr;
}

void removeReaderHash(ReaderHashTable &ht, const string &id) {
    if (ht.buckets == nullptr || ht.bucketCount <= 0) return;
    string key = toLowerStr(trimStr(id));
    if (key.empty()) return;
    unsigned int b = hashReaderKey(key, ht.bucketCount);
    ReaderHashNode* prev = nullptr;
    ReaderHashNode* cur = ht.buckets[b];
    while (cur != nullptr) {
        if (toLowerStr(cur->ptr->id) == key) {
            if (prev == nullptr) ht.buckets[b] = cur->next;
            else prev->next = cur->next;
            delete cur;
            ht.size--;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

void rebuildReaderHash(ListReader &list) {
    int targetBuckets = (list.count * 2 > 100003) ? (list.count * 2 + 1) : 100003;
    initReaderHash(list.index, targetBuckets);
    for (NodeReader* p = list.head; p != nullptr; p = p->next) {
        insertReaderHash(list.index, &(p->data));
    }
}

void freeReaderHash(ReaderHashTable &ht) {
    if (ht.buckets != nullptr) {
        for (int i = 0; i < ht.bucketCount; i++) {
            ReaderHashNode* cur = ht.buckets[i];
            while (cur != nullptr) {
                ReaderHashNode* nxt = cur->next;
                delete cur;
                cur = nxt;
            }
        }
        delete[] ht.buckets;
        ht.buckets = nullptr;
    }
    ht.bucketCount = 0;
    ht.size = 0;
}

// --- Thao tac tren ListBook ---

Book* findBookInListById(const ListBook &list, const string &id) {
    string key = toLowerStr(trimStr(id));
    if (key.empty()) return nullptr;
    for (Node* cur = list.head; cur != nullptr; cur = cur->next) {
        if (toLowerStr(cur->data.id) == key) return &(cur->data);
    }
    return nullptr;
}

Book* addBookBack(ListBook &list, const Book &b) {
    Book cleanBook = b;
    cleanBook.id = sanitizeField(cleanBook.id);
    cleanBook.title = sanitizeField(cleanBook.title);
    cleanBook.author = sanitizeField(cleanBook.author);
    cleanBook.category = sanitizeField(cleanBook.category);
    Node* newNode = createNodeBook(cleanBook);
    if (list.head == nullptr) {
        list.head = list.tail = newNode;
    } else {
        list.tail->next = newNode;
        list.tail = newNode;
    }
    list.count++;
    return &(newNode->data);
}

bool removeBookById(ListBook &list, const string &id, Book &deletedBook) {
    if (list.head == nullptr) return false;
    string key = toLowerStr(trimStr(id));

    if (toLowerStr(list.head->data.id) == key) {
        Node* temp = list.head;
        deletedBook = temp->data;
        list.head = list.head->next;
        if (list.head == nullptr) list.tail = nullptr;
        delete temp;
        list.count--;
        return true;
    }

    Node* prev = list.head;
    Node* cur = list.head->next;
    while (cur != nullptr) {
        if (toLowerStr(cur->data.id) == key) {
            deletedBook = cur->data;
            prev->next = cur->next;
            if (cur == list.tail) list.tail = prev;
            delete cur;
            list.count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

bool updateBookFields(Book* book, const string &newTitle, const string &newAuthor,
                      const string &newCategory, int newPubYear, int newQuantity) {
    if (book == nullptr) return false;
    int borrowed = book->quantity - book->available;
    if (newQuantity >= 0 && newQuantity < borrowed) {
        cout << "  [!] Tong so luong moi (" << newQuantity
             << ") nho hon so sach dang muon (" << borrowed << ").\n";
        return false;
    }
    string cleanTitle = sanitizeField(newTitle);
    string cleanAuthor = sanitizeField(newAuthor);
    string cleanCat = sanitizeField(newCategory);
    if (!cleanTitle.empty()) book->title = cleanTitle;
    if (!cleanAuthor.empty()) book->author = cleanAuthor;
    if (!cleanCat.empty()) book->category = cleanCat;
    if (newPubYear > 0) book->pubYear = newPubYear;
    if (newQuantity >= 0) {
        book->quantity = newQuantity;
        book->available = newQuantity - borrowed;
    }
    return true;
}

// Loc trung ma sach trong ListBook bang QuickSort O(N log N)
struct BookDedupEntry {
    Node* node;
    string key;
    int origIdx;
};

static int compareBookDedup(const BookDedupEntry &a, const BookDedupEntry &b) {
    int cmp = a.key.compare(b.key);
    if (cmp != 0) return cmp;
    return a.origIdx - b.origIdx;
}

static void quickSortBookDedup(BookDedupEntry* arr, int left, int right) {
    if (left >= right) return;
    BookDedupEntry pivot = arr[left + (right - left) / 2];
    int i = left, j = right;
    while (i <= j) {
        while (compareBookDedup(arr[i], pivot) < 0) i++;
        while (compareBookDedup(arr[j], pivot) > 0) j--;
        if (i <= j) {
            swap(arr[i], arr[j]);
            i++;
            j--;
        }
    }
    if (left < j) quickSortBookDedup(arr, left, j);
    if (i < right) quickSortBookDedup(arr, i, right);
}

void deduplicateListBook(ListBook &list) {
    if (list.count <= 1) return;
    int n = list.count;
    BookDedupEntry* entries = new BookDedupEntry[n];
    int idx = 0;
    for (Node* p = list.head; p != nullptr; p = p->next) {
        entries[idx].node = p;
        entries[idx].key = toLowerStr(p->data.id);
        entries[idx].origIdx = idx;
        idx++;
    }
    quickSortBookDedup(entries, 0, n - 1);

    bool hasDup = false;
    for (int i = 1; i < n; i++) {
        if (entries[i].key == entries[i - 1].key) {
            entries[i].node->data.id.clear();
            hasDup = true;
        }
    }
    delete[] entries;

    if (!hasDup) return;

    Node* prev = nullptr;
    Node* cur = list.head;
    while (cur != nullptr) {
        if (cur->data.id.empty()) {
            Node* toDelete = cur;
            cur = cur->next;
            if (prev == nullptr) list.head = cur;
            else prev->next = cur;
            if (toDelete == list.tail) list.tail = prev;
            delete toDelete;
            list.count--;
        } else {
            prev = cur;
            cur = cur->next;
        }
    }
}

void freeListBook(ListBook &list) {
    Node* cur = list.head;
    while (cur != nullptr) {
        Node* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    list.head = list.tail = nullptr;
    list.count = 0;
}

// --- Thao tac tren ListReader ---

Reader* findReaderById(const ListReader &list, const string &id) {
    if (list.index.buckets != nullptr) {
        return findReaderHash(list.index, id);
    }
    string key = toLowerStr(trimStr(id));
    if (key.empty()) return nullptr;
    for (NodeReader* cur = list.head; cur != nullptr; cur = cur->next) {
        if (toLowerStr(cur->data.id) == key) return &(cur->data);
    }
    return nullptr;
}

Reader* appendReaderRaw(ListReader &list, const Reader &r) {
    Reader cleanReader = r;
    cleanReader.id = sanitizeField(cleanReader.id);
    cleanReader.fullName = sanitizeField(cleanReader.fullName);
    cleanReader.className = sanitizeField(cleanReader.className);
    cleanReader.phone = sanitizeField(cleanReader.phone);
    if (cleanReader.borrowedCount < 0) cleanReader.borrowedCount = 0;
    if (cleanReader.id.empty()) return nullptr;

    NodeReader* newNode = createNodeReader(cleanReader);
    if (list.head == nullptr) {
        list.head = list.tail = newNode;
    } else {
        list.tail->next = newNode;
        list.tail = newNode;
    }
    list.count++;
    return &(newNode->data);
}

Reader* addReaderBack(ListReader &list, const Reader &r) {
    string cleanId = sanitizeField(r.id);
    if (cleanId.empty() || findReaderById(list, cleanId) != nullptr) {
        return nullptr;
    }
    Reader* added = appendReaderRaw(list, r);
    if (added != nullptr) {
        insertReaderHash(list.index, added);
    }
    return added;
}

bool updateReaderFields(Reader* reader, const string &newName,
                        const string &newClass, const string &newPhone) {
    if (reader == nullptr) return false;
    string cleanName = sanitizeField(newName);
    string cleanClass = sanitizeField(newClass);
    string cleanPhone = sanitizeField(newPhone);
    if (!cleanName.empty()) reader->fullName = cleanName;
    if (!cleanClass.empty()) reader->className = cleanClass;
    if (!cleanPhone.empty()) reader->phone = cleanPhone;
    return true;
}

bool removeReaderById(ListReader &list, const string &id, Reader &deletedReader) {
    if (list.head == nullptr) return false;
    string key = toLowerStr(trimStr(id));

    if (toLowerStr(list.head->data.id) == key) {
        if (list.head->data.borrowedCount > 0) {
            cout << "  [!] Khong the xoa doc gia [" << id << "] vi van con "
                 << list.head->data.borrowedCount << " cuon sach chua tra.\n";
            return false;
        }
        removeReaderHash(list.index, list.head->data.id);
        NodeReader* temp = list.head;
        deletedReader = temp->data;
        list.head = list.head->next;
        if (list.head == nullptr) list.tail = nullptr;
        delete temp;
        list.count--;
        return true;
    }

    NodeReader* prev = list.head;
    NodeReader* cur = list.head->next;
    while (cur != nullptr) {
        if (toLowerStr(cur->data.id) == key) {
            if (cur->data.borrowedCount > 0) {
                cout << "  [!] Khong the xoa doc gia [" << id << "] vi van con "
                     << cur->data.borrowedCount << " cuon sach chua tra.\n";
                return false;
            }
            removeReaderHash(list.index, cur->data.id);
            deletedReader = cur->data;
            prev->next = cur->next;
            if (cur == list.tail) list.tail = prev;
            delete cur;
            list.count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

// Loc trung ma doc gia trong ListReader bang QuickSort O(R log R)
struct ReaderDedupEntry {
    NodeReader* node;
    string key;
    int origIdx;
};

static int compareReaderDedup(const ReaderDedupEntry &a, const ReaderDedupEntry &b) {
    int cmp = a.key.compare(b.key);
    if (cmp != 0) return cmp;
    return a.origIdx - b.origIdx;
}

static void quickSortReaderDedup(ReaderDedupEntry* arr, int left, int right) {
    if (left >= right) return;
    ReaderDedupEntry pivot = arr[left + (right - left) / 2];
    int i = left, j = right;
    while (i <= j) {
        while (compareReaderDedup(arr[i], pivot) < 0) i++;
        while (compareReaderDedup(arr[j], pivot) > 0) j--;
        if (i <= j) {
            swap(arr[i], arr[j]);
            i++;
            j--;
        }
    }
    if (left < j) quickSortReaderDedup(arr, left, j);
    if (i < right) quickSortReaderDedup(arr, i, right);
}

void deduplicateListReader(ListReader &list) {
    if (list.count <= 1) {
        rebuildReaderHash(list);
        return;
    }
    int n = list.count;
    ReaderDedupEntry* entries = new ReaderDedupEntry[n];
    int idx = 0;
    for (NodeReader* p = list.head; p != nullptr; p = p->next) {
        entries[idx].node = p;
        entries[idx].key = toLowerStr(p->data.id);
        entries[idx].origIdx = idx;
        idx++;
    }
    quickSortReaderDedup(entries, 0, n - 1);

    bool hasDup = false;
    for (int i = 1; i < n; i++) {
        if (entries[i].key == entries[i - 1].key) {
            entries[i].node->data.id.clear();
            hasDup = true;
        }
    }
    delete[] entries;

    if (hasDup) {
        NodeReader* prev = nullptr;
        NodeReader* cur = list.head;
        while (cur != nullptr) {
            if (cur->data.id.empty()) {
                NodeReader* toDelete = cur;
                cur = cur->next;
                if (prev == nullptr) list.head = cur;
                else prev->next = cur;
                if (toDelete == list.tail) list.tail = prev;
                delete toDelete;
                list.count--;
            } else {
                prev = cur;
                cur = cur->next;
            }
        }
    }
    rebuildReaderHash(list);
}

void freeListReader(ListReader &list) {
    freeReaderHash(list.index);
    NodeReader* cur = list.head;
    while (cur != nullptr) {
        NodeReader* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    list.head = list.tail = nullptr;
    list.count = 0;
}
