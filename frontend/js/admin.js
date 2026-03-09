/* admin.js — Admin dashboard: product & order management */

let editingProduct = null;

async function initAdmin() {
    buildNavbar('admin');
    if (!Session.isLoggedIn() || !Session.isAdmin()) {
        document.getElementById('admin-main').innerHTML = `
      <div class="empty-state">
        <div class="empty-state__icon">🔒</div>
        <h3>Admin Access Required</h3>
        <p>You must be logged in as an administrator.</p>
        <a href="auth.html" class="btn btn-primary">Login</a>
      </div>`;
        return;
    }
    showSection('products');
    await loadStats();
}

async function loadStats() {
    try {
        const res = await ProductsAPI.list();
        document.getElementById('stat-products').textContent = res.count || 0;
    } catch { }
}

function showSection(section) {
    document.querySelectorAll('.admin-nav a').forEach(a => a.classList.remove('active'));
    document.getElementById('nav-' + section)?.classList.add('active');
    if (section === 'products') loadAdminProducts();
    if (section === 'orders') loadAdminOrders();
}

/* ── Products ─────────────────────────────────────────────────── */
async function loadAdminProducts() {
    const main = document.getElementById('admin-main');
    main.innerHTML = `<div class="loading"><div class="spinner"></div></div>`;
    try {
        const res = await ProductsAPI.list();
        const products = res.data || [];
        document.getElementById('stat-products').textContent = products.length;
        main.innerHTML = `
      <div class="section-header">
        <h2 class="section-title">Products <span class="badge badge-primary">${products.length}</span></h2>
        <button class="btn btn-primary" onclick="openProductModal()">+ Add Product</button>
      </div>
      <div class="card">
        <div class="card-body" style="padding:0;overflow-x:auto">
          <table class="data-table">
            <thead>
              <tr><th>ID</th><th>Name</th><th>Category</th><th>Price</th><th>Stock</th><th>Status</th><th>Actions</th></tr>
            </thead>
            <tbody>
              ${products.length ? products.map(p => `
                <tr>
                  <td><span class="badge badge-secondary">#${p.id}</span></td>
                  <td><strong>${p.name}</strong></td>
                  <td>${getCategoryIcon(p.category)} ${p.category}</td>
                  <td style="color:var(--primary);font-weight:700">${formatPrice(p.price)}</td>
                  <td>
                    <span class="badge ${p.stock === 0 ? 'badge-danger' : p.stock < 10 ? 'badge-warning' : 'badge-success'}">
                      ${p.stock} units
                    </span>
                  </td>
                  <td><span class="badge ${p.is_active ? 'badge-success' : 'badge-danger'}">${p.is_active ? 'Active' : 'Hidden'}</span></td>
                  <td style="display:flex;gap:8px">
                    <button class="btn btn-secondary btn-sm" onclick="openProductModal(${JSON.stringify(p).replace(/"/g, '&quot;')})">✏️ Edit</button>
                    <button class="btn btn-danger btn-sm" onclick="deleteProduct(${p.id},'${p.name.replace(/'/g, "\\'")}')">🗑</button>
                  </td>
                </tr>`).join('') : '<tr><td colspan="7" style="text-align:center;padding:40px;color:var(--text-muted)">No products yet</td></tr>'}
            </tbody>
          </table>
        </div>
      </div>`;
    } catch (err) {
        main.innerHTML = `<div class="empty-state"><div class="empty-state__icon">⚠️</div><h3>Error</h3><p>${err.message}</p></div>`;
    }
}

function openProductModal(product = null) {
    editingProduct = product;
    const modal = document.getElementById('product-modal');
    document.getElementById('modal-title').textContent = product ? 'Edit Product' : 'Add Product';
    document.getElementById('p-name').value = product?.name || '';
    document.getElementById('p-category').value = product?.category || '';
    document.getElementById('p-price').value = product?.price || '';
    document.getElementById('p-stock').value = product?.stock || '';
    document.getElementById('p-description').value = product?.description || '';
    document.getElementById('p-image-url').value = product?.image_url || '';
    modal.classList.add('open');
}

function closeProductModal() {
    document.getElementById('product-modal').classList.remove('open');
    editingProduct = null;
}

async function saveProduct(e) {
    e.preventDefault();
    const btn = e.target.querySelector('button[type=submit]');
    const data = {
        name: document.getElementById('p-name').value.trim(),
        category: document.getElementById('p-category').value.trim(),
        price: parseFloat(document.getElementById('p-price').value),
        stock: parseInt(document.getElementById('p-stock').value),
        description: document.getElementById('p-description').value.trim(),
        image_url: document.getElementById('p-image-url').value.trim(),
    };
    if (!data.name || !data.category || isNaN(data.price)) {
        showToast('Name, category and price are required', 'error'); return;
    }
    btn.disabled = true; btn.textContent = 'Saving...';
    try {
        if (editingProduct) await ProductsAPI.update(editingProduct.id, data);
        else await ProductsAPI.add(data);
        showToast(editingProduct ? 'Product updated!' : 'Product added!', 'success');
        closeProductModal();
        await loadAdminProducts();
    } catch (err) {
        showToast(err.message, 'error');
    } finally {
        btn.disabled = false; btn.textContent = 'Save Product';
    }
}

async function deleteProduct(id, name) {
    if (!confirm(`Delete "${name}"? This cannot be undone.`)) return;
    try {
        await ProductsAPI.delete(id);
        showToast(`"${name}" deleted`, 'info');
        await loadAdminProducts();
    } catch (err) {
        showToast(err.message, 'error');
    }
}

/* ── Orders ───────────────────────────────────────────────────── */
async function loadAdminOrders() {
    const main = document.getElementById('admin-main');
    main.innerHTML = `<div class="loading"><div class="spinner"></div></div>`;
    try {
        const res = await OrdersAPI.list();
        const orders = res.data || [];
        main.innerHTML = `
      <div class="section-header">
        <h2 class="section-title">My Orders <span class="badge badge-primary">${orders.length}</span></h2>
      </div>
      <div class="card">
        <div class="card-body" style="padding:0;overflow-x:auto">
          <table class="data-table">
            <thead><tr><th>Order ID</th><th>Date</th><th>Items</th><th>Total</th><th>Status</th><th>Ship To</th></tr></thead>
            <tbody>
              ${orders.length ? orders.map(o => `
                <tr>
                  <td><strong>#${o.id}</strong></td>
                  <td style="color:var(--text-muted);font-size:0.82rem">${o.created_at}</td>
                  <td>${o.items?.length || 0} items</td>
                  <td style="color:var(--primary);font-weight:700">${formatPrice(o.total)}</td>
                  <td><span class="badge badge-${o.status === 1 ? 'success' : o.status === 4 ? 'danger' : 'warning'}">${o.status_label}</span></td>
                  <td style="font-size:0.82rem;max-width:200px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap">${o.shipping_address}</td>
                </tr>`).join('') : '<tr><td colspan="6" style="text-align:center;padding:40px;color:var(--text-muted)">No orders yet</td></tr>'}
            </tbody>
          </table>
        </div>
      </div>`;
    } catch (err) {
        main.innerHTML = `<div class="empty-state"><div class="empty-state__icon">⚠️</div><h3>${err.message}</h3></div>`;
    }
}
