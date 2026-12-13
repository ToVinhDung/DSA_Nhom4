const http = require('http');
const fs = require('fs');
const path = require('path');
const readline = require('readline');

const PORT = process.env.PORT || 3000;
const DATA_DIR = path.resolve(__dirname, '..', 'LibraryManagementDSA');
const BOOKS_FILE = path.join(DATA_DIR, 'data.txt');
const READERS_FILE = path.join(DATA_DIR, 'readers.txt');
const PUBLIC_DIR = path.join(__dirname, 'public');

const MAX_BORROW_LIMIT = 5;
const FINE_PER_DAY = 5000; // 5,000 VND / ngày trễ hạn

// =============================================================================
// 1. DSA STRUCTURES (MIRRORING C++ PROJECT - NHOM 4 MI3060)
// =============================================================================

function toLowerStr(s) {
  return (s || '').toLowerCase();
}

function trimStr(s) {
  return (s || '').trim();
}

function sanitizeField(s) {
  return trimStr(String(s || '').replace(/\|/g, '/').replace(/[\r\n]+/g, ' '));
}

// FNV-1a Hash for Reader O(1) lookup
function hashReaderKey(normKey) {
  let h = 2166136261;
  for (let i = 0; i < normKey.length; i++) {
    h ^= normKey.charCodeAt(i);
    h = Math.imul(h, 16777619) >>> 0;
  }
  return h;
}

// Shelf location deterministic helper
const SHELF_MAP = {
  'Toan Hoc': 'Kệ A1',
  'Vat Ly': 'Kệ A2',
  'Hoa Hoc': 'Kệ A3',
  'Cong Nghe Thong Tin': 'Kệ B1',
  'Tri Tue Nhan Tao': 'Kệ B2',
  'Khoa Hoc Du Lieu': 'Kệ B3',
  'Dien Tu Vien Thong': 'Kệ C1',
  'Co Khi': 'Kệ C2',
  'Kinh Te': 'Kệ D1',
  'Ngoai Ngu': 'Kệ D2',
};

function getShelfLocation(book) {
  const prefix = SHELF_MAP[book.category] || 'Kệ E1';
  let sum = 0;
  for (let i = 0; i < book.id.length; i++) sum += book.id.charCodeAt(i);
  const tier = (sum % 5) + 1;
  return `${prefix}-T${tier}`;
}

// LCRS Category Tree
function createCategoryNode(name) {
  return {
    name,
    bookCount: 0,
    sampleBooks: [],
    firstChild: null,
    nextSibling: null,
  };
}

function findCategory(root, name) {
  if (!root) return null;
  if (toLowerStr(root.name) === toLowerStr(name)) return root;
  const inChild = findCategory(root.firstChild, name);
  if (inChild) return inChild;
  return findCategory(root.nextSibling, name);
}

function addCategory(root, parentName, childName) {
  const parent = findCategory(root, parentName);
  if (!parent) return false;
  if (findCategory(root, childName)) return false;
  const node = createCategoryNode(childName);
  if (!parent.firstChild) {
    parent.firstChild = node;
  } else {
    let cur = parent.firstChild;
    while (cur.nextSibling) cur = cur.nextSibling;
    cur.nextSibling = node;
  }
  return true;
}

function serializeCategoryTree(node) {
  if (!node) return null;
  const children = [];
  let child = node.firstChild;
  while (child) {
    children.push(serializeCategoryTree(child));
    child = child.nextSibling;
  }
  let subtreeTotal = node.bookCount;
  for (const c of children) subtreeTotal += c.subtreeTotal;
  return {
    name: node.name,
    bookCount: node.bookCount,
    subtreeTotal,
    sampleBooks: node.sampleBooks.slice(0, 5),
    children,
  };
}

function listAllCategoryNames(node, out = []) {
  if (!node) return out;
  if (node.name !== 'Thu Vien') out.push(node.name);
  listAllCategoryNames(node.firstChild, out);
  listAllCategoryNames(node.nextSibling, out);
  return out;
}

// System State
const sys = {
  ready: false,
  loadTimeMs: 0,
  books: [],              // Raw array of Book objects
  bookById: new Map(),    // O(1) index helper & synchronized with idList
  idList: [],             // Sorted by id (lowercase) for Binary Search O(log N)
  titleList: [],          // Sorted by title (lowercase) for Prefix Binary Search
  readers: [],            // Raw array of Reader objects
  readerHash: new Map(),  // Simulates ReaderHashTable O(1) lookup by lowercase id
  catRoot: null,          // LCRS Category Tree
  waitQueue: [],          // FIFO Queue: { id, readerId, bookId, createdAt }
  undoStack: [],          // LIFO Stack: { id, type, bookData, readerId, autoAssignedReaderId, timestamp, summary }
  loans: [],              // Active & Historical loan tickets: { loanId, readerId, bookId, copyCode, borrowDate, dueDate, returnDate, status, finePaid }
  fines: [],              // Fine payment records: { fineId, loanId, readerId, amount, paid, paidAt, reason }
  totalBorrowed: 0,
  totalCopies: 0,
  nextLoanSeq: 1001,
  nextFineSeq: 501,
};

function initCategoryTree() {
  sys.catRoot = createCategoryNode('Thu Vien');
  addCategory(sys.catRoot, 'Thu Vien', 'Khoa Hoc Tu Nhien');
  addCategory(sys.catRoot, 'Khoa Hoc Tu Nhien', 'Toan Hoc');
  addCategory(sys.catRoot, 'Khoa Hoc Tu Nhien', 'Vat Ly');
  addCategory(sys.catRoot, 'Khoa Hoc Tu Nhien', 'Hoa Hoc');
  addCategory(sys.catRoot, 'Thu Vien', 'Cong Nghe Thong Tin');
  addCategory(sys.catRoot, 'Cong Nghe Thong Tin', 'Tri Tue Nhan Tao');
  addCategory(sys.catRoot, 'Cong Nghe Thong Tin', 'Khoa Hoc Du Lieu');
  addCategory(sys.catRoot, 'Thu Vien', 'Ky Thuat');
  addCategory(sys.catRoot, 'Ky Thuat', 'Dien Tu Vien Thong');
  addCategory(sys.catRoot, 'Ky Thuat', 'Co Khi');
  addCategory(sys.catRoot, 'Thu Vien', 'Kinh Te');
  addCategory(sys.catRoot, 'Thu Vien', 'Ngoai Ngu');
}

function attachBookToCategory(book) {
  let node = findCategory(sys.catRoot, book.category);
  if (!node) {
    addCategory(sys.catRoot, 'Thu Vien', book.category);
    node = findCategory(sys.catRoot, book.category);
  }
  if (node) {
    node.bookCount++;
    if (node.sampleBooks.length < 5) {
      node.sampleBooks.push({ id: book.id, title: book.title, author: book.author, available: book.available, quantity: book.quantity });
    }
  }
}

function detachBookFromCategory(book, catName) {
  const node = findCategory(sys.catRoot, catName || book.category);
  if (node) {
    if (node.bookCount > 0) node.bookCount--;
    node.sampleBooks = node.sampleBooks.filter((b) => b.id !== book.id);
  }
}

// Binary Search on idList O(log N)
function binarySearchId(targetId) {
  const key = toLowerStr(trimStr(targetId));
  let left = 0;
  let right = sys.idList.length - 1;
  while (left <= right) {
    const mid = (left + right) >>> 1;
    const midKey = sys.idList[mid]._idLower;
    if (midKey === key) return mid;
    if (midKey < key) left = mid + 1;
    else right = mid - 1;
  }
  return -1;
}

// Prefix Binary Search on titleList O(log N + K)
function suggestBooksByPrefix(prefix, maxResults = 20) {
  const normPre = toLowerStr(trimStr(prefix));
  if (!normPre) return [];
  let left = 0;
  let right = sys.titleList.length - 1;
  let firstPos = -1;
  while (left <= right) {
    const mid = (left + right) >>> 1;
    const t = sys.titleList[mid]._titleLower;
    if (t.startsWith(normPre)) {
      firstPos = mid;
      right = mid - 1;
    } else if (t < normPre) {
      left = mid + 1;
    } else {
      right = mid - 1;
    }
  }
  if (firstPos === -1) return [];
  const res = [];
  for (let i = firstPos; i < sys.titleList.length && res.length < maxResults; i++) {
    if (sys.titleList[i]._titleLower.startsWith(normPre)) {
      res.push(sys.titleList[i]);
    } else {
      break;
    }
  }
  return res;
}

