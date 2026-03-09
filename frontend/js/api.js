/* api.js — Central API client + shared utilities */

const API_BASE = '/cgi-bin/api.exe';

/* ── Session ─────────────────────────────────────────────────── */
const Session = {
    save(user) { localStorage.setItem('ec_user', JSON.stringify(user)); },
    load() { try { return JSON.parse(localStorage.getItem('ec_user') || 'null'); } catch { return null; } },
    clear() { localStorage.removeItem('ec_user'); },
    isAdmin() { const u = this.load(); return u && u.role === 1; },
    isLoggedIn() { return !!this.load(); }
};

/* ── Fetch wrapper ───────────────────────────────────────────── */
async function apiRequest(endpoint, method = 'GET', body = null) {
    const opts = { method, headers: { 'Content-Type': 'application/json' } };
    const user = Session.load();
    if (user) opts.headers['X-User-Id'] = String(user.id);
    if (body) opts.body = JSON.stringify(body);
    const res = await fetch(`${API_BASE}${endpoint}`, opts);
    const data = await res.json();
    if (data.status === 'error') throw new Error(data.message || 'API error');
    return data;
}

/* ── API namespaces ──────────────────────────────────────────── */
const ProductsAPI = {
    list: () => apiRequest('/products'),
    getById: id => apiRequest(`/products?id=${id}`),
    search: q => apiRequest(`/products?search=${encodeURIComponent(q)}`),
    add: data => apiRequest('/products', 'POST', data),
    update: (id, data) => apiRequest(`/products?id=${id}`, 'PUT', data),
    delete: id => apiRequest(`/products?id=${id}`, 'DELETE'),
};
const AuthAPI = {
    register: data => apiRequest('/register', 'POST', data),
    login: data => apiRequest('/login', 'POST', data),
};
const CartAPI = {
    get: () => apiRequest('/cart'),
    add: (pid, qty) => apiRequest('/cart', 'POST', { product_id: pid, quantity: qty }),
    remove: (pid, qty) => apiRequest(`/cart?product_id=${pid}&quantity=${qty}`, 'DELETE'),
};
const OrdersAPI = {
    list: () => apiRequest('/orders'),
    getById: id => apiRequest(`/orders?id=${id}`),
    place: addr => apiRequest('/orders', 'POST', { shipping_address: addr }),
};

/* ── Toast notifications ─────────────────────────────────────── */
let toastContainer;
function getToastContainer() {
    if (!toastContainer) {
        toastContainer = document.createElement('div');
        toastContainer.className = 'toast-container';
        document.body.appendChild(toastContainer);
    }
    return toastContainer;
}
function showToast(message, type = 'success') {
    const icons = { success: '✅', error: '❌', info: 'ℹ️' };
    const t = document.createElement('div');
    t.className = `toast toast-${type}`;
    t.innerHTML = `<span class="toast-icon">${icons[type] || '💬'}</span><span>${message}</span>`;
    getToastContainer().appendChild(t);
    requestAnimationFrame(() => { requestAnimationFrame(() => t.classList.add('show')); });
    setTimeout(() => { t.classList.remove('show'); setTimeout(() => t.remove(), 400); }, 3500);
}

/* ── Format helpers ──────────────────────────────────────────── */
function formatPrice(n) { return '$' + Number(n).toFixed(2); }
function getCategoryIcon(cat) {
    const c = (cat || '').toLowerCase();
    if (c.includes('electron')) return '💻';
    if (c.includes('sport')) return '⚽';
    if (c.includes('cloth') || c.includes('fashion')) return '👕';
    if (c.includes('book')) return '📚';
    if (c.includes('home')) return '🏠';
    if (c.includes('beauty')) return '💄';
    if (c.includes('food')) return '🍎';
    return '📦';
}
function getCategoryClass(cat) {
    const c = (cat || '').toLowerCase();
    if (c.includes('electron')) return 'cat-electronics';
    if (c.includes('sport')) return 'cat-sports';
    if (c.includes('cloth') || c.includes('fashion')) return 'cat-clothing';
    if (c.includes('book')) return 'cat-books';
    if (c.includes('home')) return 'cat-home';
    return 'cat-default';
}

/* ── Cart badge ──────────────────────────────────────────────── */
async function updateCartBadge() {
    const badge = document.getElementById('cart-badge');
    if (!badge || !Session.isLoggedIn()) return;
    try {
        const res = await CartAPI.get();
        const count = (res.data && res.data.item_count) || 0;
        badge.textContent = count > 0 ? count : '';
        badge.style.display = count > 0 ? 'flex' : 'none';
    } catch { /* ignore */ }
}

/* ── Navbar builder ──────────────────────────────────────────── */
function buildNavbar(activePage) {
    const user = Session.load();
    const navbar = document.getElementById('navbar');
    if (!navbar) return;

    navbar.innerHTML = `
    <div class="navbar__inner">
      <a href="index.html" class="navbar__logo">🛍 ShopX</a>
      <nav class="navbar__nav">
        <a href="index.html"    ${activePage === 'home' ? 'class="active"' : ''}>Home</a>
        <a href="cart.html"     ${activePage === 'cart' ? 'class="active"' : ''}>Cart</a>
        ${user ? `<a href="orders.html" ${activePage === 'orders' ? 'class="active"' : ''}>My Orders</a>` : ''}
        ${user?.role === 1 ? `<a href="admin.html" ${activePage === 'admin' ? 'class="active"' : ''}>Admin</a>` : ''}
      </nav>
      <div class="navbar__actions">
        <a href="cart.html" class="cart-btn">
          🛒 Cart <span class="cart-badge" id="cart-badge" style="display:none"></span>
        </a>
        ${user
            ? `<button class="btn btn-secondary btn-sm" onclick="logout()">👤 ${user.username} &nbsp;·&nbsp; Logout</button>`
            : `<a href="auth.html" class="btn btn-primary btn-sm">Login / Register</a>`}
      </div>
    </div>`;

    updateCartBadge();
}

function logout() {
    Session.clear();
    showToast('Logged out successfully', 'info');
    setTimeout(() => window.location.href = 'index.html', 700);
}
