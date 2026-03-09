/* products.js — Home page: product listing, search, filter */

let allProducts = [];
let activeCategory = 'all';

async function initHome() {
    buildNavbar('home');
    await loadProducts();
    setupSearch();
}

async function loadProducts() {
    const grid = document.getElementById('product-grid');
    grid.innerHTML = `<div class="loading"><div class="spinner"></div><span>Loading products...</span></div>`;
    try {
        const res = await ProductsAPI.list();
        allProducts = res.data || [];
        buildCategoryPills(allProducts);
        renderProducts(allProducts);
    } catch (err) {
        grid.innerHTML = `
      <div class="empty-state" style="grid-column:1/-1">
        <div class="empty-state__icon">⚠️</div>
        <h3>Could not load products</h3>
        <p>${err.message}</p>
        <button class="btn btn-primary" onclick="loadProducts()">Try Again</button>
      </div>`;
    }
}

function buildCategoryPills(products) {
    const cats = ['all', ...new Set(products.map(p => p.category).filter(Boolean))];
    const container = document.getElementById('category-pills');
    container.innerHTML = cats.map(c => `
    <button class="pill ${c === 'all' ? 'active' : ''}" onclick="filterByCategory('${c}')">${c === 'all' ? '🌐 All' : getCategoryIcon(c) + ' ' + c}</button>
  `).join('');
}

function filterByCategory(cat) {
    activeCategory = cat;
    document.querySelectorAll('.pill').forEach(el => el.classList.remove('active'));
    event.target.classList.add('active');
    const filtered = cat === 'all' ? allProducts : allProducts.filter(p => p.category === cat);
    renderProducts(filtered);
}

function renderProducts(products) {
    const grid = document.getElementById('product-grid');
    if (!products.length) {
        grid.innerHTML = `
      <div class="empty-state" style="grid-column:1/-1">
        <div class="empty-state__icon">🔍</div>
        <h3>No products found</h3>
        <p>Try a different search or category</p>
      </div>`;
        return;
    }
    grid.innerHTML = products.map(p => createProductCard(p)).join('');
}

function createProductCard(p) {
    const stockLabel = p.stock === 0 ? 'Out of stock' : p.stock < 10 ? `Only ${p.stock} left!` : `${p.stock} in stock`;
    const stockClass = p.stock === 0 ? 'out' : p.stock < 10 ? 'low' : '';
    return `
    <div class="product-card" onclick="window.location.href='product.html?id=${p.id}'">
      <div class="product-card__image-placeholder ${getCategoryClass(p.category)}">
        ${getCategoryIcon(p.category)}
      </div>
      <div class="product-card__body">
        <div class="product-card__category">${p.category || 'General'}</div>
        <div class="product-card__name">${p.name}</div>
        <div class="product-card__price">${formatPrice(p.price)}</div>
        <div class="product-card__stock ${stockClass}">${stockLabel}</div>
        <div class="product-card__actions">
          <button class="btn btn-primary btn-sm" style="flex:1"
            onclick="event.stopPropagation(); addToCartFromHome(${p.id}, '${p.name.replace(/'/g, "\\'")}', ${p.stock})"
            ${p.stock === 0 ? 'disabled' : ''}>
            🛒 Add to Cart
          </button>
          <button class="btn btn-secondary btn-sm"
            onclick="event.stopPropagation(); window.location.href='product.html?id=${p.id}'">
            👁
          </button>
        </div>
      </div>
    </div>`;
}

async function addToCartFromHome(productId, name, stock) {
    if (!Session.isLoggedIn()) {
        showToast('Please login to add items to cart', 'info');
        setTimeout(() => window.location.href = 'auth.html', 1000);
        return;
    }
    if (stock === 0) { showToast('Out of stock', 'error'); return; }
    try {
        await CartAPI.add(productId, 1);
        showToast(`${name} added to cart! 🛒`, 'success');
        updateCartBadge();
    } catch (err) {
        showToast(err.message || 'Failed to add to cart', 'error');
    }
}

function setupSearch() {
    const input = document.getElementById('search-input');
    if (!input) return;
    let timer;
    input.addEventListener('input', () => {
        clearTimeout(timer);
        timer = setTimeout(async () => {
            const q = input.value.trim();
            if (!q) { renderProducts(allProducts); return; }
            try {
                const res = await ProductsAPI.search(q);
                renderProducts(res.data || []);
            } catch { renderProducts([]); }
        }, 350);
    });
}