// Insert book into sorted idList & titleList
function insertBookIntoIndexes(book) {
  book._idLower = toLowerStr(book.id);
  book._titleLower = toLowerStr(book.title);
  sys.bookById.set(book._idLower, book);

  // Binary insert idList
  let l = 0, r = sys.idList.length;
  while (l < r) {
    const m = (l + r) >>> 1;
    if (sys.idList[m]._idLower < book._idLower) l = m + 1;
    else r = m;
  }
  sys.idList.splice(l, 0, book);

  // Binary insert titleList
  l = 0; r = sys.titleList.length;
  while (l < r) {
    const m = (l + r) >>> 1;
    if (sys.titleList[m]._titleLower < book._titleLower) l = m + 1;
    else r = m;
  }
  sys.titleList.splice(l, 0, book);
}

function removeBookFromIndexes(book) {
  sys.bookById.delete(book._idLower);
  const idIdx = binarySearchId(book.id);
  if (idIdx !== -1) sys.idList.splice(idIdx, 1);

  const tIdx = sys.titleList.indexOf(book);
  if (tIdx !== -1) sys.titleList.splice(tIdx, 1);

  const rawIdx = sys.books.indexOf(book);
  if (rawIdx !== -1) sys.books.splice(rawIdx, 1);
}

// Physical copies generator for a Book Title (Đầu sách -> Bản sao vật lý)
function getBookCopies(book) {
  const activeLoans = sys.loans.filter((l) => l.bookId === book.id && l.status !== 'RETURNED');
  const borrowedCopiesMap = new Map();
  for (const loan of activeLoans) {
    borrowedCopiesMap.set(loan.copyCode, loan);
  }
  const borrowedTotal = Math.max(0, book.quantity - book.available);
  const copies = [];
  let assignedBorrowed = activeLoans.length;

  for (let i = 1; i <= book.quantity; i++) {
    const code = `${book.id}-${String(i).padStart(2, '0')}`;
    const loan = borrowedCopiesMap.get(code);
    let status = 'AVAILABLE';
    let holder = null;
    let dueDate = null;
    if (loan) {
      status = isLoanOverdue(loan) ? 'OVERDUE' : 'BORROWED';
      const rd = sys.readerHash.get(toLowerStr(loan.readerId));
      holder = rd ? `${rd.fullName} (${rd.id})` : loan.readerId;
      dueDate = loan.dueDate;
    } else if (assignedBorrowed < borrowedTotal) {
      // Historical borrowed copy from data.txt
      status = 'BORROWED';
      holder = 'Đang lưu hành (Dữ liệu kho)';
      assignedBorrowed++;
    }
    copies.push({
      copyCode: code,
      bookId: book.id,
      shelf: getShelfLocation(book),
      condition: i % 5 === 0 ? 'Khá' : 'Tốt',
      status,
      holder,
      dueDate,
    });
  }
  return copies;
}

// Date helpers
function formatDateISO(d) {
  const yyyy = d.getFullYear();
  const mm = String(d.getMonth() + 1).padStart(2, '0');
  const dd = String(d.getDate()).padStart(2, '0');
  return `${yyyy}-${mm}-${dd}`;
}

function addDays(dateStr, days) {
  const d = new Date(dateStr);
  d.setDate(d.getDate() + days);
  return formatDateISO(d);
}

function diffDays(dateA, dateB) {
  const a = new Date(dateA);
  const b = new Date(dateB);
  return Math.floor((a - b) / (1000 * 60 * 60 * 24));
}

function todayISO() {
  return formatDateISO(new Date());
}

function isLoanOverdue(loan) {
  if (loan.status === 'RETURNED') return false;
  return diffDays(todayISO(), loan.dueDate) > 0;
}

function computeLoanLateDays(loan) {
  const refDate = loan.returnDate || todayISO();
  const d = diffDays(refDate, loan.dueDate);
  return d > 0 ? d : 0;
}

function computeLoanFine(loan) {
  return computeLoanLateDays(loan) * FINE_PER_DAY;
}

function getReaderStatus(reader) {
  if (reader.locked) return 'LOCKED';
  const daysLeft = diffDays(reader.expiryDate, todayISO());
  if (daysLeft < 0) return 'EXPIRED';
  if (daysLeft <= 30) return 'EXPIRING';
  return 'ACTIVE';
}

function getReaderUnpaidFine(readerId) {
  let total = 0;
  for (const f of sys.fines) {
    if (f.readerId === readerId && !f.paid) total += f.amount;
  }
  for (const l of sys.loans) {
    if (l.readerId === readerId && l.status !== 'RETURNED' && isLoanOverdue(l)) {
      total += computeLoanFine(l);
    }
  }
  return total;
}

// =============================================================================
// 2. DATA LOADING FROM LibraryManagementDSA/data.txt & readers.txt
// =============================================================================

async function loadData() {
  const t0 = Date.now();
  initCategoryTree();

  // Load books
  if (fs.existsSync(BOOKS_FILE)) {
    const rl = readline.createInterface({
      input: fs.createReadStream(BOOKS_FILE, { encoding: 'utf8' }),
      crlfDelay: Infinity,
    });
    for await (const line of rl) {
      if (!line) continue;
      const p = line.split('|');
      if (p.length < 8) continue;
      const id = p[0].trim();
      if (!id) continue;
      const idLower = id.toLowerCase();
      if (sys.bookById.has(idLower)) continue;

      const qty = Math.max(0, parseInt(p[5], 10) || 0);
      const avail = Math.min(qty, Math.max(0, parseInt(p[6], 10) || 0));
      const bCount = Math.max(0, parseInt(p[7], 10) || 0);
      const book = {
        id,
        title: p[1].trim(),
        author: p[2].trim(),
        category: p[3].trim() || 'Cong Nghe Thong Tin',
        pubYear: parseInt(p[4], 10) || 2020,
        quantity: qty,
        available: avail,
        borrowCount: bCount,
        _idLower: idLower,
        _titleLower: p[1].trim().toLowerCase(),
      };
      sys.books.push(book);
      sys.bookById.set(idLower, book);
      sys.totalBorrowed += qty - avail;
      sys.totalCopies += qty;
      attachBookToCategory(book);
    }
  } else {
    // Fallback sample books
    const defaults = [
      { id: 'IT01', title: 'Ky thuat lap trinh C++', author: 'Le Van C', category: 'Cong Nghe Thong Tin', pubYear: 2021, quantity: 5, available: 4, borrowCount: 170 },
      { id: 'IT02', title: 'Cau truc du lieu va Giai thuat', author: 'Nguyen Van A', category: 'Cong Nghe Thong Tin', pubYear: 2022, quantity: 4, available: 2, borrowCount: 250 },
      { id: 'MI01', title: 'Giai tich 1', author: 'Tran Van B', category: 'Toan Hoc', pubYear: 2020, quantity: 6, available: 5, borrowCount: 195 },
    ];
    for (const b of defaults) {
      b._idLower = b.id.toLowerCase();
      b._titleLower = b.title.toLowerCase();
      sys.books.push(b);
      sys.bookById.set(b._idLower, b);
      sys.totalBorrowed += b.quantity - b.available;
      sys.totalCopies += b.quantity;
      attachBookToCategory(b);
    }
  }

  // Build sorted idList & titleList
  sys.idList = sys.books.slice().sort((a, b) => (a._idLower < b._idLower ? -1 : a._idLower > b._idLower ? 1 : 0));
  sys.titleList = sys.books.slice().sort((a, b) => (a._titleLower < b._titleLower ? -1 : a._titleLower > b._titleLower ? 1 : 0));

  // Load readers
  const today = todayISO();
  if (fs.existsSync(READERS_FILE)) {
    const rl = readline.createInterface({
      input: fs.createReadStream(READERS_FILE, { encoding: 'utf8' }),
      crlfDelay: Infinity,
    });
    let idx = 0;
    for await (const line of rl) {
      if (!line) continue;
      const p = line.split('|');
      if (p.length < 5) continue;
      const id = p[0].trim();
      if (!id) continue;
      const idLower = id.toLowerCase();
      if (sys.readerHash.has(idLower)) continue;

      // Deterministic card expiry & lock status for realistic demo
      let expiryDate = addDays(today, 365);
      let locked = false;
      if (idx === 5) expiryDate = addDays(today, -15); // Expired card demo
      else if (idx === 6) expiryDate = addDays(today, 12); // Expiring soon demo
      else if (idx === 7) locked = true; // Locked card demo
      else if (idx > 10 && idx % 97 === 0) expiryDate = addDays(today, -10);
      else if (idx > 10 && idx % 53 === 0) expiryDate = addDays(today, 18);

      const reader = {
        id,
        fullName: p[1].trim(),
        className: p[2].trim(),
        phone: p[3].trim(),
        borrowedCount: Math.max(0, parseInt(p[4], 10) || 0),
        expiryDate,
        locked,
        _idLower: idLower,
        _hash: hashReaderKey(idLower),
      };
      sys.readers.push(reader);
      sys.readerHash.set(idLower, reader);
      idx++;
    }
  }

  seedDemoLoansAndQueue();

  sys.loadTimeMs = Date.now() - t0;
  sys.ready = true;
  console.log(`[OK] Loaded ${sys.books.length.toLocaleString()} books & ${sys.readers.length.toLocaleString()} readers in ${sys.loadTimeMs} ms`);
}

