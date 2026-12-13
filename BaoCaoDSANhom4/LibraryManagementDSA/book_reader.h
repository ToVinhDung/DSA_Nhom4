#ifndef BOOK_READER_H
#define BOOK_READER_H

#include <string>

using namespace std;

// =============================================================================
// MODULE 1: MO HINH DU LIEU GOC, DANH SACH LIEN KET DON & BANG BAM DOC GIA
// - Cau truc Book, Reader, ListBook, ListReader (con tro head, tail)
// - Bang bam noi chuoi ReaderHashTable tra cuu doc gia O(1) trung binh
// - CRUD goc, chuan hoa chuoi va loc trung O(N log N)
// =============================================================================

struct Book {
    string id;          // Ma sach (duy nhat, khoa tra cuu va tie-breaker)
    string title;       // Ten sach
    string author;      // Tac gia
    string category;    // Ten the loai (dinh vi nhanh tren cay LCRS)
    int pubYear;        // Nam xuat ban
    int quantity;       // Tong so ban sach trong kho
    int available;      // So ban hien con co the muon (luon <= quantity)
    int borrowCount;    // Tong so luot da duoc muon
};

struct Node {
    Book data;
    Node* next;
};

struct Reader {
    string id;          // Ma doc gia / MSSV (duy nhat)
    string fullName;    // Ho va ten
    string className;   // Lop / Khoa vien
    string phone;       // So dien thoai lien he
    int borrowedCount;  // So cuon sach hien dang muon
};

struct NodeReader {
    Reader data;
    NodeReader* next;
};

struct ReaderHashNode {
    Reader* ptr;
    ReaderHashNode* next;
};

struct ReaderHashTable {
    ReaderHashNode** buckets = nullptr;
    int bucketCount = 0;
    int size = 0;
};

struct ListBook {
    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;
};

struct ListReader {
    NodeReader* head = nullptr;
    NodeReader* tail = nullptr;
    int count = 0;
    ReaderHashTable index;
};

// Ham tien ich chuan hoa chuoi
string toLowerStr(string s);
string trimStr(const string &s);
string sanitizeField(const string &s);
int splitLineByPipe(const string &line, string outParts[], int maxParts);

// Khoi tao va cap phat nut
void initListBook(ListBook &list);
void initListReader(ListReader &list);
Node* createNodeBook(const Book &b);
NodeReader* createNodeReader(const Reader &r);

// Bang bam chi muc doc gia O(1)
unsigned int hashReaderKey(const string &normKey, int bucketCount);
void initReaderHash(ReaderHashTable &ht, int bucketCount = 100003);
void insertReaderHash(ReaderHashTable &ht, Reader* r);
Reader* findReaderHash(const ReaderHashTable &ht, const string &id);
void removeReaderHash(ReaderHashTable &ht, const string &id);
void rebuildReaderHash(ListReader &list);
void freeReaderHash(ReaderHashTable &ht);

// Thao tac tren ListBook
Book* findBookInListById(const ListBook &list, const string &id);
Book* addBookBack(ListBook &list, const Book &b);
bool removeBookById(ListBook &list, const string &id, Book &deletedBook);
bool updateBookFields(Book* book, const string &newTitle, const string &newAuthor,
                      const string &newCategory, int newPubYear, int newQuantity);
void deduplicateListBook(ListBook &list);
void freeListBook(ListBook &list);

// Thao tac tren ListReader (tich hop Hash Table O(1))
Reader* findReaderById(const ListReader &list, const string &id);
Reader* appendReaderRaw(ListReader &list, const Reader &r);
Reader* addReaderBack(ListReader &list, const Reader &r);
bool updateReaderFields(Reader* reader, const string &newName,
                        const string &newClass, const string &newPhone);
bool removeReaderById(ListReader &list, const string &id, Reader &deletedReader);
void deduplicateListReader(ListReader &list);
void freeListReader(ListReader &list);

#endif // BOOK_READER_H
