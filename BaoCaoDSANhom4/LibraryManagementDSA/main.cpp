#include "library_system.h"
#include <chrono>
#include <iomanip>
#include <iostream>

using namespace std;

bool readIntLine(int &outVal) {
    string line;
    if (!getline(cin, line)) return false;
    string s = trimStr(line);
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        int val = stoi(s, &pos);
        if (pos != s.size()) return false;
        outVal = val;
        return true;
    } catch (...) {
        return false;
    }
}

bool readOptionalIntLine(int defaultVal, int &outVal) {
    string line;
    if (!getline(cin, line)) return false;
    string s = trimStr(line);
    if (s.empty()) {
        outVal = defaultVal;
        return true;
    }
    try {
        size_t pos = 0;
        int val = stoi(s, &pos);
        if (pos != s.size()) return false;
        outVal = val;
        return true;
    } catch (...) {
        return false;
    }
}

void hienThiMenu(int soSach, int soDocGia, int soLuongUndo, int soLuongQueue, int soDangMuon) {
    cout << "\n====================================================================\n";
    cout << "       HE THONG QUAN LY THU VIEN - DAI HOC BACH KHOA HA NOI        \n";
    cout << "====================================================================\n";
    cout << "  [1]  Xem danh muc toan bo sach trong thu vien\n";
    cout << "  [2]  Quan ly cay phan loai the loai sach (Xem / Them the loai)\n";
    cout << "  [3]  Them dau sach moi vao kho (Co ho tro Undo)\n";
    cout << "  [4]  Sua thong tin dau sach (Co ho tro Undo)\n";
    cout << "  [5]  Xoa dau sach theo ma (Co ho tro Undo)\n";
    cout << "  [6]  Cho sinh vien muon sach (Co ho tro Undo & Queue)\n";
    cout << "  [7]  Nhan tra sach tu sinh vien (Co ho tro Undo & Queue)\n";
    cout << "  [8]  Tim kiem sach (Binary Search / Goi y tien to / Tu khoa)\n";
    cout << "  [9]  Sap xep danh sach sach (QuickSort theo Ma/Ten/Nam/Luot muon)\n";
    cout << "  [10] Dang ky dat cho khi sach het (Vao hang doi Queue)\n";
    cout << "  [11] Xem hang doi dat cho (Queue FIFO)\n";
    cout << "  [12] Phuc vu sinh vien trong hang doi (1 yeu cau / Hang loat)\n";
    cout << "  [13] Hoan tac thao tac vua thuc hien (Undo bang Stack LIFO)\n";
    cout << "  [14] Xem Top K sach duoc muon nhieu nhat\n";
    cout << "  [15] Quan ly doc gia (Xem / Them / Sua / Xoa doc gia)\n";
    cout << "  [16] Luu toan bo du lieu ra file (data.txt & readers.txt)\n";
    cout << "  [0]  Thoat chuong trinh\n";
    cout << "--------------------------------------------------------------------\n";
    cout << "  [*] Trang thai: Sach (" << soSach << ") | Doc gia (" << soDocGia
         << ") | Undo (" << soLuongUndo << ") | Hang doi (" << soLuongQueue
         << ") | Dang muon (" << soDangMuon << ")\n";
    cout << "====================================================================\n";
    cout << "  >> Nhap lua chon cua ban [0-16]: ";
}