function seedDemoLoansAndQueue() {
  if (sys.books.length < 10 || sys.readers.length < 10) return;
  const today = todayISO();

  // Pick realistic sample books & readers (including Nhom 4 members)
  const demoSeeds = [
    { readerIdx: 0, bookIdx: 0, borrowOffset: -20, dueOffset: -6, status: 'ACTIVE' },  // Overdue 6 days
    { readerIdx: 1, bookIdx: 1, borrowOffset: -18, dueOffset: -4, status: 'ACTIVE' },  // Overdue 4 days
    { readerIdx: 2, bookIdx: 2, borrowOffset: -15, dueOffset: -1, status: 'ACTIVE' },  // Overdue 1 day
    { readerIdx: 3, bookIdx: 3, borrowOffset: -12, dueOffset: 2, status: 'ACTIVE' },   // Due in 2 days (Sắp quá hạn)
    { readerIdx: 4, bookIdx: 4, borrowOffset: -11, dueOffset: 3, status: 'ACTIVE' },   // Due in 3 days
    { readerIdx: 0, bookIdx: 5, borrowOffset: -5, dueOffset: 9, status: 'ACTIVE' },    // Active normal
    { readerIdx: 1, bookIdx: 6, borrowOffset: -3, dueOffset: 11, status: 'ACTIVE' },   // Active normal
    { readerIdx: 8, bookIdx: 7, borrowOffset: -25, dueOffset: -11, status: 'ACTIVE' }, // Overdue 11 days
    { readerIdx: 9, bookIdx: 8, borrowOffset: -16, dueOffset: -2, status: 'ACTIVE' },  // Overdue 2 days
    { readerIdx: 2, bookIdx: 9, borrowOffset: -22, dueOffset: -8, returnOffset: -3, status: 'RETURNED' }, // Returned late -> Fine
  ];

  for (const s of demoSeeds) {
    const reader = sys.readers[s.readerIdx];
    const book = sys.books[s.bookIdx];
    if (!reader || !book) continue;
    const loanId = `PM${sys.nextLoanSeq++}`;
    const borrowDate = addDays(today, s.borrowOffset);
    const dueDate = addDays(today, s.dueOffset);
    const returnDate = s.returnOffset !== undefined ? addDays(today, s.returnOffset) : null;
    const copyCode = `${book.id}-01`;

    const loan = {
      loanId,
      readerId: reader.id,
      bookId: book.id,
      copyCode,
      borrowDate,
      dueDate,
      returnDate,
      status: s.status,
    };
    sys.loans.push(loan);

    if (s.status === 'ACTIVE') {
      reader.borrowedCount++;
      if (book.available > 0) {
        book.available--;
        sys.totalBorrowed++;
      }
    } else if (s.status === 'RETURNED' && returnDate) {
      const lateDays = diffDays(returnDate, dueDate);
      if (lateDays > 0) {
        sys.fines.push({
          fineId: `PP${sys.nextFineSeq++}`,
          loanId,
          readerId: reader.id,
          amount: lateDays * FINE_PER_DAY,
          paid: false,
          paidAt: null,
          reason: `Trả trễ ${lateDays} ngày (${book.id})`,
        });
      }
    }
  }

  // Seed 2 waitQueue items for FIFO demo
  const b0 = sys.books[0];
  const r4 = sys.readers[4];
  const r6 = sys.readers[6];
  if (b0 && r4 && r6) {
    sys.waitQueue.push(
      { id: 'WQ-1', readerId: r4.id, bookId: b0.id, createdAt: addDays(today, -2) },
      { id: 'WQ-2', readerId: r6.id, bookId: b0.id, createdAt: addDays(today, -1) }
    );
  }
}

// =============================================================================
// 3. BUSINESS LOGIC (BORROW, RETURN, QUEUE, UNDO, CRUD, SAVE)
// =============================================================================

function pushUndo(type, bookData, readerId = '', autoAssignedReaderId = '', summary = '') {
  sys.undoStack.push({
    id: `UNDO-${Date.now()}-${sys.undoStack.length + 1}`,
    type,
    bookData: bookData ? {
      id: bookData.id,
      title: bookData.title,
      author: bookData.author,
      category: bookData.category,
      pubYear: bookData.pubYear,
      quantity: bookData.quantity,
      available: bookData.available,
      borrowCount: bookData.borrowCount,
    } : null,
    readerId,
    autoAssignedReaderId,
    timestamp: new Date().toLocaleTimeString('vi-VN'),
    summary,
  });
}

function enqueueWait(readerId, bookId) {
  const exists = sys.waitQueue.find(
    (w) => toLowerStr(w.readerId) === toLowerStr(readerId) && toLowerStr(w.bookId) === toLowerStr(bookId)
  );
  if (exists) return { added: false, position: getWaitPosition(readerId, bookId) };
  sys.waitQueue.push({
    id: `WQ-${Date.now()}-${sys.waitQueue.length + 1}`,
    readerId,
    bookId,
    createdAt: todayISO(),
  });
  return { added: true, position: getWaitPosition(readerId, bookId) };
}

function getWaitPosition(readerId, bookId) {
  let pos = 0;
  for (const w of sys.waitQueue) {
    if (toLowerStr(w.bookId) === toLowerStr(bookId)) {
      pos++;
      if (toLowerStr(w.readerId) === toLowerStr(readerId)) return pos;
    }
  }
  return -1;
}

function countWaitForBook(bookId) {
  return sys.waitQueue.filter((w) => toLowerStr(w.bookId) === toLowerStr(bookId)).length;
}

function popFirstWaitForBook(bookId) {
  const idx = sys.waitQueue.findIndex((w) => toLowerStr(w.bookId) === toLowerStr(bookId));
  if (idx === -1) return null;
  return sys.waitQueue.splice(idx, 1)[0];
}

function borrowBooks({ readerId, items, dueDate }) {
  const cleanReaderId = trimStr(readerId);
  const reader = sys.readerHash.get(toLowerStr(cleanReaderId));
  if (!reader) return { ok: false, error: `Không tìm thấy độc giả [${cleanReaderId}].` };

  const status = getReaderStatus(reader);
  if (status === 'LOCKED') return { ok: false, error: `Thẻ độc giả [${reader.id}] đang bị KHÓA.` };
  if (status === 'EXPIRED') return { ok: false, error: `Thẻ độc giả [${reader.id}] đã HẾT HẠN (${reader.expiryDate}). Vui lòng gia hạn thẻ trước.` };

  if (!Array.isArray(items) || items.length === 0) {
    return { ok: false, error: 'Chưa chọn cuốn sách nào để mượn.' };
  }
  if (reader.borrowedCount + items.length > MAX_BORROW_LIMIT) {
    return {
      ok: false,
      error: `Vượt quá giới hạn mượn tối đa (${MAX_BORROW_LIMIT} cuốn). Hiện đang mượn ${reader.borrowedCount} cuốn.`,
    };
  }

  const finalDueDate = dueDate || addDays(todayISO(), 14);
  const createdLoans = [];
  const queued = [];

  for (const item of items) {
    // Support either bookId (e.g. BK0104729) or copyCode (e.g. BK0104729-01)
    let rawCode = trimStr(typeof item === 'string' ? item : item.code || item.bookId);
    let bookId = rawCode;
    let copyCode = null;
    if (rawCode.includes('-') && !sys.bookById.has(toLowerStr(rawCode))) {
      const parts = rawCode.split('-');
      bookId = parts.slice(0, -1).join('-');
      copyCode = rawCode;
    }

    const idx = binarySearchId(bookId);
    if (idx === -1) {
      return { ok: false, error: `Không tìm thấy mã sách [${rawCode}].` };
    }
    const book = sys.idList[idx];
    const waiting = countWaitForBook(book.id);

    // Check if copyCode already borrowed
    if (copyCode) {
      const activeCopy = sys.loans.find((l) => l.copyCode === copyCode && l.status !== 'RETURNED');
      if (activeCopy) {
        return { ok: false, error: `Bản sao [${copyCode}] hiện đang có người mượn.` };
      }
    }

    if (book.available > 0) {
      let claimedFromQueue = false;
      if (waiting > 0 && book.available <= waiting) {
        const firstWait = sys.waitQueue.find((w) => toLowerStr(w.bookId) === toLowerStr(book.id));
        if (firstWait && toLowerStr(firstWait.readerId) === toLowerStr(reader.id)) {
          popFirstWaitForBook(book.id);
          claimedFromQueue = true;
        } else {
          const qRes = enqueueWait(reader.id, book.id);
          queued.push({ bookId: book.id, title: book.title, position: qRes.position, reason: 'Số bản còn lại đang giữ cho hàng đợi FIFO' });
          continue;
        }
      }

      // Pick first available copyCode if not specified
      if (!copyCode) {
        const copies = getBookCopies(book);
        const availCopy = copies.find((c) => c.status === 'AVAILABLE');
        copyCode = availCopy ? availCopy.copyCode : `${book.id}-01`;
      }

      book.available--;
      book.borrowCount++;
      reader.borrowedCount++;
      sys.totalBorrowed++;

      const loan = {
        loanId: `PM${sys.nextLoanSeq++}`,
        readerId: reader.id,
        bookId: book.id,
        copyCode,
        borrowDate: todayISO(),
        dueDate: finalDueDate,
        returnDate: null,
        status: 'ACTIVE',
      };
      sys.loans.unshift(loan);
      createdLoans.push({ ...loan, bookTitle: book.title });

      pushUndo(
        claimedFromQueue ? 'SERVE_QUEUE' : 'BORROW',
        book,
        reader.id,
        '',
        `${reader.fullName} (${reader.id}) mượn ${book.id} (${copyCode})`
      );
    } else {
      const qRes = enqueueWait(reader.id, book.id);
      queued.push({ bookId: book.id, title: book.title, position: qRes.position, reason: 'Sách đã hết bản sao trong kho' });
    }
  }

  return {
    ok: true,
    createdLoans,
    queued,
    message:
      createdLoans.length > 0
        ? `Tạo phiếu mượn thành công ${createdLoans.length} cuốn${queued.length ? ` (${queued.length} cuốn đã đưa vào hàng đợi FIFO)` : ''}.`
        : `Đã đưa ${queued.length} cuốn vào hàng đợi đặt chỗ FIFO.`,
  };
}

