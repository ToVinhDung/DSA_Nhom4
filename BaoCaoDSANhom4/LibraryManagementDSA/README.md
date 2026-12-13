# He Thong Quan Ly Thu Vien - Nhom 4 (Lop 174348 - MI3060)

Du an duoc cai dat thuan C++17 (khong dung `class`, khong dung `inline`, khong dung `auto`, khong dung `bits/stdc++.h` va khong dung STL container), tuong thich va toi uu cho quy mo **1.000.000 dau sach (`data.txt`) va 50.000 doc gia (`readers.txt`)**:

- `book_reader.h`, `book_reader.cpp`: Cau truc `Book`, `Reader`, danh sach lien ket don `ListBook`, `ListReader` co `head`/`tail`, **bang bam noi chuoi `ReaderHashTable` (FNV-1a, 100.003 buckets) tra cuu doc gia `O(1)`**, CRUD goc, chuan hoa chuoi va loc trung `O(N log N)`.
- `search_sort.h`, `search_sort.cpp`: Mang dong con tro `DynArray` (cap phat truoc theo kich thuoc kho), bo chi muc 3 mang `SearchManager`, `quickSort` so sanh tai cho 0 cap phat, `binarySearchId` vong lap `O(log N)`, `binarySearchTitleExact`, `binarySearchPrefix`, `suggestBooks` (gioi han `maxResults`), `searchKeyword`, `getTopKBorrowed`.
- `queue_stack.h`, `queue_stack.cpp`: Hang doi dat cho `WaitQueue` (FIFO, giu cho va chong trung) va Ngan xep hoan tac `UndoStack` (LIFO, 6 loai thao tac) cai dat thuan `struct` + ham roi.
- `category_tree.h`, `category_tree.cpp`: Cay tong quat LCRS `Category` (10 the loai chuyen mon), gan/go con tro sach, duyet Pre-order hien thi gon (toi da 5 sach mau + tong so sach moi nhanh) va giai phong Post-order.
- `library_system.h`, `library_system.cpp`, `main.cpp`: Luong nghiep vu dong bo (CRUD, Muon-Tra giu cho hang doi, Phuc vu hang doi don le/hang loat, Undo), Doc/Ghi file `O(N log N)` va giao dien Console 17 chuc nang co can cot & phan trang.
- `data.txt`: 1.000.000 dau sach (`BK0000000`..`BK0999999`, dinh dang 8 truong).
- `readers.txt`: 50.000 doc gia (gom 4 thanh vien Nhom 4 + `2025000005`..`2025050000`, dinh dang 5 truong).
- `test_benchmark.cpp`: 28 Unit Tests (6 nhom) + Benchmark truc tiep tren `data.txt` (1.000.000 sach) & `readers.txt` (50.000 doc gia).

## Huong dan bien dich va chay (MinGW-w64 / GCC)

### 1. Bien dich va chay chuong trinh chinh (doc truc tiep 1.000.000 sach & 50.000 doc gia)
```bash
g++ -std=c++17 -O2 -Wall -Wextra main.cpp book_reader.cpp search_sort.cpp queue_stack.cpp category_tree.cpp library_system.cpp -o library_app.exe
./library_app.exe
```

### 2. Bien dich va chay 28 Unit Tests & Benchmark 1.000.000 sach + 50.000 doc gia
```bash
g++ -std=c++17 -O2 -Wall -Wextra test_benchmark.cpp book_reader.cpp search_sort.cpp queue_stack.cpp category_tree.cpp library_system.cpp -o test_benchmark.exe
./test_benchmark.exe
```