int main() {
    LibrarySystem sys;
    initSystem(sys);

    sys.catRoot = createCategory("Thu Vien");
    addCategory(sys.catRoot, "Thu Vien", "Khoa Hoc Tu Nhien");
    addCategory(sys.catRoot, "Khoa Hoc Tu Nhien", "Toan Hoc");
    addCategory(sys.catRoot, "Khoa Hoc Tu Nhien", "Vat Ly");
    addCategory(sys.catRoot, "Khoa Hoc Tu Nhien", "Hoa Hoc");
    addCategory(sys.catRoot, "Thu Vien", "Cong Nghe Thong Tin");
    addCategory(sys.catRoot, "Cong Nghe Thong Tin", "Tri Tue Nhan Tao");
    addCategory(sys.catRoot, "Cong Nghe Thong Tin", "Khoa Hoc Du Lieu");
    addCategory(sys.catRoot, "Thu Vien", "Ky Thuat");
    addCategory(sys.catRoot, "Ky Thuat", "Dien Tu Vien Thong");
    addCategory(sys.catRoot, "Ky Thuat", "Co Khi");
    addCategory(sys.catRoot, "Thu Vien", "Kinh Te");
    addCategory(sys.catRoot, "Thu Vien", "Ngoai Ngu");

    cout << "====================================================================\n";
    cout << "  KHOI DONG HE THONG QUAN LY THU VIEN (DSA PROJECT - MI3060)\n";
    cout << "====================================================================\n";
    cout << "  [*] Dang nap du lieu tu data.txt & readers.txt va dung chi muc...\n" << flush;

    chrono::high_resolution_clock::time_point tStart = chrono::high_resolution_clock::now();

    docFileSach(sys, "data.txt");
    if (sys.listBook.head == nullptr) {
        cout << "  [*] Khong tim thay data.txt, khoi tao du lieu dau sach mac dinh.\n";
        addBookBack(sys.listBook, {"IT02", "Cau truc du lieu", "Nguyen Van A", "Cong Nghe Thong Tin", 2022, 1, 1, 50});
        addBookBack(sys.listBook, {"MI01", "Giai tich 1", "Tran Van B", "Toan Hoc", 2020, 3, 3, 95});
        addBookBack(sys.listBook, {"IT01", "Ky thuat lap trinh", "Le Van C", "Cong Nghe Thong Tin", 2021, 2, 2, 70});
    }

    docFileDocGia(sys, "readers.txt");
    if (sys.listReader.head == nullptr) {
        cout << "  [*] Khong tim thay readers.txt, khoi tao du lieu doc gia mac dinh.\n";
        addReaderBack(sys.listReader, {"202518702", "Ho Van Thien", "Toan Tin 01 - K70", "0912345678", 0});
        addReaderBack(sys.listReader, {"202518756", "Dinh Minh Hieu", "Toan Tin 01 - K70", "0987654321", 0});
    }

    buildIndexes(sys);

    chrono::high_resolution_clock::time_point tEnd = chrono::high_resolution_clock::now();
    chrono::duration<double> initSec = tEnd - tStart;
    cout << "  [OK] Da nap " << sys.listBook.count << " dau sach & " << sys.listReader.count
         << " doc gia (Hash Table + 3 mang chi muc + Cay LCRS) trong "
         << fixed << setprecision(2) << initSec.count() << " giay.\n";

    int luaChon = -1;
    bool tiepTuc = true;

    while (tiepTuc) {
        hienThiMenu(sys.listBook.count, sys.listReader.count, undoStackSize(sys.undoStack),
                    waitQueueSize(sys.waitQueue), sys.totalBorrowed);

        if (!readIntLine(luaChon)) {
            if (cin.eof()) break;
            cout << "  [!] Lua chon khong hop le. Vui long nhap so nguyen tu 0 den 16.\n";
            continue;
        }

        switch (luaChon) {
            case 1:
                inDanhSachSachConsole(sys.listBook.head);
                break;

            case 2: {
                cout << "\n--- QUAN LY CAY PHAN LOAI THE LOAI SACH (LCRS TREE) ---\n";
                cout << "  [1] Xem toan bo cay phan loai (Pre-order)\n";
                cout << "  [2] Them the loai con moi\n";
                cout << "  >> Chon thao tac [1-2]: ";
                int opt = 0;
                if (!readIntLine(opt)) {
                    cout << "  [!] Thao tac khong hop le.\n";
                    break;
                }
                if (opt == 1) {
                    printCategory(sys.catRoot);
                } else if (opt == 2) {
                    string parentName, childName;
                    cout << "  Nhap ten the loai cha (vi du: Thu Vien, Khoa Hoc Tu Nhien): ";
                    getline(cin, parentName);
                    cout << "  Nhap ten the loai con moi: ";
                    getline(cin, childName);
                    if (addCategory(sys.catRoot, parentName, childName)) {
                        cout << "  [OK] Da them the loai '" << sanitizeField(childName)
                             << "' duoi '" << trimStr(parentName) << "'.\n";
                        printCategory(sys.catRoot);
                    } else {
                        cout << "  [!] Khong the them (khong tim thay the loai cha hoac the loai con da ton tai).\n";
                    }
                } else {
                    cout << "  [!] Thao tac khong hop le.\n";
                }
                break;
            }

            case 3: {
                cout << "\n--- THEM DAU SACH MOI VAO KHO ---\n";
                Book b;
                cout << "  Nhap ma sach (vi du: CS106): ";
                getline(cin, b.id);
                b.id = sanitizeField(b.id);
                if (b.id.empty()) { cout << "  [!] Ma sach khong duoc de trong.\n"; break; }

                cout << "  Nhap ten sach: ";
                getline(cin, b.title);
                b.title = sanitizeField(b.title);
                if (b.title.empty()) { cout << "  [!] Ten sach khong duoc de trong.\n"; break; }

                cout << "  Nhap tac gia: ";
                getline(cin, b.author);
                b.author = sanitizeField(b.author);
                if (b.author.empty()) b.author = "Chua ro";

                cout << "  Nhap the loai: ";
                getline(cin, b.category);
                b.category = sanitizeField(b.category);
                if (b.category.empty()) b.category = "Tham khao";

                cout << "  Nhap nam xuat ban: ";
                while (!readIntLine(b.pubYear) || b.pubYear <= 0) {
                    if (cin.eof()) break;
                    cout << "  [!] Vui long nhap nam xuat ban hop le (> 0): ";
                }
                if (cin.eof()) break;

                cout << "  Nhap tong so luong sach: ";
                while (!readIntLine(b.quantity) || b.quantity <= 0) {
                    if (cin.eof()) break;
                    cout << "  [!] Vui long nhap so luong nguyen duong (> 0): ";
                }
                if (cin.eof()) break;

                b.available = b.quantity;
                b.borrowCount = 0;

                if (addBookFlow(sys, b)) {
                    cout << "  [OK] Da them thanh cong dau sach moi.\n";
                    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, b.id);
                    if (idx != -1) inChiTietSachConsole(sys.mgr.idList.arr[idx]);
                }
                break;
            }

            case 4: {
                cout << "\n--- SUA THONG TIN DAU SACH ---\n";
                string id, newTitle, newAuthor, newCategory;
                int newPubYear = 0, newQuantity = -1;
                cout << "  Nhap ma sach can sua: ";
                getline(cin, id);

                int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, id);
                if (idx == -1) {
                    cout << "  [!] Khong tim thay ma sach '" << trimStr(id) << "'.\n";
                    break;
                }
                Book* target = sys.mgr.idList.arr[idx];
                cout << "  Thong tin hien tai:\n";
                inChiTietSachConsole(target);

                cout << "  Nhap ten moi (Enter de giu nguyen): ";
                getline(cin, newTitle);
                cout << "  Nhap tac gia moi (Enter de giu nguyen): ";
                getline(cin, newAuthor);
                cout << "  Nhap the loai moi (Enter de giu nguyen): ";
                getline(cin, newCategory);

                cout << "  Nhap nam xuat ban moi (Enter hoac 0 de giu nguyen " << target->pubYear << "): ";
                if (!readOptionalIntLine(0, newPubYear) || newPubYear < 0) {
                    cout << "  [!] Gia tri khong hop le, giu nguyen nam xuat ban cu.\n";
                    newPubYear = 0;
                }

                cout << "  Nhap tong so luong moi (Enter hoac -1 de giu nguyen " << target->quantity << "): ";
                if (!readOptionalIntLine(-1, newQuantity) || newQuantity < -1) {
                    cout << "  [!] Gia tri khong hop le, giu nguyen so luong cu.\n";
                    newQuantity = -1;
                }

                if (editBookFlow(sys, id, newTitle, newAuthor, newCategory, newPubYear, newQuantity)) {
                    cout << "  [OK] Da cap nhat thong tin sach thanh cong:\n";
                    inChiTietSachConsole(target);
                }
                break;
            }

            case 5: {
                cout << "\n--- XOA DAU SACH THEO MA ---\n";
                string id;
                cout << "  Nhap ma sach can xoa: ";
                getline(cin, id);
                if (deleteBookFlow(sys, id)) {
                    cout << "  [OK] Da xoa thanh cong dau sach '" << trimStr(id)
                         << "' (Tong so dau sach con lai: " << sys.listBook.count << ").\n";
                }
                break;
            }

            case 6: {
                cout << "\n--- CHO SINH VIEN MUON SACH ---\n";
                string readerId, bookId;
                cout << "  Nhap ma doc gia / MSSV: ";
                getline(cin, readerId);
                readerId = trimStr(readerId);
                if (readerId.empty()) { cout << "  [!] Ma doc gia khong duoc de trong.\n"; break; }
                if (findReaderById(sys.listReader, readerId) == nullptr) {
                    cout << "  [*] Doc gia [" << readerId << "] chua co trong danh ba (van cho phep giao dich).\n";
                }
                cout << "  Nhap ma sach can muon: ";
                getline(cin, bookId);
                borrowBookFlow(sys, readerId, bookId);
                break;
            }

            case 7: {
                cout << "\n--- NHAN TRA SACH TU SINH VIEN ---\n";
                string readerId, bookId;
                cout << "  Nhap ma doc gia / MSSV tra sach (Enter neu bo qua): ";
                getline(cin, readerId);
                cout << "  Nhap ma sach can tra: ";
                getline(cin, bookId);
                returnBookFlow(sys, bookId, readerId);
                break;
            }

            case 8: {
                cout << "\n--- TIM KIEM SACH ---\n";
                cout << "  [1] Tim chinh xac theo ma sach (Binary Search O(log N))\n";
                cout << "  [2] Goi y tien to theo ten sach (Prefix Search O(log N + K))\n";
                cout << "  [3] Tim theo tu khoa ten sach\n";
                cout << "  [4] Tim theo tu khoa tac gia\n";
                cout << "  >> Chon kieu tim kiem [1-4]: ";
                int opt = 0;
                if (!readIntLine(opt) || opt < 1 || opt > 4) {
                    cout << "  [!] Kieu tim kiem khong hop le.\n";
                    break;
                }

                if (opt == 1) {
                    string id;
                    cout << "  Nhap ma sach can tim: ";
                    getline(cin, id);
                    int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, id);
                    if (idx != -1) {
                        DynArray res;
                        initArray(res, 1);
                        pushArray(res, sys.mgr.idList.arr[idx]);
                        inKetQuaMangDong(res);
                        freeArray(res);
                    } else {
                        cout << "  [!] Khong tim thay sach co ma '" << trimStr(id) << "'.\n";
                    }
                } else if (opt == 2) {
                    string pre;
                    cout << "  Nhap tien to ten sach (vi du: 'giai'): ";
                    getline(cin, pre);
                    DynArray res;
                    initArray(res);
                    suggestBooks(sys.mgr.titleList, pre, res, 50);
                    inKetQuaMangDong(res);
                    freeArray(res);
                } else if (opt == 3 || opt == 4) {
                    string kw;
                    cout << (opt == 3 ? "  Nhap tu khoa ten sach: " : "  Nhap tu khoa tac gia: ");
                    getline(cin, kw);
                    DynArray res;
                    initArray(res);
                    searchKeyword(sys.mgr.viewList, kw, (opt == 3 ? 1 : 2), res, 50);
                    inKetQuaMangDong(res);
                    freeArray(res);
                }
                break;
            }

            case 9: {
                cout << "\n--- SAP XEP DANH SACH SACH (QUICKSORT) ---\n";
                cout << "  [0] Theo Ma sach (ID)\n";
                cout << "  [1] Theo Ten sach (Title)\n";
                cout << "  [2] Theo Nam xuat ban (PubYear)\n";
                cout << "  [3] Theo So luot muon (BorrowCount)\n";
                cout << "  >> Chon tieu chi [0-3]: ";
                int mode = 0, ordOpt = 1;
                if (!readIntLine(mode) || mode < 0 || mode > 3) {
                    cout << "  [!] Tieu chi khong hop le.\n";
                    break;
                }
                cout << "  Chon thu tu ([1] Tang dan, [2] Giam dan): ";
                if (!readIntLine(ordOpt) || (ordOpt != 1 && ordOpt != 2)) {
                    cout << "  [!] Thu tu khong hop le.\n";
                    break;
                }
                int order = (ordOpt == 1) ? 1 : -1;
                if (sys.mgr.viewList.size > 1) {
                    quickSort(sys.mgr.viewList, 0, sys.mgr.viewList.size - 1, mode, order);
                }
                inKetQuaMangDong(sys.mgr.viewList);
                break;
            }

            case 10: {
                cout << "\n--- DANG KY DAT CHO KHI SACH HET (QUEUE FIFO) ---\n";
                string readerId, bookId;
                cout << "  Nhap ma doc gia / MSSV: ";
                getline(cin, readerId);
                readerId = trimStr(readerId);
                if (readerId.empty()) { cout << "  [!] Ma doc gia khong duoc de trong.\n"; break; }
                cout << "  Nhap ma sach muon dat cho: ";
                getline(cin, bookId);
                int idx = binarySearchId(sys.mgr.idList, 0, sys.mgr.idList.size - 1, bookId);
                if (idx == -1) {
                    cout << "  [!] Khong tim thay sach co ma '" << trimStr(bookId) << "'.\n";
                } else {
                    Book* b = sys.mgr.idList.arr[idx];
                    int waiting = countWaitForBook(sys.waitQueue, b->id);
                    if (b->available > waiting) {
                        cout << "  [*] Sach nay van con " << b->available
                             << " cuon kha dung trong kho. Ban co the muon truc tiep o chuc nang [6].\n";
                    } else {
                        bool added = enqueueWait(sys.waitQueue, readerId, b->id);
                        int pos = getWaitPositionForBook(sys.waitQueue, readerId, b->id);
                        if (added) {
                            cout << "  [OK] Da them doc gia [" << readerId << "] vao hang doi cho sach ["
                                 << b->id << "] (vi tri #" << pos << ").\n";
                        } else {
                            cout << "  [*] Doc gia [" << readerId << "] da dang ky cho sach ["
                                 << b->id << "] o vi tri #" << pos << ".\n";
                        }
                    }
                }
                break;
            }

            case 11:
                inHangDoiChiTietConsole(sys);
                break;

            case 12: {
                cout << "\n--- PHUC VU SINH VIEN TRONG HANG DOI ---\n";
                cout << "  [1] Phuc vu 1 yeu cau du dieu kien tiep theo\n";
                cout << "  [2] Phuc vu tat ca yeu cau du dieu kien (hang loat)\n";
                cout << "  >> Chon thao tac [1-2]: ";
                int opt = 0;
                if (!readIntLine(opt)) {
                    cout << "  [!] Thao tac khong hop le.\n";
                    break;
                }
                if (opt == 1) {
                    serveNextInQueueFlow(sys);
                } else if (opt == 2) {
                    int served = serveAllAvailableInQueueFlow(sys);
                    cout << "  [OK] Tong so yeu cau da phuc vu: " << served
                         << " | Hang doi con lai: " << waitQueueSize(sys.waitQueue) << ".\n";
                } else {
                    cout << "  [!] Thao tac khong hop le.\n";
                }
                break;
            }

            case 13:
                if (undoFlow(sys)) {
                    cout << "  [*] Trang thai sau Undo: Sach (" << sys.listBook.count
                         << ") | Undo con lai (" << undoStackSize(sys.undoStack)
                         << ") | Hang doi (" << waitQueueSize(sys.waitQueue)
                         << ") | Dang muon (" << sys.totalBorrowed << ").\n";
                }
                break;

            case 14: {
                cout << "\n--- TOP K SACH DUOC MUON NHIEU NHAT ---\n";
                int k = 0;
                cout << "  Nhap so luong K can xem: ";
                if (!readIntLine(k) || k <= 0) {
                    cout << "  [!] Gia tri K khong hop le.\n";
                    break;
                }
                DynArray res;
                initArray(res);
                getTopKBorrowed(sys.mgr.viewList, k, res);
                inKetQuaMangDong(res);
                freeArray(res);
                break;
            }

            case 15: {
                cout << "\n--- QUAN LY DOC GIA (SINGLY LINKED LIST) ---\n";
                cout << "  [1] Xem danh sach toan bo doc gia\n";
                cout << "  [2] Them doc gia moi\n";
                cout << "  [3] Sua thong tin doc gia\n";
                cout << "  [4] Xoa doc gia theo ma\n";
                cout << "  >> Chon thao tac [1-4]: ";
                int opt = 0;
                if (!readIntLine(opt) || opt < 1 || opt > 4) {
                    cout << "  [!] Thao tac khong hop le.\n";
                    break;
                }

                if (opt == 1) {
                    inDanhSachDocGiaConsole(sys.listReader.head);
                } else if (opt == 2) {
                    Reader r;
                    cout << "  Nhap ma doc gia / MSSV: ";
                    getline(cin, r.id);
                    cout << "  Nhap ho va ten: ";
                    getline(cin, r.fullName);
                    cout << "  Nhap lop / khoa: ";
                    getline(cin, r.className);
                    cout << "  Nhap so dien thoai: ";
                    getline(cin, r.phone);
                    r.borrowedCount = 0;
                    if (addReaderFlow(sys, r)) {
                        cout << "  [OK] Da them thanh cong doc gia [" << sanitizeField(r.id)
                             << "] " << sanitizeField(r.fullName) << ".\n";
                    }
                } else if (opt == 3) {
                    string id, newName, newClass, newPhone;
                    cout << "  Nhap ma doc gia can sua: ";
                    getline(cin, id);
                    if (findReaderById(sys.listReader, id) == nullptr) {
                        cout << "  [!] Khong tim thay doc gia [" << trimStr(id) << "].\n";
                        break;
                    }
                    cout << "  Nhap ho ten moi (Enter de giu nguyen): ";
                    getline(cin, newName);
                    cout << "  Nhap lop / khoa moi (Enter de giu nguyen): ";
                    getline(cin, newClass);
                    cout << "  Nhap so dien thoai moi (Enter de giu nguyen): ";
                    getline(cin, newPhone);
                    if (editReaderFlow(sys, id, newName, newClass, newPhone)) {
                        cout << "  [OK] Da cap nhat thong tin doc gia thanh cong.\n";
                    }
                } else if (opt == 4) {
                    string id;
                    cout << "  Nhap ma doc gia can xoa: ";
                    getline(cin, id);
                    if (deleteReaderFlow(sys, id)) {
                        cout << "  [OK] Da xoa thanh cong doc gia [" << trimStr(id) << "].\n";
                    }
                }
                break;
            }

            case 16:
                luuFileSach(sys, "data.txt");
                luuFileDocGia(sys, "readers.txt");
                break;

            case 0:
                cout << "\n  Dang luu du lieu vao file truoc khi ket thuc...\n";
                luuFileSach(sys, "data.txt");
                luuFileDocGia(sys, "readers.txt");
                cout << "  He thong da luu du lieu va ket thuc an toan.\n\n";
                tiepTuc = false;
                break;

            default:
                cout << "  [!] Lua chon khong ton tai. Vui long nhap tu 0 den 16.\n";
                break;
        }

        if (tiepTuc) {
            cout << "\n  >> Nhan Enter de tiep tuc...";
            string enterTam;
            if (!getline(cin, enterTam)) break;
        }
    }

    freeSystem(sys);
    return 0;
}