function returnBook({ query, loanId, bookId, readerId }) {
  let loan = null;
  if (loanId) {
    loan = sys.loans.find((l) => l.loanId === loanId && l.status !== 'RETURNED');
  }
  const cleanQuery = trimStr(query || bookId || '');
  if (!loan && cleanQuery) {
    const qLower = toLowerStr(cleanQuery);
    loan = sys.loans.find(
      (l) =>
        l.status !== 'RETURNED' &&
        (toLowerStr(l.loanId) === qLower ||
          toLowerStr(l.copyCode) === qLower ||
          toLowerStr(l.bookId) === qLower)
    );
  }

  let targetBook = null;
  let targetReader = null;
  let fineCreated = null;

  if (loan) {
    targetBook = sys.bookById.get(toLowerStr(loan.bookId));
    targetReader = sys.readerHash.get(toLowerStr(loan.readerId));
    loan.status = 'RETURNED';
    loan.returnDate = todayISO();

    const lateDays = computeLoanLateDays(loan);
    if (lateDays > 0) {
      fineCreated = {
        fineId: `PP${sys.nextFineSeq++}`,
        loanId: loan.loanId,
        readerId: loan.readerId,
        amount: lateDays * FINE_PER_DAY,
        paid: false,
        paidAt: null,
        reason: `Trả trễ ${lateDays} ngày (${loan.copyCode})`,
      };
      sys.fines.unshift(fineCreated);
    }
  } else {
    // Direct return by bookId (mirroring C++ console returnBookFlow)
    let bId = cleanQuery;
    if (bId.includes('-') && !sys.bookById.has(toLowerStr(bId))) {
      bId = bId.split('-').slice(0, -1).join('-');
    }
    const idx = binarySearchId(bId);
    if (idx === -1) return { ok: false, error: `Không tìm thấy phiếu mượn hoặc mã sách [${cleanQuery}].` };
    targetBook = sys.idList[idx];
    if (targetBook.available >= targetBook.quantity) {
      return { ok: false, error: `Sách [${targetBook.id}] đã đủ số lượng trong kho (${targetBook.available}/${targetBook.quantity}).` };
    }
    if (readerId) targetReader = sys.readerHash.get(toLowerStr(trimStr(readerId)));
  }

  if (targetBook && targetBook.available < targetBook.quantity) {
    targetBook.available++;
    if (sys.totalBorrowed > 0) sys.totalBorrowed--;
  }
  if (targetReader && targetReader.borrowedCount > 0) {
    targetReader.borrowedCount--;
  }

  // Check FIFO WaitQueue for auto-assignment!
  let autoAssigned = null;
  if (targetBook) {
    const nextWait = popFirstWaitForBook(targetBook.id);
    if (nextWait) {
      const waitReader = sys.readerHash.get(toLowerStr(nextWait.readerId));
      if (waitReader) {
        targetBook.available--;
        targetBook.borrowCount++;
        sys.totalBorrowed++;
        waitReader.borrowedCount++;
        const newLoan = {
          loanId: `PM${sys.nextLoanSeq++}`,
          readerId: waitReader.id,
          bookId: targetBook.id,
          copyCode: loan ? loan.copyCode : `${targetBook.id}-01`,
          borrowDate: todayISO(),
          dueDate: addDays(todayISO(), 14),
          returnDate: null,
          status: 'ACTIVE',
        };
        sys.loans.unshift(newLoan);
        autoAssigned = { readerId: waitReader.id, fullName: waitReader.fullName, loanId: newLoan.loanId };
      }
    }
    pushUndo(
      'RETURN',
      targetBook,
      targetReader ? targetReader.id : '',
      autoAssigned ? autoAssigned.readerId : '',
      `Nhận trả ${targetBook.id}${autoAssigned ? ` -> tự động chuyển cho ${autoAssigned.readerId}` : ''}`
    );
  }

  return {
    ok: true,
    loan,
    book: targetBook ? serializeBook(targetBook) : null,
    fineCreated,
    autoAssigned,
    message: autoAssigned
      ? `Đã nhận trả sách và tự động chuyển giao cho độc giả xếp hàng FIFO: ${autoAssigned.fullName} (${autoAssigned.readerId}).`
      : 'Đã nhận trả sách thành công.',
  };
}

function undoLastAction() {
  if (sys.undoStack.length === 0) {
    return { ok: false, error: 'Ngăn xếp Undo đang trống.' };
  }
  const act = sys.undoStack.pop();

  if (act.type === 'ADD' && act.bookData) {
    const idx = binarySearchId(act.bookData.id);
    if (idx !== -1) {
      const book = sys.idList[idx];
      detachBookFromCategory(book, book.category);
      sys.totalCopies -= book.quantity;
      sys.totalBorrowed -= (book.quantity - book.available);
      removeBookFromIndexes(book);
    }
    return { ok: true, action: act, message: `Đã hoàn tác THÊM sách [${act.bookData.id}].` };
  }

  if (act.type === 'DELETE' && act.bookData) {
    const restored = { ...act.bookData };
    sys.books.push(restored);
    insertBookIntoIndexes(restored);
    attachBookToCategory(restored);
    sys.totalCopies += restored.quantity;
    sys.totalBorrowed += (restored.quantity - restored.available);
    return { ok: true, action: act, message: `Đã hoàn tác XÓA sách [${restored.id}].` };
  }

  if (act.type === 'EDIT' && act.bookData) {
    const idx = binarySearchId(act.bookData.id);
    if (idx !== -1) {
      const cur = sys.idList[idx];
      const oldCat = cur.category;
      const oldTitle = cur._titleLower;
      sys.totalCopies += (act.bookData.quantity - cur.quantity);
      cur.title = act.bookData.title;
      cur.author = act.bookData.author;
      cur.category = act.bookData.category;
      cur.pubYear = act.bookData.pubYear;
      cur.quantity = act.bookData.quantity;
      cur.available = act.bookData.available;
      cur._titleLower = toLowerStr(cur.title);
      if (oldTitle !== cur._titleLower) {
        sys.titleList.sort((a, b) => (a._titleLower < b._titleLower ? -1 : a._titleLower > b._titleLower ? 1 : 0));
      }
      if (toLowerStr(oldCat) !== toLowerStr(cur.category)) {
        detachBookFromCategory(cur, oldCat);
        attachBookToCategory(cur);
      }
    }
    return { ok: true, action: act, message: `Đã hoàn tác SỬA sách [${act.bookData.id}].` };
  }

  if ((act.type === 'BORROW' || act.type === 'SERVE_QUEUE') && act.bookData) {
    const idx = binarySearchId(act.bookData.id);
    if (idx !== -1) {
      const book = sys.idList[idx];
      if (book.available < book.quantity) book.available++;
      if (book.borrowCount > 0) book.borrowCount--;
      if (sys.totalBorrowed > 0) sys.totalBorrowed--;
    }
    const rd = sys.readerHash.get(toLowerStr(act.readerId));
    if (rd && rd.borrowedCount > 0) rd.borrowedCount--;
    // Remove latest active loan matching reader & book
    const loanIdx = sys.loans.findIndex(
      (l) => l.bookId === act.bookData.id && l.readerId === act.readerId && l.status === 'ACTIVE'
    );
    if (loanIdx !== -1) sys.loans.splice(loanIdx, 1);

    if (act.type === 'SERVE_QUEUE') {
      sys.waitQueue.unshift({ id: `WQ-UNDO-${Date.now()}`, readerId: act.readerId, bookId: act.bookData.id, createdAt: todayISO() });
    }
    return { ok: true, action: act, message: `Đã hoàn tác MƯỢN sách [${act.bookData.id}] của độc giả [${act.readerId}].` };
  }

  if (act.type === 'RETURN' && act.bookData) {
    const idx = binarySearchId(act.bookData.id);
    if (idx !== -1) {
      const book = sys.idList[idx];
      if (act.autoAssignedReaderId) {
        const autoRd = sys.readerHash.get(toLowerStr(act.autoAssignedReaderId));
        if (autoRd && autoRd.borrowedCount > 0) autoRd.borrowedCount--;
        if (book.borrowCount > 0) book.borrowCount--;
        sys.waitQueue.unshift({ id: `WQ-UNDO-${Date.now()}`, readerId: act.autoAssignedReaderId, bookId: book.id, createdAt: todayISO() });
      } else {
        if (book.available > 0) book.available--;
        sys.totalBorrowed++;
      }
    }
    const rd = sys.readerHash.get(toLowerStr(act.readerId));
    if (rd) rd.borrowedCount++;
    return { ok: true, action: act, message: `Đã hoàn tác TRẢ sách [${act.bookData.id}].` };
  }

  return { ok: true, action: act, message: 'Đã hoàn tác thao tác gần nhất.' };
}

