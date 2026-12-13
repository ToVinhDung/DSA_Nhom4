/* ==========================================================================
   HUST LIBRARY MANAGEMENT WEB APP — DSA NHOM 4 (MI3060)
   ========================================================================== */

const state = {
  activeView: 'dashboard',
  chartPeriod: '7d',
  dashboardData: null,
  categories: [],
  booksQuery: { q: '', mode: 'auto', category: '', status: '', sortBy: 'id', sortOrder: 'asc', page: 1 },
  readersQuery: { q: '', status: '', page: 1 },
  selectedReader: null,
  borrowCart: [], // { bookId, copyCode, title, shelf, available, quantity }
  drawerReaderId: null,
};

const VIEW_TITLES = {
  dashboard: 'Tổng quan hệ thống',
  circulation: 'Quầy Mượn – Trả sách',
  books: 'Quản lý Kho sách',
  readers: 'Quản lý Độc giả & Phiếu phạt',
  analytics: 'Thống kê, Cây LCRS & Vi phạm',
};

// ==========================================================================
// HELPERS
// ==========================================================================

function $(id) {
  return document.getElementById(id);
}

function escapeHtml(str) {
  return String(str ?? '')
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

function formatNum(n) {
  return Number(n || 0).toLocaleString('vi-VN');
}

function formatMoney(n) {
  return `${Number(n || 0).toLocaleString('vi-VN')} đ`;
}

async function api(url, options = {}) {
  const res = await fetch(url, {
    headers: { 'Content-Type': 'application/json' },
    ...options,
  });
  const data = await res.json();
  if (!res.ok || !data.ok) {
    throw new Error(data.error || `Lỗi HTTP ${res.status}`);
  }
  return data;
}

function toast(msg, type = 'info') {
  const container = $('toastContainer');
  const el = document.createElement('div');
  el.className = `toast ${type}`;
  el.textContent = msg;
  container.appendChild(el);
  setTimeout(() => {
    el.style.opacity = '0';
    el.style.transition = 'opacity 0.25s';
    setTimeout(() => el.remove(), 260);
  }, 3400);
}

function debounce(fn, ms = 250) {
  let t;
  return (...args) => {
    clearTimeout(t);
    t = setTimeout(() => fn(...args), ms);
  };
}

function readerStatusBadge(st) {
  if (st === 'ACTIVE') return '<span class="badge badge-green">Hoạt động</span>';
  if (st === 'EXPIRING') return '<span class="badge badge-amber">Sắp hết hạn</span>';
  if (st === 'EXPIRED') return '<span class="badge badge-red">Hết hạn</span>';
  if (st === 'LOCKED') return '<span class="badge badge-red">Khóa thẻ</span>';
  return `<span class="badge badge-gray">${escapeHtml(st)}</span>`;
}

function bookStatusBadge(st) {
  if (st === 'AVAILABLE') return '<span class="badge badge-green">Còn sách</span>';
  if (st === 'LOW_STOCK') return '<span class="badge badge-amber">Sắp hết</span>';
  return '<span class="badge badge-red">Hết sách</span>';
}

function loanStatusBadge(l) {
  if (l.computedStatus === 'OVERDUE') {
    return `<span class="badge badge-red">Quá hạn ${l.lateDays} ngày</span>`;
  }
  if (l.computedStatus === 'DUE_SOON') {
    return `<span class="badge badge-amber">Sắp đến hạn (${l.daysToDue} ngày)</span>`;
  }
  if (l.computedStatus === 'RETURNED') {
    return '<span class="badge badge-green">Đã trả</span>';
  }
  return '<span class="badge badge-blue">Đang mượn</span>';
}

function defaultDueDateISO() {
  const d = new Date();
  d.setDate(d.getDate() + 14);
  return d.toISOString().slice(0, 10);
}

// ==========================================================================
// NAVIGATION & GLOBAL TOPBAR
// ==========================================================================

function switchView(viewName) {
  state.activeView = viewName;
  window.scrollTo(0, 0);
  document.querySelectorAll('.nav-item').forEach((btn) => {
    btn.classList.toggle('active', btn.dataset.view === viewName);
  });
  document.querySelectorAll('.view').forEach((sec) => {
    sec.classList.toggle('active', sec.id === `view-${viewName}`);
  });
  $('pageTitle').textContent = VIEW_TITLES[viewName] || 'HUST Library';

  if (viewName === 'dashboard') loadDashboard();
  if (viewName === 'circulation') {
    loadActiveLoans();
    loadWaitQueue();
  }
  if (viewName === 'books') loadBooks();
  if (viewName === 'readers') loadReaders();
  if (viewName === 'analytics') loadAnalytics();
}

function switchCircTab(tabName) {
  document.querySelectorAll('.tab-btn').forEach((b) => {
    b.classList.toggle('active', b.dataset.circTab === tabName);
  });
  document.querySelectorAll('.circ-panel').forEach((p) => {
    p.classList.toggle('active', p.id === `circ-${tabName}`);
  });
  if (tabName === 'return') loadActiveLoans();
  if (tabName === 'queue') loadWaitQueue();
}

// ==========================================================================
// SCREEN 1: DASHBOARD
// ==========================================================================

async function loadDashboard() {
  try {
    const data = await api('/api/dashboard');
    state.dashboardData = data;
    const k = data.kpi;

    $('kpiTotalBooks').textContent = formatNum(k.totalBooks);
    $('kpiTotalCopies').textContent = `Tổng bản sao vật lý: ${formatNum(k.totalCopies)} cuốn`;
    $('kpiBorrowed').textContent = formatNum(k.totalBorrowed);
    $('kpiQueueInfo').textContent = `Hàng đợi đặt chỗ (FIFO): ${formatNum(k.waitQueueSize)} yêu cầu`;
    $('kpiOverdue').textContent = formatNum(k.overdueCount);
    $('kpiUnpaidFines').textContent = `Tiền phạt chưa thu: ${formatMoney(k.totalUnpaidFines)}`;
    $('kpiTotalReaders').textContent = formatNum(k.totalReaders);

    $('navQueueBadge').textContent = k.waitQueueSize;
    $('tabQueueCount').textContent = k.waitQueueSize;
    $('sidebarUndoCount').textContent = k.undoStackSize;
    $('dsaStatusChip').textContent = `Đã nạp ${formatNum(k.totalBooks)} sách • ${formatNum(k.totalReaders)} độc giả (${data.loadTimeMs}ms)`;

    renderBorrowChart();
    renderCategoryBars(data.categoryStats);
    renderDashOverdueTable(data.dueSoonOrOverdue);
  } catch (err) {
    toast(err.message, 'error');
  }
}

function renderBorrowChart() {
  const container = $('borrowChartContainer');
  if (!state.dashboardData) return;
  const series = state.chartPeriod === '7d' ? state.dashboardData.chart7Days : state.dashboardData.chart6Months;
  const maxVal = Math.max(10, ...series.map((d) => Math.max(d.borrows, d.returns)));
  const w = 560;
  const h = 220;
  const padL = 42, padR = 16, padT = 18, padB = 34;
  const plotW = w - padL - padR;
  const plotH = h - padT - padB;
  const groupW = plotW / series.length;
  const barW = Math.min(22, groupW * 0.32);

  let gridLines = '';
  for (let i = 0; i <= 4; i++) {
    const val = Math.round((maxVal * i) / 4);
    const y = padT + plotH - (plotH * i) / 4;
    gridLines += `<line x1="${padL}" y1="${y}" x2="${w - padR}" y2="${y}" stroke="#E2E8F0" stroke-dasharray="3,3" />`;
    gridLines += `<text x="${padL - 8}" y="${y + 4}" text-anchor="end" font-size="11" fill="#64748B">${val}</text>`;
  }

  let bars = '';
  series.forEach((d, idx) => {
    const cx = padL + idx * groupW + groupW / 2;
    const hBorrow = (d.borrows / maxVal) * plotH;
    const hReturn = (d.returns / maxVal) * plotH;
    const yBorrow = padT + plotH - hBorrow;
    const yReturn = padT + plotH - hReturn;

    bars += `
      <rect x="${cx - barW - 2}" y="${yBorrow}" width="${barW}" height="${hBorrow}" rx="4" fill="#2563EB">
        <title>${d.label}: Mượn ${d.borrows}</title>
      </rect>
      <rect x="${cx + 2}" y="${yReturn}" width="${barW}" height="${hReturn}" rx="4" fill="#93C5FD">
        <title>${d.label}: Trả ${d.returns}</title>
      </rect>
      <text x="${cx}" y="${h - 10}" text-anchor="middle" font-size="11.5" fill="#475569">${escapeHtml(d.label)}</text>
    `;
  });

  container.innerHTML = `
    <svg viewBox="0 0 ${w} ${h}" width="100%" height="100%" preserveAspectRatio="xMidYMid meet">
      ${gridLines}
      ${bars}
      <g transform="translate(${w - 155}, 4)">
        <rect width="10" height="10" rx="2" fill="#2563EB"></rect>
        <text x="15" y="9" font-size="11" fill="#334155">Lượt mượn</text>
        <rect x="82" width="10" height="10" rx="2" fill="#93C5FD"></rect>
        <text x="97" y="9" font-size="11" fill="#334155">Lượt trả</text>
      </g>
    </svg>
  `;
}

function renderCategoryBars(stats) {
  const container = $('categoryBarsContainer');
  if (!stats || stats.length === 0) {
    container.innerHTML = '<div class="empty-cell">Chưa có dữ liệu thể loại</div>';
    return;
  }
  const max = Math.max(1, ...stats.map((s) => s.count));
  container.innerHTML = stats
    .map((s) => {
      const pct = Math.max(4, Math.round((s.count / max) * 100));
      return `
        <div class="cat-bar-row">
          <div class="cat-bar-label">
            <span>${escapeHtml(s.name)}</span>
            <strong>${formatNum(s.count)}</strong>
          </div>
          <div class="cat-bar-track">
            <div class="cat-bar-fill" style="width:${pct}%"></div>
          </div>
        </div>
      `;
    })
    .join('');
}

function renderDashOverdueTable(rows) {
  const tbody = $('dashOverdueTableBody');
  if (!rows || rows.length === 0) {
    tbody.innerHTML = '<tr><td colspan="8" class="empty-cell">Không có phiếu sắp hoặc đã quá hạn.</td></tr>';
    return;
  }
  tbody.innerHTML = rows
    .map(
      (l) => `
      <tr>
        <td><span class="code-pill">${escapeHtml(l.loanId)}</span></td>
        <td>
          <strong>${escapeHtml(l.readerName)}</strong>
          <div class="qs-item-sub">${escapeHtml(l.readerId)} • ${escapeHtml(l.readerClass)}</div>
        </td>
        <td>
          <span class="code-pill">${escapeHtml(l.copyCode)}</span>
          <div class="qs-item-sub">${escapeHtml(l.bookTitle)}</div>
        </td>
        <td>${escapeHtml(l.borrowDate)}</td>
        <td><strong>${escapeHtml(l.dueDate)}</strong></td>
        <td>${loanStatusBadge(l)}</td>
        <td>${l.fineAmount > 0 ? `<strong class="text-danger">${formatMoney(l.fineAmount)}</strong>` : '0 đ'}</td>
        <td class="text-right">
          <button class="btn btn-outline btn-sm" onclick="quickReturnFromLoan('${escapeHtml(l.loanId)}')">Trả sách</button>
        </td>
      </tr>
    `
    )
    .join('');
}

// ==========================================================================
// SCREEN 2: QUẦY MƯỢN – TRẢ (60% / 40%)
// ==========================================================================

async function lookupBorrowReader(idInput) {
  const id = (idInput ?? $('borrowReaderInput').value).trim();
  if (!id) return;
  $('borrowReaderInput').value = id;
  try {
    const data = await api(`/api/readers/${encodeURIComponent(id)}`);
    state.selectedReader = data.reader;
    renderBorrowReaderCard();
    updateBorrowSummary();
  } catch (err) {
    state.selectedReader = null;
    $('borrowReaderCard').classList.add('hidden');
    showBorrowAlert(err.message, 'error');
    updateBorrowSummary();
  }
}

function renderBorrowReaderCard() {
  const r = state.selectedReader;
  const box = $('borrowReaderCard');
  if (!r) {
    box.classList.add('hidden');
    return;
  }
  box.classList.remove('hidden');
  box.innerHTML = `
    <div><span class="qs-item-sub">Họ tên độc giả</span><br/><strong>${escapeHtml(r.fullName)}</strong> (${escapeHtml(r.id)})</div>
    <div><span class="qs-item-sub">Trạng thái thẻ</span><br/>${readerStatusBadge(r.status)}</div>
    <div><span class="qs-item-sub">Lớp / Đơn vị</span><br/>${escapeHtml(r.className)}</div>
    <div><span class="qs-item-sub">Hạn thẻ</span><br/><strong>${escapeHtml(r.expiryDate)}</strong></div>
    <div><span class="qs-item-sub">Đang mượn</span><br/><strong>${r.borrowedCount} / ${r.maxBorrow} cuốn</strong></div>
    <div><span class="qs-item-sub">Tiền phạt chưa đóng</span><br/><strong class="${r.unpaidFine > 0 ? 'text-danger' : ''}">${formatMoney(r.unpaidFine)}</strong></div>
  `;
}

function showBorrowAlert(msg, type = 'error', extraHtml = '') {
  const el = $('borrowValidationAlert');
  if (!msg) {
    el.classList.add('hidden');
    return;
  }
  el.className = `alert-box alert-${type}`;
  el.innerHTML = `${escapeHtml(msg)}${extraHtml}`;
  el.classList.remove('hidden');
}

async function addBookToBorrowCart(rawCodeInput) {
  const rawCode = (rawCodeInput ?? $('borrowBookInput').value).trim();
  if (!rawCode) return;
  showBorrowAlert('');
  $('borrowBookSuggest').classList.add('hidden');

  let bookId = rawCode;
  let requestedCopy = null;
  if (rawCode.includes('-')) {
    const parts = rawCode.split('-');
    bookId = parts.slice(0, -1).join('-');
    requestedCopy = rawCode;
  }

  try {
    const data = await api(`/api/books/${encodeURIComponent(bookId)}`);
    const book = data.book;
    const copies = data.copies;

    if (state.borrowCart.some((c) => c.bookId === book.id && (!requestedCopy || c.copyCode === requestedCopy))) {
      showBorrowAlert(`Sách [${book.id}] đã có trong danh sách phiếu mượn.`, 'warn');
      return;
    }

    if (book.available <= 0) {
      const btnHtml = state.selectedReader
        ? ` <button class="btn btn-sm btn-outline" style="margin-left:8px" onclick="enqueueFromBorrow('${escapeHtml(book.id)}')">Đăng ký Hàng đợi FIFO</button>`
        : '';
      showBorrowAlert(`Đầu sách [${book.id} - ${book.title}] hiện đã HẾT bản sao trong kho (0/${book.quantity}).`, 'warn', btnHtml);
      return;
    }

    let chosenCopy = null;
    if (requestedCopy) {
      chosenCopy = copies.find((c) => c.copyCode.toLowerCase() === requestedCopy.toLowerCase());
      if (!chosenCopy) {
        showBorrowAlert(`Không tìm thấy mã bản sao [${requestedCopy}].`, 'error');
        return;
      }
      if (chosenCopy.status !== 'AVAILABLE') {
        showBorrowAlert(`Bản sao [${chosenCopy.copyCode}] hiện đang được mượn bởi ${chosenCopy.holder}.`, 'error');
        return;
      }
    } else {
      chosenCopy = copies.find((c) => c.status === 'AVAILABLE');
    }

    state.borrowCart.push({
      bookId: book.id,
      copyCode: chosenCopy ? chosenCopy.copyCode : `${book.id}-01`,
      title: book.title,
      shelf: book.shelf,
      available: book.available,
      quantity: book.quantity,
    });
    $('borrowBookInput').value = '';
    renderBorrowCart();
    updateBorrowSummary();
  } catch (err) {
    showBorrowAlert(err.message, 'error');
  }
}

window.enqueueFromBorrow = async function (bookId) {
  if (!state.selectedReader) return;
  try {
    const res = await api('/api/queue/enqueue', {
      method: 'POST',
      body: JSON.stringify({ readerId: state.selectedReader.id, bookId }),
    });
    toast(res.message, 'success');
    showBorrowAlert(res.message, 'success');
    loadDashboard();
  } catch (err) {
    toast(err.message, 'error');
  }
};

function renderBorrowCart() {
  const tbody = $('borrowCartBody');
  if (state.borrowCart.length === 0) {
    tbody.innerHTML = '<tr><td colspan="5" class="empty-cell">Chưa có cuốn sách nào trong danh sách mượn.</td></tr>';
    return;
  }
  tbody.innerHTML = state.borrowCart
    .map(
      (c, idx) => `
      <tr>
        <td><span class="code-pill">${escapeHtml(c.copyCode)}</span></td>
        <td><strong>${escapeHtml(c.title)}</strong></td>
        <td>${escapeHtml(c.shelf)}</td>
        <td>${c.available} / ${c.quantity}</td>
        <td class="text-right">
          <button class="btn btn-danger-outline btn-sm" onclick="removeCartItem(${idx})">Bỏ</button>
        </td>
      </tr>
    `
    )
    .join('');
}

window.removeCartItem = function (idx) {
  state.borrowCart.splice(idx, 1);
  renderBorrowCart();
  updateBorrowSummary();
};

function updateBorrowSummary() {
  const r = state.selectedReader;
  const cartLen = state.borrowCart.length;

  $('sumReaderName').textContent = r ? `${r.fullName} (${r.id})` : 'Chưa chọn';
  $('sumReaderStatus').innerHTML = r ? readerStatusBadge(r.status) : '—';
  $('sumReaderQuota').textContent = r ? `${r.borrowedCount} / ${r.maxBorrow} cuốn` : '0 / 5 cuốn';
  $('sumCartCount').textContent = `${cartLen} cuốn`;

  const cardValid = r && (r.status === 'ACTIVE' || r.status === 'EXPIRING');
  const limitValid = r && r.borrowedCount + cartLen <= r.maxBorrow;
  const booksValid = cartLen > 0;

  const r1 = $('ruleCardValid');
  const r2 = $('ruleMaxLimit');
  const r3 = $('ruleBookAvail');

  r1.className = `rule-item ${r ? (cardValid ? 'pass' : 'fail') : ''}`;
  r1.textContent = r ? (cardValid ? '✓ Thẻ độc giả hợp lệ & còn hạn' : `✗ Thẻ không hợp lệ (${r.status === 'LOCKED' ? 'Bị khóa' : 'Đã hết hạn'})`) : '• Thẻ độc giả hợp lệ & còn hạn';

  r2.className = `rule-item ${r ? (limitValid ? 'pass' : 'fail') : ''}`;
  r2.textContent = r ? (limitValid ? `✓ Tổng sách sau mượn: ${r.borrowedCount + cartLen}/${r.maxBorrow} cuốn` : `✗ Vượt quá giới hạn tối đa ${r.maxBorrow} cuốn!`) : '• Tổng số sách mượn ≤ 5 cuốn';

  r3.className = `rule-item ${booksValid ? 'pass' : ''}`;
  r3.textContent = booksValid ? `✓ Đã chọn ${cartLen} bản sao sẵn sàng` : '• Bản sao sách sẵn sàng trong kho';

  $('btnConfirmBorrow').disabled = !(cardValid && limitValid && booksValid);
}

async function confirmBorrow() {
  if (!state.selectedReader || state.borrowCart.length === 0) return;
  try {
    const res = await api('/api/loans/borrow', {
      method: 'POST',
      body: JSON.stringify({
        readerId: state.selectedReader.id,
        items: state.borrowCart.map((c) => c.copyCode),
        dueDate: $('borrowDueDate').value || defaultDueDateISO(),
      }),
    });
    toast(res.message, 'success');
    showBorrowAlert(res.message, 'success');
    state.borrowCart = [];
    renderBorrowCart();
    await lookupBorrowReader(state.selectedReader.id);
    loadDashboard();
    loadActiveLoans();
  } catch (err) {
    showBorrowAlert(err.message, 'error');
    toast(err.message, 'error');
  }
}

async function loadActiveLoans() {
  try {
    const data = await api('/api/loans?status=ACTIVE');
    const tbody = $('activeLoansBody');
    if (data.items.length === 0) {
      tbody.innerHTML = '<tr><td colspan="7" class="empty-cell">Hiện không có phiếu mượn nào đang mở.</td></tr>';
      return;
    }
    tbody.innerHTML = data.items
      .map(
        (l) => `
        <tr>
          <td><span class="code-pill">${escapeHtml(l.loanId)}</span></td>
          <td><strong>${escapeHtml(l.readerName)}</strong><div class="qs-item-sub">${escapeHtml(l.readerId)}</div></td>
          <td><span class="code-pill">${escapeHtml(l.copyCode)}</span><div class="qs-item-sub">${escapeHtml(l.bookTitle)}</div></td>
          <td>${escapeHtml(l.dueDate)}</td>
          <td>${loanStatusBadge(l)}</td>
          <td>${l.fineAmount > 0 ? `<strong class="text-danger">${formatMoney(l.fineAmount)}</strong>` : '0 đ'}</td>
          <td class="text-right">
            <button class="btn btn-primary btn-sm" onclick="executeReturn('${escapeHtml(l.loanId)}')">Trả sách</button>
          </td>
        </tr>
      `
      )
      .join('');
  } catch (err) {
    toast(err.message, 'error');
  }
}

window.quickReturnFromLoan = function (loanId) {
  switchView('circulation');
  switchCircTab('return');
  $('returnSearchInput').value = loanId;
  executeReturn(loanId);
};

window.executeReturn = async function (queryOverride) {
  const query = (queryOverride ?? $('returnSearchInput').value).trim();
  if (!query) return;
  const banner = $('returnResultBanner');
  try {
    const res = await api('/api/loans/return', {
      method: 'POST',
      body: JSON.stringify({ query }),
    });
    let extra = '';
    if (res.fineCreated) {
      extra += ` | Đã tạo phiếu phạt ${res.fineCreated.fineId}: ${formatMoney(res.fineCreated.amount)} (${res.fineCreated.reason}).`;
    }
    banner.className = 'alert-box alert-success mt-12';
    banner.textContent = res.message + extra;
    banner.classList.remove('hidden');
    $('returnSearchInput').value = '';
    toast(res.message, 'success');
    loadActiveLoans();
    loadWaitQueue();
    loadDashboard();
  } catch (err) {
    banner.className = 'alert-box alert-error mt-12';
    banner.textContent = err.message;
    banner.classList.remove('hidden');
    toast(err.message, 'error');
  }
};

async function loadWaitQueue() {
  try {
    const data = await api('/api/queue');
    $('navQueueBadge').textContent = data.items.length;
    $('tabQueueCount').textContent = data.items.length;
    const tbody = $('waitQueueBody');
    if (data.items.length === 0) {
      tbody.innerHTML = '<tr><td colspan="7" class="empty-cell">Hàng đợi đặt chỗ (FIFO) đang trống.</td></tr>';
      return;
    }
    tbody.innerHTML = data.items
      .map(
        (w) => `
        <tr>
          <td><strong>#${w.queueOrder}</strong></td>
          <td><span class="code-pill">${escapeHtml(w.readerId)}</span></td>
          <td>${escapeHtml(w.readerName)}</td>
          <td><span class="code-pill">${escapeHtml(w.bookId)}</span></td>
          <td>${escapeHtml(w.bookTitle)}</td>
          <td>${w.bookAvailable > 0 ? `<span class="badge badge-green">Sẵn sàng (${w.bookAvailable})</span>` : '<span class="badge badge-red">Hết (0)</span>'}</td>
          <td>${escapeHtml(w.createdAt)}</td>
        </tr>
      `
      )
      .join('');
  } catch (err) {
    toast(err.message, 'error');
  }
}

// ==========================================================================
// SCREEN 3: QUẢN LÝ KHO SÁCH (ĐẦU SÁCH & BẢN SAO)
// ==========================================================================

async function loadCategories() {
  try {
    const data = await api('/api/categories');
    state.categories = data.flat || [];
    const filterSel = $('bookCategoryFilter');
    const formSel = $('bfCategory');
    const opts = state.categories.map((c) => `<option value="${escapeHtml(c)}">${escapeHtml(c)}</option>`).join('');
    filterSel.innerHTML = '<option value="">Tất cả thể loại</option>' + opts;
    formSel.innerHTML = opts;
  } catch (err) {
    console.error(err);
  }
}

async function loadBooks() {
  const q = state.booksQuery;
  const params = new URLSearchParams({
    q: q.q,
    mode: q.mode,
    category: q.category,
    status: q.status,
    sortBy: q.sortBy,
    sortOrder: q.sortOrder,
    page: q.page,
    pageSize: 15,
  });
  try {
    const data = await api(`/api/books?${params.toString()}`);
    $('bookMetaSummary').textContent = `Tìm thấy ${formatNum(data.total)} đầu sách — Trang ${data.page} / ${formatNum(data.totalPages)}`;
    $('bookAlgoTag').textContent = `${data.algorithmUsed} • ${data.elapsedMs} ms`;

    const tbody = $('booksTableBody');
    if (data.items.length === 0) {
      tbody.innerHTML = '<tr><td colspan="8" class="empty-cell">Không tìm thấy đầu sách phù hợp.</td></tr>';
    } else {
      tbody.innerHTML = data.items
        .map(
          (b) => `
          <tr>
            <td><span class="code-pill">${escapeHtml(b.id)}</span></td>
            <td>
              <strong>${escapeHtml(b.title)}</strong>
              <div class="qs-item-sub">Năm XB: ${b.pubYear} • Lượt mượn: ${formatNum(b.borrowCount)}</div>
            </td>
            <td>${escapeHtml(b.author)}</td>
            <td><span class="badge badge-gray">${escapeHtml(b.category)}</span></td>
            <td>${escapeHtml(b.shelf)}</td>
            <td><strong>${b.available}</strong> / ${b.quantity}</td>
            <td>${bookStatusBadge(b.status)}</td>
            <td class="text-right">
              <div class="btn-group" style="justify-content:flex-end">
                <button class="btn btn-outline btn-sm" onclick="openBookCopies('${escapeHtml(b.id)}')">Bản sao</button>
                <button class="btn btn-outline btn-sm" onclick="openEditBook('${escapeHtml(b.id)}')">Sửa</button>
                <button class="btn btn-danger-outline btn-sm" onclick="deleteBook('${escapeHtml(b.id)}')">Xóa</button>
              </div>
            </td>
          </tr>
        `
        )
        .join('');
    }
    renderPagination('booksPagination', data.page, data.totalPages, (p) => {
      state.booksQuery.page = p;
      loadBooks();
    });
  } catch (err) {
    toast(err.message, 'error');
  }
}

window.openBookCopies = async function (bookId) {
  try {
    const data = await api(`/api/books/${encodeURIComponent(bookId)}`);
    const b = data.book;
    $('copiesModalTitle').textContent = `${b.id} — ${b.title}`;
    $('copiesModalSub').textContent = `Tác giả: ${b.author} • Thể loại: ${b.category} • Vị trí: ${b.shelf} • Còn ${b.available}/${b.quantity} bản sao vật lý`;

    const rows = data.copies
      .map((c) => {
        const stBadge =
          c.status === 'AVAILABLE'
            ? '<span class="badge badge-green">Sẵn sàng</span>'
            : c.status === 'OVERDUE'
            ? '<span class="badge badge-red">Quá hạn</span>'
            : '<span class="badge badge-amber">Đang mượn</span>';
        const actionBtn =
          c.status === 'AVAILABLE'
            ? `<button class="btn btn-primary btn-sm" onclick="borrowSpecificCopy('${escapeHtml(c.copyCode)}')">Mượn bản sao này</button>`
            : `<span class="qs-item-sub">${escapeHtml(c.holder || '')}</span>`;
        return `
          <tr>
            <td><span class="code-pill">${escapeHtml(c.copyCode)}</span></td>
            <td>${escapeHtml(c.shelf)}</td>
            <td>${escapeHtml(c.condition)}</td>
            <td>${stBadge}</td>
            <td>${c.dueDate ? escapeHtml(c.dueDate) : '—'}</td>
            <td class="text-right">${actionBtn}</td>
          </tr>
        `;
      })
      .join('');

    $('copiesModalBody').innerHTML = `
      <div class="table-wrap">
        <table class="data-table">
          <thead>
            <tr>
              <th>Mã vạch bản sao</th>
              <th>Vị trí kệ</th>
              <th>Tình trạng</th>
              <th>Trạng thái</th>
              <th>Hạn trả</th>
              <th class="text-right">Thao tác / Người giữ</th>
            </tr>
          </thead>
          <tbody>${rows}</tbody>
        </table>
      </div>
    `;
    $('bookCopiesModal').classList.remove('hidden');
  } catch (err) {
    toast(err.message, 'error');
  }
};

window.borrowSpecificCopy = function (copyCode) {
  $('bookCopiesModal').classList.add('hidden');
  switchView('circulation');
  switchCircTab('borrow');
  addBookToBorrowCart(copyCode);
};

window.openEditBook = async function (bookId) {
  try {
    const data = await api(`/api/books/${encodeURIComponent(bookId)}`);
    const b = data.book;
    $('bfMode').value = 'edit';
    $('bookFormTitle').textContent = `Cập nhật đầu sách ${b.id}`;
    $('bfId').value = b.id;
    $('bfId').disabled = true;
    $('bfTitle').value = b.title;
    $('bfAuthor').value = b.author;
    $('bfCategory').value = b.category;
    $('bfYear').value = b.pubYear;
    $('bfQuantity').value = b.quantity;
    $('bookFormModal').classList.remove('hidden');
  } catch (err) {
    toast(err.message, 'error');
  }
};

window.deleteBook = async function (bookId) {
  if (!confirm(`Xác nhận xóa đầu sách [${bookId}]? (Có thể khôi phục lại bằng Undo)`)) return;
  try {
    const res = await api(`/api/books/${encodeURIComponent(bookId)}`, { method: 'DELETE' });
    toast(res.message, 'success');
    loadBooks();
    loadDashboard();
  } catch (err) {
    toast(err.message, 'error');
  }
};

// ==========================================================================
// SCREEN 4: ĐỘC GIẢ & PHIẾU PHẠT (VỚI DRAWER CHI TIẾT)
// ==========================================================================

async function loadReaders() {
  const q = state.readersQuery;
  const params = new URLSearchParams({ q: q.q, status: q.status, page: q.page, pageSize: 15 });
  try {
    const data = await api(`/api/readers?${params.toString()}`);
    $('readerMetaSummary').textContent = `Tìm thấy ${formatNum(data.total)} độc giả — Trang ${data.page} / ${formatNum(data.totalPages)}`;
    $('readerAlgoTag').textContent = `${data.algorithmUsed} • ${data.elapsedMs} ms`;

    const tbody = $('readersTableBody');
    if (data.items.length === 0) {
      tbody.innerHTML = '<tr><td colspan="9" class="empty-cell">Không tìm thấy độc giả phù hợp.</td></tr>';
    } else {
      tbody.innerHTML = data.items
        .map(
          (r) => `
          <tr>
            <td><span class="code-pill">${escapeHtml(r.id)}</span></td>
            <td><strong>${escapeHtml(r.fullName)}</strong></td>
            <td>${escapeHtml(r.className)}</td>
            <td>${escapeHtml(r.phone)}</td>
            <td><strong>${r.borrowedCount}</strong> / ${r.maxBorrow}</td>
            <td>${escapeHtml(r.expiryDate)}</td>
            <td>${r.unpaidFine > 0 ? `<strong class="text-danger">${formatMoney(r.unpaidFine)}</strong>` : '0 đ'}</td>
            <td>${readerStatusBadge(r.status)}</td>
            <td class="text-right">
              <button class="btn btn-outline btn-sm" onclick="openReaderDrawer('${escapeHtml(r.id)}')">Xem hồ sơ</button>
            </td>
          </tr>
        `
        )
        .join('');
    }
    renderPagination('readersPagination', data.page, data.totalPages, (p) => {
      state.readersQuery.page = p;
      loadReaders();
    });
  } catch (err) {
    toast(err.message, 'error');
  }
}

window.openReaderDrawer = async function (readerId) {
  state.drawerReaderId = readerId;
  try {
    const data = await api(`/api/readers/${encodeURIComponent(readerId)}`);
    const r = data.reader;
    $('drawerReaderName').textContent = `${r.fullName} (${r.id})`;
    $('drawerReaderSub').textContent = `${r.className} • SĐT: ${r.phone || '—'} • Hạn thẻ: ${r.expiryDate}`;

    const loansHtml =
      data.loans.length === 0
        ? '<p class="qs-item-sub">Chưa có lịch sử mượn sách.</p>'
        : `<table class="data-table">
            <thead><tr><th>Mã phiếu</th><th>Sách</th><th>Hạn trả</th><th>Trạng thái</th></tr></thead>
            <tbody>
              ${data.loans
                .map(
                  (l) => `<tr>
                    <td><span class="code-pill">${escapeHtml(l.loanId)}</span></td>
                    <td><strong>${escapeHtml(l.copyCode)}</strong><div class="qs-item-sub">${escapeHtml(l.bookTitle)}</div></td>
                    <td>${escapeHtml(l.dueDate)}</td>
                    <td>${loanStatusBadge(l)}</td>
                  </tr>`
                )
                .join('')}
            </tbody>
          </table>`;

    const finesHtml =
      data.fines.length === 0
        ? '<p class="qs-item-sub">Không có phiếu phạt vi phạm.</p>'
        : `<table class="data-table">
            <thead><tr><th>Mã phạt</th><th>Lý do</th><th>Số tiền</th><th>Trạng thái</th></tr></thead>
            <tbody>
              ${data.fines
                .map(
                  (f) => `<tr>
                    <td><span class="code-pill">${escapeHtml(f.fineId)}</span></td>
                    <td>${escapeHtml(f.reason)}</td>
                    <td><strong>${formatMoney(f.amount)}</strong></td>
                    <td>${f.paid ? '<span class="badge badge-green">Đã thu</span>' : '<span class="badge badge-red">Chưa đóng</span>'}</td>
                  </tr>`
                )
                .join('')}
            </tbody>
          </table>`;

    $('readerDrawerBody').innerHTML = `
      <div class="reader-preview-box" style="margin-top:0">
        <div><span class="qs-item-sub">Trạng thái thẻ</span><br/>${readerStatusBadge(r.status)}</div>
        <div><span class="qs-item-sub">Sách đang mượn</span><br/><strong>${r.borrowedCount} / ${r.maxBorrow} cuốn</strong></div>
        <div><span class="qs-item-sub">Hạn sử dụng thẻ</span><br/><strong>${escapeHtml(r.expiryDate)}</strong></div>
        <div><span class="qs-item-sub">Tổng phạt chưa đóng</span><br/><strong class="${r.unpaidFine > 0 ? 'text-danger' : ''}">${formatMoney(r.unpaidFine)}</strong></div>
      </div>

      <div class="drawer-actions">
        <button class="btn btn-primary btn-sm" onclick="readerAction('${escapeHtml(r.id)}', 'renew')">Gia hạn thẻ (+1 năm)</button>
        <button class="btn btn-secondary btn-sm" onclick="readerAction('${escapeHtml(r.id)}', 'pay-fines')">Thu tiền phạt</button>
        <button class="btn btn-outline btn-sm" onclick="readerAction('${escapeHtml(r.id)}', 'toggle-lock')">${r.locked ? 'Mở khóa thẻ' : 'Khóa thẻ'}</button>
        <button class="btn btn-outline btn-sm" onclick="goBorrowForReader('${escapeHtml(r.id)}')">Tạo phiếu mượn</button>
      </div>

      <h4 class="card-title mt-12" style="margin-bottom:8px">Lịch sử mượn – trả sách</h4>
      <div class="table-wrap">${loansHtml}</div>

      <h4 class="card-title mt-16" style="margin-bottom:8px">Phiếu phạt vi phạm</h4>
      <div class="table-wrap">${finesHtml}</div>
    `;
    $('readerDrawerOverlay').classList.remove('hidden');
  } catch (err) {
    toast(err.message, 'error');
  }
};

window.readerAction = async function (readerId, action) {
  try {
    const res = await api(`/api/readers/${encodeURIComponent(readerId)}/${action}`, { method: 'POST' });
    toast(res.message, 'success');
    openReaderDrawer(readerId);
    loadReaders();
    loadDashboard();
  } catch (err) {
    toast(err.message, 'error');
  }
};

window.goBorrowForReader = function (readerId) {
  $('readerDrawerOverlay').classList.add('hidden');
  switchView('circulation');
  switchCircTab('borrow');
  lookupBorrowReader(readerId);
};

// ==========================================================================
// SCREEN 5: THỐNG KÊ, TOP-K, LCRS TREE & UNDO STACK
// ==========================================================================

async function loadAnalytics() {
  const k = $('topKSelect').value || 10;
  try {
    const [statsData, catData, undoData] = await Promise.all([
      api(`/api/stats?k=${k}`),
      api('/api/categories'),
      api('/api/undo'),
    ]);

    $('topKMeta').textContent = `Top ${k} đầu sách mượn nhiều nhất • Thời gian truy xuất: ${statsData.elapsedMs} ms`;
    $('topKTableBody').innerHTML = statsData.topK
      .map(
        (b, i) => `
        <tr>
          <td><strong>#${i + 1}</strong></td>
          <td><span class="code-pill">${escapeHtml(b.id)}</span></td>
          <td><strong>${escapeHtml(b.title)}</strong><div class="qs-item-sub">${escapeHtml(b.author)}</div></td>
          <td><span class="badge badge-gray">${escapeHtml(b.category)}</span></td>
          <td class="text-right"><strong>${formatNum(b.borrowCount)}</strong></td>
        </tr>
      `
      )
      .join('');

    $('lcrsTreeContainer').innerHTML = renderLcrsNode(catData.tree);

    const fBody = $('finesTableBody');
    if (statsData.fines.length === 0) {
      fBody.innerHTML = '<tr><td colspan="5" class="empty-cell">Chưa có phiếu phạt nào.</td></tr>';
    } else {
      fBody.innerHTML = statsData.fines
        .map(
          (f) => `
          <tr>
            <td><span class="code-pill">${escapeHtml(f.fineId)}</span></td>
            <td><strong>${escapeHtml(f.readerName)}</strong><div class="qs-item-sub">${escapeHtml(f.readerId)}</div></td>
            <td>${escapeHtml(f.reason)}</td>
            <td><strong>${formatMoney(f.amount)}</strong></td>
            <td>${f.paid ? '<span class="badge badge-green">Đã thu</span>' : '<span class="badge badge-red">Chưa đóng</span>'}</td>
          </tr>
        `
        )
        .join('');
    }

    const uList = $('undoStackList');
    $('sidebarUndoCount').textContent = undoData.items.length;
    if (undoData.items.length === 0) {
      uList.innerHTML = '<div class="empty-cell">Ngăn xếp Undo (LIFO) đang trống. Thực hiện thêm/sửa/xóa hoặc mượn/trả sách để ghi nhận.</div>';
    } else {
      uList.innerHTML = undoData.items
        .map(
          (u, idx) => `
          <div class="undo-item">
            <div>
              <span class="badge badge-blue">${escapeHtml(u.type)}</span>
              <strong style="margin-left:6px">${escapeHtml(u.summary || (u.bookData ? u.bookData.id : ''))}</strong>
            </div>
            <span class="qs-item-sub">${idx === 0 ? 'TOP • ' : ''}${escapeHtml(u.timestamp)}</span>
          </div>
        `
        )
        .join('');
    }
  } catch (err) {
    toast(err.message, 'error');
  }
}

function renderLcrsNode(node) {
  if (!node) return '';
  const hasChildren = node.children && node.children.length > 0;
  return `
    <div>
      <div class="tree-node">
        <div>
          <strong>${hasChildren ? '📂' : '📘'} ${escapeHtml(node.name)}</strong>
        </div>
        <span class="badge ${node.subtreeTotal > 0 ? 'badge-blue' : 'badge-gray'}">${formatNum(node.subtreeTotal)} đầu sách</span>
      </div>
      ${hasChildren ? `<div class="tree-children">${node.children.map(renderLcrsNode).join('')}</div>` : ''}
    </div>
  `;
}

// ==========================================================================
// PAGINATION HELPER
// ==========================================================================

function renderPagination(containerId, page, totalPages, onPage) {
  const el = $(containerId);
  el.innerHTML = `
    <span>Trang <strong>${page}</strong> / ${formatNum(totalPages)}</span>
    <div class="btn-group">
      <button class="btn btn-outline btn-sm" ${page <= 1 ? 'disabled' : ''} id="${containerId}-prev">← Trang trước</button>
      <button class="btn btn-outline btn-sm" ${page >= totalPages ? 'disabled' : ''} id="${containerId}-next">Trang sau →</button>
    </div>
  `;
  const prevBtn = $(`${containerId}-prev`);
  const nextBtn = $(`${containerId}-next`);
  if (prevBtn) prevBtn.onclick = () => onPage(page - 1);
  if (nextBtn) nextBtn.onclick = () => onPage(page + 1);
}

// ==========================================================================
// EVENT BINDINGS & INIT
// ==========================================================================

async function triggerGlobalUndo() {
  try {
    const res = await api('/api/undo', { method: 'POST' });
    toast(res.message, 'success');
    loadDashboard();
    if (state.activeView === 'books') loadBooks();
    if (state.activeView === 'analytics') loadAnalytics();
    if (state.activeView === 'circulation') {
      loadActiveLoans();
      loadWaitQueue();
    }
  } catch (err) {
    toast(err.message, 'warn');
  }
}

document.addEventListener('DOMContentLoaded', () => {
  $('borrowDueDate').value = defaultDueDateISO();

  // Sidebar navigation
  document.querySelectorAll('.nav-item').forEach((btn) => {
    btn.addEventListener('click', () => switchView(btn.dataset.view));
  });

  // Topbar "+ Tạo phiếu mượn"
  $('btnQuickLoan').addEventListener('click', () => {
    switchView('circulation');
    switchCircTab('borrow');
    $('borrowReaderInput').focus();
  });

  $('btnGoReturnFromDash').addEventListener('click', () => {
    switchView('circulation');
    switchCircTab('return');
  });

  // Global Undo buttons
  $('btnGlobalUndo').addEventListener('click', triggerGlobalUndo);
  $('btnUndoFromPanel').addEventListener('click', triggerGlobalUndo);

  // Dashboard chart toggle
  document.querySelectorAll('#chartPeriodToggle .seg-btn').forEach((btn) => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('#chartPeriodToggle .seg-btn').forEach((b) => b.classList.remove('active'));
      btn.classList.add('active');
      state.chartPeriod = btn.dataset.period;
      renderBorrowChart();
    });
  });

  // Global Quick Search
  const gsInput = $('globalSearchInput');
  const gsDrop = $('quickSearchDropdown');
  gsInput.addEventListener(
    'input',
    debounce(async () => {
      const q = gsInput.value.trim();
      if (!q) {
        gsDrop.classList.add('hidden');
        return;
      }
      try {
        const data = await api(`/api/quick-search?q=${encodeURIComponent(q)}`);
        let html = '';
        if (data.books.length > 0) {
          html += `<div class="qs-section-title"><span>Sách (Binary Search / Prefix)</span><span>${data.elapsedMs} ms</span></div>`;
          html += data.books
            .map(
              (b) => `
              <div class="qs-item" onclick="openBookCopies('${escapeHtml(b.id)}'); document.getElementById('quickSearchDropdown').classList.add('hidden');">
                <div>
                  <div class="qs-item-main">${escapeHtml(b.id)} — ${escapeHtml(b.title)}</div>
                  <div class="qs-item-sub">${escapeHtml(b.author)} • ${escapeHtml(b.shelf)}</div>
                </div>
                ${bookStatusBadge(b.status)}
              </div>
            `
            )
            .join('');
        }
        if (data.readers.length > 0) {
          html += `<div class="qs-section-title"><span>Độc giả (Hash Table O(1))</span><span>${data.elapsedMs} ms</span></div>`;
          html += data.readers
            .map(
              (r) => `
              <div class="qs-item" onclick="openReaderDrawer('${escapeHtml(r.id)}'); document.getElementById('quickSearchDropdown').classList.add('hidden');">
                <div>
                  <div class="qs-item-main">${escapeHtml(r.id)} — ${escapeHtml(r.fullName)}</div>
                  <div class="qs-item-sub">${escapeHtml(r.className)} • Đang mượn ${r.borrowedCount}/${r.maxBorrow}</div>
                </div>
                ${readerStatusBadge(r.status)}
              </div>
            `
            )
            .join('');
        }
        if (!html) {
          html = `<div class="empty-cell">Không tìm thấy sách hoặc độc giả khớp "${escapeHtml(q)}" (${data.elapsedMs} ms)</div>`;
        }
        gsDrop.innerHTML = html;
        gsDrop.classList.remove('hidden');
      } catch (e) {
        console.error(e);
      }
    }, 200)
  );
  document.addEventListener('click', (e) => {
    if (!e.target.closest('.topbar-search-wrap')) gsDrop.classList.add('hidden');
  });

  // Circulation tabs & actions
  document.querySelectorAll('.tab-btn').forEach((btn) => {
    btn.addEventListener('click', () => switchCircTab(btn.dataset.circTab));
  });

  $('btnLookupReader').addEventListener('click', () => lookupBorrowReader());
  $('borrowReaderInput').addEventListener('keydown', (e) => {
    if (e.key === 'Enter') lookupBorrowReader();
  });
  document.querySelectorAll('[data-fill-reader]').forEach((btn) => {
    btn.addEventListener('click', () => lookupBorrowReader(btn.dataset.fillReader));
  });

  $('btnAddBookToCart').addEventListener('click', () => addBookToBorrowCart());
  $('borrowBookInput').addEventListener('keydown', (e) => {
    if (e.key === 'Enter') addBookToBorrowCart();
  });
  $('borrowBookInput').addEventListener(
    'input',
    debounce(async () => {
      const q = $('borrowBookInput').value.trim();
      const box = $('borrowBookSuggest');
      if (q.length < 2) {
        box.classList.add('hidden');
        return;
      }
      try {
        const data = await api(`/api/quick-search?q=${encodeURIComponent(q)}`);
        if (data.books.length === 0) {
          box.classList.add('hidden');
          return;
        }
        box.innerHTML = data.books
          .map(
            (b) => `
            <div class="suggest-item" onclick="addBookToBorrowCart('${escapeHtml(b.id)}')">
              <div><strong>${escapeHtml(b.id)}</strong> — ${escapeHtml(b.title)}</div>
              <span class="badge ${b.available > 0 ? 'badge-green' : 'badge-red'}">${b.available}/${b.quantity}</span>
            </div>
          `
          )
          .join('');
        box.classList.remove('hidden');
      } catch (e) {}
    }, 200)
  );

  $('btnConfirmBorrow').addEventListener('click', confirmBorrow);
  $('btnExecuteReturn').addEventListener('click', () => executeReturn());
  $('returnSearchInput').addEventListener('keydown', (e) => {
    if (e.key === 'Enter') executeReturn();
  });

  $('btnServeNextQueue').addEventListener('click', async () => {
    try {
      const res = await api('/api/queue/serve', { method: 'POST', body: JSON.stringify({ mode: 'next' }) });
      toast(res.message, res.served > 0 ? 'success' : 'warn');
      loadWaitQueue();
      loadDashboard();
    } catch (err) {
      toast(err.message, 'error');
    }
  });

  $('btnServeAllQueue').addEventListener('click', async () => {
    try {
      const res = await api('/api/queue/serve', { method: 'POST', body: JSON.stringify({ mode: 'all' }) });
      toast(res.message, res.served > 0 ? 'success' : 'warn');
      loadWaitQueue();
      loadDashboard();
    } catch (err) {
      toast(err.message, 'error');
    }
  });

  // Books filters
  const reloadBooks = debounce(() => {
    state.booksQuery.q = $('bookSearchInput').value.trim();
    state.booksQuery.mode = $('bookSearchMode').value;
    state.booksQuery.category = $('bookCategoryFilter').value;
    state.booksQuery.status = $('bookStatusFilter').value;
    const [sb, so] = $('bookSortSelect').value.split(':');
    state.booksQuery.sortBy = sb;
    state.booksQuery.sortOrder = so;
    state.booksQuery.page = 1;
    loadBooks();
  }, 220);

  $('bookSearchInput').addEventListener('input', reloadBooks);
  $('bookSearchMode').addEventListener('change', reloadBooks);
  $('bookCategoryFilter').addEventListener('change', reloadBooks);
  $('bookStatusFilter').addEventListener('change', reloadBooks);
  $('bookSortSelect').addEventListener('change', reloadBooks);

  $('btnOpenAddBook').addEventListener('click', () => {
    $('bfMode').value = 'add';
    $('bookFormTitle').textContent = 'Thêm đầu sách mới';
    $('bookForm').reset();
    $('bfId').disabled = false;
    $('bfYear').value = 2025;
    $('bfQuantity').value = 5;
    $('bookFormModal').classList.remove('hidden');
  });

  $('bookForm').addEventListener('submit', async (e) => {
    e.preventDefault();
    const mode = $('bfMode').value;
    const payload = {
      id: $('bfId').value.trim(),
      title: $('bfTitle').value.trim(),
      author: $('bfAuthor').value.trim(),
      category: $('bfCategory').value,
      pubYear: Number($('bfYear').value),
      quantity: Number($('bfQuantity').value),
    };
    try {
      const res =
        mode === 'add'
          ? await api('/api/books', { method: 'POST', body: JSON.stringify(payload) })
          : await api(`/api/books/${encodeURIComponent(payload.id)}`, { method: 'PUT', body: JSON.stringify(payload) });
      toast(res.message, 'success');
      $('bookFormModal').classList.add('hidden');
      loadBooks();
      loadDashboard();
    } catch (err) {
      toast(err.message, 'error');
    }
  });

  // Readers filters & create
  const reloadReaders = debounce(() => {
    state.readersQuery.q = $('readerSearchInput').value.trim();
    state.readersQuery.status = $('readerStatusFilter').value;
    state.readersQuery.page = 1;
    loadReaders();
  }, 220);

  $('readerSearchInput').addEventListener('input', reloadReaders);
  $('readerStatusFilter').addEventListener('change', reloadReaders);

  $('btnOpenAddReader').addEventListener('click', () => {
    $('readerForm').reset();
    $('readerFormModal').classList.remove('hidden');
  });

  $('readerForm').addEventListener('submit', async (e) => {
    e.preventDefault();
    const payload = {
      id: $('rfId').value.trim(),
      fullName: $('rfName').value.trim(),
      className: $('rfClass').value.trim(),
      phone: $('rfPhone').value.trim(),
    };
    try {
      const res = await api('/api/readers', { method: 'POST', body: JSON.stringify(payload) });
      toast(res.message, 'success');
      $('readerFormModal').classList.add('hidden');
      loadReaders();
      loadDashboard();
    } catch (err) {
      toast(err.message, 'error');
    }
  });

  // Analytics controls
  $('topKSelect').addEventListener('change', loadAnalytics);
  $('btnAddCategory').addEventListener('click', async () => {
    const parentName = prompt('Nhập tên nhánh cha (VD: Thu Vien, Cong Nghe Thong Tin, Khoa Hoc Tu Nhien, Ky Thuat):', 'Cong Nghe Thong Tin');
    if (!parentName) return;
    const childName = prompt('Nhập tên thể loại con mới:');
    if (!childName) return;
    try {
      const res = await api('/api/categories', { method: 'POST', body: JSON.stringify({ parentName, childName }) });
      toast(res.message, 'success');
      loadCategories();
      loadAnalytics();
    } catch (err) {
      toast(err.message, 'error');
    }
  });

  // Modal & Drawer close handlers
  document.querySelectorAll('[data-close-modal]').forEach((btn) => {
    btn.addEventListener('click', () => $(btn.dataset.closeModal).classList.add('hidden'));
  });
  $('btnCloseDrawer').addEventListener('click', () => $('readerDrawerOverlay').classList.add('hidden'));
  $('readerDrawerOverlay').addEventListener('click', (e) => {
    if (e.target === $('readerDrawerOverlay')) $('readerDrawerOverlay').classList.add('hidden');
  });

  // Initial load
  loadCategories();
  loadDashboard();
});