// =============================================================================
// 4. SERIALIZERS
// =============================================================================

function serializeBook(b) {
  let status = 'AVAILABLE';
  if (b.available <= 0) status = 'OUT_OF_STOCK';
  else if (b.available <= Math.max(1, Math.floor(b.quantity * 0.25))) status = 'LOW_STOCK';
  return {
    id: b.id,
    title: b.title,
    author: b.author,
    category: b.category,
    pubYear: b.pubYear,
    quantity: b.quantity,
    available: b.available,
    borrowCount: b.borrowCount,
    shelf: getShelfLocation(b),
    status,
    waitCount: countWaitForBook(b.id),
  };
}

function serializeReader(r) {
  return {
    id: r.id,
    fullName: r.fullName,
    className: r.className,
    phone: r.phone,
    borrowedCount: r.borrowedCount,
    maxBorrow: MAX_BORROW_LIMIT,
    expiryDate: r.expiryDate,
    locked: r.locked,
    status: getReaderStatus(r),
    unpaidFine: getReaderUnpaidFine(r.id),
  };
}

function serializeLoan(l) {
  const book = sys.bookById.get(toLowerStr(l.bookId));
  const reader = sys.readerHash.get(toLowerStr(l.readerId));
  const lateDays = computeLoanLateDays(l);
  const fineAmount = lateDays * FINE_PER_DAY;
  const daysToDue = diffDays(l.dueDate, todayISO());
  let computedStatus = l.status;
  if (l.status !== 'RETURNED') {
    if (lateDays > 0) computedStatus = 'OVERDUE';
    else if (daysToDue <= 3) computedStatus = 'DUE_SOON';
    else computedStatus = 'ACTIVE';
  }
  return {
    ...l,
    bookTitle: book ? book.title : l.bookId,
    bookCategory: book ? book.category : '',
    readerName: reader ? reader.fullName : l.readerId,
    readerClass: reader ? reader.className : '',
    readerPhone: reader ? reader.phone : '',
    lateDays,
    fineAmount,
    daysToDue,
    computedStatus,
  };
}

// =============================================================================
// 5. HTTP SERVER & REST API
// =============================================================================

function sendJSON(res, status, data) {
  res.writeHead(status, {
    'Content-Type': 'application/json; charset=utf-8',
    'Cache-Control': 'no-store',
  });
  res.end(JSON.stringify(data));
}

function readBody(req) {
  return new Promise((resolve, reject) => {
    let data = '';
    req.on('data', (chunk) => {
      data += chunk;
      if (data.length > 1e6) reject(new Error('Body too large'));
    });
    req.on('end', () => {
      if (!data) return resolve({});
      try {
        resolve(JSON.parse(data));
      } catch (e) {
        reject(new Error('Invalid JSON'));
      }
    });
    req.on('error', reject);
  });
}

const MIME_TYPES = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.ico': 'image/x-icon',
};

function serveStatic(req, res, pathname) {
  let filePath = path.join(PUBLIC_DIR, pathname === '/' ? 'index.html' : pathname);
  if (!filePath.startsWith(PUBLIC_DIR)) {
    res.writeHead(403);
    return res.end('Forbidden');
  }
  if (!fs.existsSync(filePath) || fs.statSync(filePath).isDirectory()) {
    filePath = path.join(PUBLIC_DIR, 'index.html');
  }
  const ext = path.extname(filePath).toLowerCase();
  res.writeHead(200, { 'Content-Type': MIME_TYPES[ext] || 'application/octet-stream' });
  fs.createReadStream(filePath).pipe(res);
}

async function handleApi(req, res, urlObj) {
  const pathname = urlObj.pathname;
  const method = req.method;

  if (!sys.ready) {
    return sendJSON(res, 503, { ok: false, error: 'Hệ thống đang nạp 1.000.000 đầu sách từ data.txt...' });
  }

  // --- DASHBOARD ---
  if (pathname === '/api/dashboard' && method === 'GET') {
    const serializedLoans = sys.loans.map(serializeLoan);
    const overdueLoans = serializedLoans.filter((l) => l.computedStatus === 'OVERDUE');
    const dueSoonOrOverdue = serializedLoans
      .filter((l) => l.computedStatus === 'OVERDUE' || l.computedStatus === 'DUE_SOON')
      .sort((a, b) => b.lateDays - a.lateDays);

    // 7-day borrow chart data (realistic trend + today's actual)
    const today = todayISO();
    const chart7Days = [];
    const baseCounts = [42, 58, 49, 71, 64, 83, 55];
    for (let i = 6; i >= 0; i--) {
      const d = addDays(today, -i);
      const actual = sys.loans.filter((l) => l.borrowDate === d).length;
      chart7Days.push({
        label: d.slice(5).replace('-', '/'),
        date: d,
        borrows: baseCounts[6 - i] + actual,
        returns: Math.max(18, Math.floor((baseCounts[6 - i] + actual) * 0.78)),
      });
    }

    const chart6Months = [
      { label: 'Thg 7', borrows: 1240, returns: 1180 },
      { label: 'Thg 8', borrows: 1580, returns: 1490 },
      { label: 'Thg 9', borrows: 2310, returns: 2150 },
      { label: 'Thg 10', borrows: 2680, returns: 2540 },
      { label: 'Thg 11', borrows: 2490, returns: 2390 },
      { label: 'Thg 12', borrows: 2840 + sys.loans.length, returns: 2610 },
    ];

    const categoryStats = [];
    for (const catName of listAllCategoryNames(sys.catRoot)) {
      const node = findCategory(sys.catRoot, catName);
      if (node && node.bookCount > 0) {
        categoryStats.push({ name: node.name, count: node.bookCount });
      }
    }
    categoryStats.sort((a, b) => b.count - a.count);

    return sendJSON(res, 200, {
      ok: true,
      loadTimeMs: sys.loadTimeMs,
      kpi: {
        totalBooks: sys.books.length,
        totalCopies: sys.totalCopies,
        totalBorrowed: sys.totalBorrowed,
        overdueCount: overdueLoans.length,
        totalReaders: sys.readers.length,
        waitQueueSize: sys.waitQueue.length,
        undoStackSize: sys.undoStack.length,
        totalUnpaidFines: sys.fines.filter((f) => !f.paid).reduce((s, f) => s + f.amount, 0) +
          overdueLoans.reduce((s, l) => s + l.fineAmount, 0),
      },
      chart7Days,
      chart6Months,
      categoryStats,
      dueSoonOrOverdue: dueSoonOrOverdue.slice(0, 15),
    });
  }

  // --- GLOBAL QUICK SEARCH (Topbar O(1) / O(log N)) ---
  if (pathname === '/api/quick-search' && method === 'GET') {
    const q = trimStr(urlObj.searchParams.get('q') || '');
    const t0 = performance.now();
    if (!q) return sendJSON(res, 200, { ok: true, books: [], readers: [], elapsedMs: 0 });

    const books = [];
    // Support copyCode like BK0104729-01
    let bookKey = q;
    if (q.includes('-') && !sys.bookById.has(toLowerStr(q))) {
      bookKey = q.split('-').slice(0, -1).join('-');
    }
    const exactBookIdx = binarySearchId(bookKey);
    if (exactBookIdx !== -1) {
      books.push(serializeBook(sys.idList[exactBookIdx]));
    }
    if (books.length < 5) {
      const pref = suggestBooksByPrefix(q, 5);
      for (const b of pref) {
        if (!books.some((x) => x.id === b.id)) books.push(serializeBook(b));
      }
    }

    const readers = [];
    const exactReader = sys.readerHash.get(toLowerStr(q));
    if (exactReader) {
      readers.push(serializeReader(exactReader));
    } else if (q.length >= 2) {
      const qLow = toLowerStr(q);
      for (let i = 0; i < sys.readers.length && readers.length < 5; i++) {
        const r = sys.readers[i];
        if (r._idLower.includes(qLow) || toLowerStr(r.fullName).includes(qLow)) {
          readers.push(serializeReader(r));
        }
      }
    }

    const elapsedMs = +(performance.now() - t0).toFixed(3);
    return sendJSON(res, 200, { ok: true, books, readers, elapsedMs });
  }

  // --- BOOKS LIST / SEARCH / SORT (PAGINATED) ---
  if (pathname === '/api/books' && method === 'GET') {
    const t0 = performance.now();
    const q = trimStr(urlObj.searchParams.get('q') || '');
    const mode = urlObj.searchParams.get('mode') || 'auto'; // auto | id | prefix | keyword
    const category = trimStr(urlObj.searchParams.get('category') || '');
    const status = trimStr(urlObj.searchParams.get('status') || '');
    const sortBy = urlObj.searchParams.get('sortBy') || 'id';
    const sortOrder = urlObj.searchParams.get('sortOrder') || 'asc';
    const page = Math.max(1, parseInt(urlObj.searchParams.get('page'), 10) || 1);
    const pageSize = Math.min(100, Math.max(5, parseInt(urlObj.searchParams.get('pageSize'), 10) || 15));

    let algorithmUsed = 'Indexed Pagination';
    let source = null;

    if (q) {
      const qLower = toLowerStr(q);
      if (mode === 'id' || (mode === 'auto' && /^bk\d+/i.test(q))) {
        algorithmUsed = 'Binary Search ID — O(log N)';
        const idx = binarySearchId(q);
        source = idx !== -1 ? [sys.idList[idx]] : [];
      } else if (mode === 'prefix') {
        algorithmUsed = 'Binary Search Prefix — O(log N + K)';
        source = suggestBooksByPrefix(q, 500);
      } else {
        // Auto: try exact ID first, then prefix, then keyword scan capped at 1000 matches for speed
        const exactIdx = binarySearchId(q);
        if (exactIdx !== -1) {
          algorithmUsed = 'Binary Search ID — O(log N)';
          source = [sys.idList[exactIdx]];
        } else {
          const prefMatches = suggestBooksByPrefix(q, 200);
          if (prefMatches.length > 0 && mode === 'auto') {
            algorithmUsed = 'Binary Search Prefix — O(log N + K)';
            source = prefMatches;
          } else {
            algorithmUsed = 'Linear Keyword Scan — O(N)';
            source = [];
            for (let i = 0; i < sys.books.length && source.length < 1000; i++) {
              const b = sys.books[i];
              if (
                b._titleLower.includes(qLower) ||
                toLowerStr(b.author).includes(qLower) ||
                b._idLower.includes(qLower)
              ) {
                source.push(b);
              }
            }
          }
        }
      }
    }

    // Fast path when no query, no filters, and sorting by id or title!
    const hasFilter = Boolean(category || status);
    let total = 0;
    let pageItems = [];

    if (!source && !hasFilter && (sortBy === 'id' || sortBy === 'title')) {
      const arr = sortBy === 'title' ? sys.titleList : sys.idList;
      total = arr.length;
      algorithmUsed = `Sorted Index Array (${sortBy === 'title' ? 'titleList' : 'idList'}) — O(1) slice`;
      const start = (page - 1) * pageSize;
      if (sortOrder === 'desc') {
        const endIdx = total - 1 - start;
        for (let i = endIdx; i >= 0 && pageItems.length < pageSize; i--) {
          pageItems.push(serializeBook(arr[i]));
        }
      } else {
        for (let i = start; i < total && pageItems.length < pageSize; i++) {
          pageItems.push(serializeBook(arr[i]));
        }
      }
    } else {
      let filtered = source || sys.idList;
      if (hasFilter) {
        const catLow = toLowerStr(category);
        const matches = [];
        const cap = source ? filtered.length : 50000;
        for (let i = 0; i < filtered.length && matches.length < cap; i++) {
          const b = filtered[i];
          if (catLow && toLowerStr(b.category) !== catLow) continue;
          if (status) {
            const st = b.available <= 0 ? 'OUT_OF_STOCK' : b.available <= Math.max(1, Math.floor(b.quantity * 0.25)) ? 'LOW_STOCK' : 'AVAILABLE';
            if (st !== status) continue;
          }
          matches.push(b);
        }
        filtered = matches;
      } else if (!source) {
        // Sorting by borrowCount or pubYear across 1M books -> sample/top slice or full sort
        if (sortBy === 'borrowCount' || sortBy === 'pubYear') {
          algorithmUsed = `QuickSort (${sortBy}) — O(N log N)`;
          filtered = sys.books.slice();
        }
      }

      if (sortBy === 'borrowCount' || sortBy === 'pubYear' || source || hasFilter) {
        const dir = sortOrder === 'desc' ? -1 : 1;
        filtered = filtered.slice().sort((a, b) => {
          if (sortBy === 'title') return a._titleLower < b._titleLower ? -dir : a._titleLower > b._titleLower ? dir : 0;
          if (sortBy === 'pubYear') return (a.pubYear - b.pubYear) * dir;
          if (sortBy === 'borrowCount') return (a.borrowCount - b.borrowCount) * dir;
          return a._idLower < b._idLower ? -dir : a._idLower > b._idLower ? dir : 0;
        });
      }

      total = filtered.length;
      const start = (page - 1) * pageSize;
      pageItems = filtered.slice(start, start + pageSize).map(serializeBook);
    }

    const elapsedMs = +(performance.now() - t0).toFixed(3);
    return sendJSON(res, 200, {
      ok: true,
      items: pageItems,
      total,
      page,
      pageSize,
      totalPages: Math.max(1, Math.ceil(total / pageSize)),
      algorithmUsed,
      elapsedMs,
    });
  }

  // --- SINGLE BOOK + COPIES ---
  const bookMatch = pathname.match(/^\/api\/books\/([^/]+)$/);
  if (bookMatch && method === 'GET') {
    const id = decodeURIComponent(bookMatch[1]);
    const idx = binarySearchId(id);
    if (idx === -1) return sendJSON(res, 404, { ok: false, error: `Không tìm thấy sách [${id}].` });
    const book = sys.idList[idx];
    return sendJSON(res, 200, {
      ok: true,
      book: serializeBook(book),
      copies: getBookCopies(book),
    });
  }

  // --- CREATE BOOK ---
  if (pathname === '/api/books' && method === 'POST') {
    const body = await readBody(req);
    const id = sanitizeField(body.id);
    const title = sanitizeField(body.title);
    const author = sanitizeField(body.author);
    const category = sanitizeField(body.category) || 'Cong Nghe Thong Tin';
    const pubYear = parseInt(body.pubYear, 10) || 2024;
    const quantity = Math.max(1, parseInt(body.quantity, 10) || 1);

    if (!id || !title) return sendJSON(res, 400, { ok: false, error: 'Mã sách và tên sách không được để trống.' });
    if (binarySearchId(id) !== -1) return sendJSON(res, 409, { ok: false, error: `Mã sách [${id}] đã tồn tại.` });

    const book = {
      id,
      title,
      author: author || 'Chưa rõ',
      category,
      pubYear,
      quantity,
      available: quantity,
      borrowCount: 0,
      _idLower: toLowerStr(id),
      _titleLower: toLowerStr(title),
    };
    sys.books.push(book);
    insertBookIntoIndexes(book);
    attachBookToCategory(book);
    sys.totalCopies += quantity;
    pushUndo('ADD', book, '', '', `Thêm đầu sách ${book.id} - ${book.title}`);

    return sendJSON(res, 201, { ok: true, book: serializeBook(book), message: `Đã thêm đầu sách [${book.id}] (${quantity} bản sao).` });
  }

  // --- UPDATE BOOK ---
  if (bookMatch && method === 'PUT') {
    const id = decodeURIComponent(bookMatch[1]);
    const idx = binarySearchId(id);
    if (idx === -1) return sendJSON(res, 404, { ok: false, error: `Không tìm thấy sách [${id}].` });
    const book = sys.idList[idx];
    const body = await readBody(req);
    const oldState = { ...book };

    const newTitle = sanitizeField(body.title) || book.title;
    const newAuthor = sanitizeField(body.author) || book.author;
    const newCategory = sanitizeField(body.category) || book.category;
    const newPubYear = parseInt(body.pubYear, 10) || book.pubYear;
    const newQty = parseInt(body.quantity, 10);
    const borrowed = book.quantity - book.available;
    if (isNaN(newQty) || newQty < borrowed) {
      return sendJSON(res, 400, { ok: false, error: `Tổng số bản (${newQty}) không thể nhỏ hơn số bản đang mượn (${borrowed}).` });
    }

    sys.totalCopies += newQty - book.quantity;
    book.title = newTitle;
    book.author = newAuthor;
    book.pubYear = newPubYear;
    book.quantity = newQty;
    book.available = newQty - borrowed;

    if (toLowerStr(newTitle) !== oldState._titleLower) {
      book._titleLower = toLowerStr(newTitle);
      sys.titleList.sort((a, b) => (a._titleLower < b._titleLower ? -1 : a._titleLower > b._titleLower ? 1 : 0));
    }
    if (toLowerStr(newCategory) !== toLowerStr(oldState.category)) {
      detachBookFromCategory(book, oldState.category);
      book.category = newCategory;
      attachBookToCategory(book);
    }

    pushUndo('EDIT', oldState, '', '', `Cập nhật đầu sách ${book.id}`);
    return sendJSON(res, 200, { ok: true, book: serializeBook(book), message: `Đã cập nhật đầu sách [${book.id}].` });
  }

  // --- DELETE BOOK ---
  if (bookMatch && method === 'DELETE') {
    const id = decodeURIComponent(bookMatch[1]);
    const idx = binarySearchId(id);
    if (idx === -1) return sendJSON(res, 404, { ok: false, error: `Không tìm thấy sách [${id}].` });
    const book = sys.idList[idx];
    const borrowed = book.quantity - book.available;
    if (borrowed > 0) {
      return sendJSON(res, 400, { ok: false, error: `Không thể xóa [${book.id}] vì còn ${borrowed} cuốn đang được mượn.` });
    }
    const backup = { ...book };
    detachBookFromCategory(book, book.category);
    sys.totalCopies -= book.quantity;
    removeBookFromIndexes(book);
    pushUndo('DELETE', backup, '', '', `Xóa đầu sách ${backup.id} - ${backup.title}`);
    return sendJSON(res, 200, { ok: true, message: `Đã xóa đầu sách [${backup.id}] (Có thể Hoàn tác bằng Undo).` });
  }

  // --- READERS LIST ---
  if (pathname === '/api/readers' && method === 'GET') {
    const t0 = performance.now();
    const q = trimStr(urlObj.searchParams.get('q') || '');
    const status = trimStr(urlObj.searchParams.get('status') || '');
    const page = Math.max(1, parseInt(urlObj.searchParams.get('page'), 10) || 1);
    const pageSize = Math.min(100, Math.max(5, parseInt(urlObj.searchParams.get('pageSize'), 10) || 15));

    let algorithmUsed = 'Indexed Reader List';
    let list = sys.readers;

    if (q) {
      const exact = sys.readerHash.get(toLowerStr(q));
      if (exact) {
        algorithmUsed = 'ReaderHashTable FNV-1a — O(1)';
        list = [exact];
      } else {
        algorithmUsed = 'Reader Filter Scan — O(N)';
        const qLow = toLowerStr(q);
        list = [];
        for (let i = 0; i < sys.readers.length && list.length < 1000; i++) {
          const r = sys.readers[i];
          if (r._idLower.includes(qLow) || toLowerStr(r.fullName).includes(qLow) || toLowerStr(r.className).includes(qLow) || r.phone.includes(qLow)) {
            list.push(r);
          }
        }
      }
    }

    if (status) {
      const filtered = [];
      for (let i = 0; i < list.length && filtered.length < 5000; i++) {
        const r = list[i];
        const st = getReaderStatus(r);
        if (status === 'HAS_FINE') {
          if (getReaderUnpaidFine(r.id) > 0) filtered.push(r);
        } else if (st === status) {
          filtered.push(r);
        }
      }
      list = filtered;
    }

    const total = list.length;
    const start = (page - 1) * pageSize;
    const items = list.slice(start, start + pageSize).map(serializeReader);
    const elapsedMs = +(performance.now() - t0).toFixed(3);

    return sendJSON(res, 200, {
      ok: true,
      items,
      total,
      page,
      pageSize,
      totalPages: Math.max(1, Math.ceil(total / pageSize)),
      algorithmUsed,
      elapsedMs,
    });
  }

  // --- SINGLE READER DETAILS (Drawer) ---
  const readerMatch = pathname.match(/^\/api\/readers\/([^/]+)$/);
  if (readerMatch && method === 'GET') {
    const id = decodeURIComponent(readerMatch[1]);
    const reader = sys.readerHash.get(toLowerStr(id));
    if (!reader) return sendJSON(res, 404, { ok: false, error: `Không tìm thấy độc giả [${id}].` });

    const loans = sys.loans.filter((l) => l.readerId === reader.id).map(serializeLoan);
    const fines = sys.fines.filter((f) => f.readerId === reader.id);
    const waiting = sys.waitQueue
      .filter((w) => toLowerStr(w.readerId) === toLowerStr(reader.id))
      .map((w) => {
        const b = sys.bookById.get(toLowerStr(w.bookId));
        return { ...w, bookTitle: b ? b.title : w.bookId, position: getWaitPosition(w.readerId, w.bookId) };
      });

    return sendJSON(res, 200, {
      ok: true,
      reader: serializeReader(reader),
      loans,
      fines,
      waiting,
    });
  }

  // --- CREATE READER ---
  if (pathname === '/api/readers' && method === 'POST') {
    const body = await readBody(req);
    const id = sanitizeField(body.id);
    const fullName = sanitizeField(body.fullName);
    const className = sanitizeField(body.className) || 'Chưa cập nhật';
    const phone = sanitizeField(body.phone) || '';

    if (!id || !fullName) return sendJSON(res, 400, { ok: false, error: 'Mã thẻ và Họ tên không được để trống.' });
    if (sys.readerHash.has(toLowerStr(id))) return sendJSON(res, 409, { ok: false, error: `Mã độc giả [${id}] đã tồn tại.` });

    const reader = {
      id,
      fullName,
      className,
      phone,
      borrowedCount: 0,
      expiryDate: body.expiryDate || addDays(todayISO(), 365),
      locked: false,
      _idLower: toLowerStr(id),
      _hash: hashReaderKey(toLowerStr(id)),
    };
    sys.readers.unshift(reader);
    sys.readerHash.set(reader._idLower, reader);
    return sendJSON(res, 201, { ok: true, reader: serializeReader(reader), message: `Đã cấp thẻ độc giả [${reader.id}] thành công.` });
  }

  // --- RENEW / PAY FINE / TOGGLE LOCK READER ---
  const readerActionMatch = pathname.match(/^\/api\/readers\/([^/]+)\/(renew|pay-fines|toggle-lock)$/);
  if (readerActionMatch && method === 'POST') {
    const id = decodeURIComponent(readerActionMatch[1]);
    const action = readerActionMatch[2];
    const reader = sys.readerHash.get(toLowerStr(id));
    if (!reader) return sendJSON(res, 404, { ok: false, error: `Không tìm thấy độc giả [${id}].` });

    if (action === 'renew') {
      const base = diffDays(reader.expiryDate, todayISO()) > 0 ? reader.expiryDate : todayISO();
      reader.expiryDate = addDays(base, 365);
      reader.locked = false;
      return sendJSON(res, 200, { ok: true, reader: serializeReader(reader), message: `Đã gia hạn thẻ đến ${reader.expiryDate}.` });
    }
    if (action === 'pay-fines') {
      let collected = 0;
      for (const f of sys.fines) {
        if (f.readerId === reader.id && !f.paid) {
          f.paid = true;
          f.paidAt = todayISO();
          collected += f.amount;
        }
      }
      return sendJSON(res, 200, {
        ok: true,
        collected,
        reader: serializeReader(reader),
        message: collected > 0 ? `Đã thu tiền phạt ${collected.toLocaleString('vi-VN')} đ.` : 'Không có phiếu phạt tồn đọng cần thanh toán.',
      });
    }
    if (action === 'toggle-lock') {
      reader.locked = !reader.locked;
      return sendJSON(res, 200, {
        ok: true,
        reader: serializeReader(reader),
        message: reader.locked ? `Đã KHÓA thẻ [${reader.id}].` : `Đã MỞ KHÓA thẻ [${reader.id}].`,
      });
    }
  }

  // --- LOANS: BORROW & RETURN & LIST ---
  if (pathname === '/api/loans' && method === 'GET') {
    const status = urlObj.searchParams.get('status') || '';
    let list = sys.loans.map(serializeLoan);
    if (status === 'ACTIVE') list = list.filter((l) => l.status !== 'RETURNED');
    else if (status === 'OVERDUE') list = list.filter((l) => l.computedStatus === 'OVERDUE');
    else if (status === 'RETURNED') list = list.filter((l) => l.status === 'RETURNED');
    return sendJSON(res, 200, { ok: true, items: list });
  }

  if (pathname === '/api/loans/borrow' && method === 'POST') {
    const body = await readBody(req);
    const result = borrowBooks(body);
    return sendJSON(res, result.ok ? 200 : 400, result);
  }

  if (pathname === '/api/loans/return' && method === 'POST') {
    const body = await readBody(req);
    const result = returnBook(body);
    return sendJSON(res, result.ok ? 200 : 400, result);
  }

  // --- WAIT QUEUE (FIFO) ---
  if (pathname === '/api/queue' && method === 'GET') {
    const items = sys.waitQueue.map((w, idx) => {
      const b = sys.bookById.get(toLowerStr(w.bookId));
      const r = sys.readerHash.get(toLowerStr(w.readerId));
      return {
        ...w,
        queueOrder: idx + 1,
        bookTitle: b ? b.title : w.bookId,
        bookAvailable: b ? b.available : 0,
        readerName: r ? r.fullName : w.readerId,
      };
    });
    return sendJSON(res, 200, { ok: true, items });
  }

  if (pathname === '/api/queue/enqueue' && method === 'POST') {
    const body = await readBody(req);
    const r = sys.readerHash.get(toLowerStr(trimStr(body.readerId)));
    const idx = binarySearchId(body.bookId);
    if (!r) return sendJSON(res, 404, { ok: false, error: 'Không tìm thấy độc giả.' });
    if (idx === -1) return sendJSON(res, 404, { ok: false, error: 'Không tìm thấy sách.' });
    const resQ = enqueueWait(r.id, sys.idList[idx].id);
    return sendJSON(res, 200, {
      ok: true,
      ...resQ,
      message: resQ.added
        ? `Đã đăng ký hàng đợi FIFO cho [${r.id}] ở vị trí #${resQ.position}.`
        : `Độc giả [${r.id}] đã ở vị trí #${resQ.position} trong hàng đợi.`,
    });
  }

  if (pathname === '/api/queue/serve' && method === 'POST') {
    const body = await readBody(req);
    const mode = body.mode || 'next'; // next | all
    let served = 0;
    const servedDetails = [];

    for (let i = 0; i < sys.waitQueue.length; ) {
      const item = sys.waitQueue[i];
      const book = sys.bookById.get(toLowerStr(item.bookId));
      const reader = sys.readerHash.get(toLowerStr(item.readerId));
      if (book && reader && book.available > 0) {
        sys.waitQueue.splice(i, 1);
        book.available--;
        book.borrowCount++;
        reader.borrowedCount++;
        sys.totalBorrowed++;
        const loan = {
          loanId: `PM${sys.nextLoanSeq++}`,
          readerId: reader.id,
          bookId: book.id,
          copyCode: `${book.id}-01`,
          borrowDate: todayISO(),
          dueDate: addDays(todayISO(), 14),
          returnDate: null,
          status: 'ACTIVE',
        };
        sys.loans.unshift(loan);
        pushUndo('SERVE_QUEUE', book, reader.id, '', `Phục vụ hàng đợi FIFO: ${reader.id} -> ${book.id}`);
        served++;
        servedDetails.push({ readerId: reader.id, readerName: reader.fullName, bookId: book.id, bookTitle: book.title });
        if (mode === 'next') break;
      } else {
        i++;
      }
    }
    return sendJSON(res, 200, {
      ok: true,
      served,
      servedDetails,
      message: served > 0 ? `Đã phục vụ ${served} yêu cầu từ hàng đợi FIFO.` : 'Không có yêu cầu nào sẵn sách để phục vụ ngay.',
    });
  }

  // --- UNDO STACK (LIFO) ---
  if (pathname === '/api/undo' && method === 'GET') {
    return sendJSON(res, 200, { ok: true, items: sys.undoStack.slice().reverse() });
  }

  if (pathname === '/api/undo' && method === 'POST') {
    const resUndo = undoLastAction();
    return sendJSON(res, resUndo.ok ? 200 : 400, resUndo);
  }

  // --- CATEGORY TREE (LCRS) ---
  if (pathname === '/api/categories' && method === 'GET') {
    return sendJSON(res, 200, {
      ok: true,
      tree: serializeCategoryTree(sys.catRoot),
      flat: listAllCategoryNames(sys.catRoot),
    });
  }

  if (pathname === '/api/categories' && method === 'POST') {
    const body = await readBody(req);
    const parentName = sanitizeField(body.parentName) || 'Thu Vien';
    const childName = sanitizeField(body.childName);
    if (!childName) return sendJSON(res, 400, { ok: false, error: 'Tên thể loại mới không được để trống.' });
    const ok = addCategory(sys.catRoot, parentName, childName);
    if (!ok) return sendJSON(res, 400, { ok: false, error: 'Thể loại đã tồn tại hoặc không tìm thấy nhánh cha.' });
    return sendJSON(res, 201, { ok: true, tree: serializeCategoryTree(sys.catRoot), message: `Đã thêm thể loại [${childName}] dưới [${parentName}].` });
  }

  // --- STATS: TOP-K BORROWED & FINES ---
  if (pathname === '/api/stats' && method === 'GET') {
    const k = Math.min(50, Math.max(3, parseInt(urlObj.searchParams.get('k'), 10) || 10));
    const t0 = performance.now();
    // Fast Top-K scan without sorting 1M elements
    const topK = [];
    for (let i = 0; i < sys.books.length; i++) {
      const b = sys.books[i];
      if (topK.length < k) {
        topK.push(b);
        topK.sort((a, b2) => b2.borrowCount - a.borrowCount);
      } else if (b.borrowCount > topK[k - 1].borrowCount) {
        topK[k - 1] = b;
        for (let j = k - 1; j > 0 && topK[j].borrowCount > topK[j - 1].borrowCount; j--) {
          const tmp = topK[j];
          topK[j] = topK[j - 1];
          topK[j - 1] = tmp;
        }
      }
    }
    const elapsedMs = +(performance.now() - t0).toFixed(2);
    const overdueLoans = sys.loans.map(serializeLoan).filter((l) => l.computedStatus === 'OVERDUE');
    return sendJSON(res, 200, {
      ok: true,
      topK: topK.map(serializeBook),
      elapsedMs,
      overdueLoans,
      fines: sys.fines.map((f) => {
        const r = sys.readerHash.get(toLowerStr(f.readerId));
        return { ...f, readerName: r ? r.fullName : f.readerId, readerClass: r ? r.className : '' };
      }),
    });
  }

  return sendJSON(res, 404, { ok: false, error: 'API endpoint không tồn tại.' });
}

const server = http.createServer(async (req, res) => {
  try {
    const urlObj = new URL(req.url, `http://${req.headers.host}`);
    if (urlObj.pathname.startsWith('/api/')) {
      await handleApi(req, res, urlObj);
    } else {
      serveStatic(req, res, urlObj.pathname);
    }
  } catch (err) {
    console.error('[ERR]', err);
    sendJSON(res, 500, { ok: false, error: err.message || 'Internal Server Error' });
  }
});

loadData().then(() => {
  server.listen(PORT, () => {
    console.log(`====================================================================`);
    console.log(`  HUST LIBRARY MANAGEMENT WEB (DSA NHOM 4 - MI3060)`);
    console.log(`  URL: http://localhost:${PORT}`);
    console.log(`====================================================================`);
  });
});
