/* cart.js — Shopping cart page */

let cartData = null;

async function initCart() {
    buildNavbar('cart');
    if (!Session.isLoggedIn()) {
        renderEmptyAuth();
        return;
    }
    await loadCart();
}

async function loadCart() {
    const content = document.getElementById('cart-content');
    content.innerHTML = `<div class="loading"><div class="spinner"></div></div>`;
    try {
        const res = await CartAPI.get();
        cartData = res.data;
        renderCart(cartData);
    } catch (err) {
        content.innerHTML = `<div class="empty-state"><div class="empty-state__icon">⚠️</div><h3>Failed to load cart</h3><p>${err.message}</p></div>`;
    }
}

function renderCart(data) {
    const content = document.getElementById('cart-content');
    if (!data || data.item_count === 0) {
        content.innerHTML = `
      <div class="empty-state">
        <div class="empty-state__icon">🛒</div>
        <h3>Your cart is empty</h3>
        <p>Start shopping to add items to your cart</p>
        <a href="index.html" class="btn btn-primary">Browse Products</a>
      </div>`;
        document.getElementById('cart-sidebar').innerHTML = '';
        return;
    }

    const items = data.items || [];
    content.innerHTML = `
    <div class="card">
      <div class="card-body">
        <h3 style="margin-bottom:8px">Cart Items <span class="badge badge-primary">${data.item_count} items</span></h3>
        <div id="cart-items-list">
          ${items.map(item => renderCartItem(item)).join('')}
        </div>
      </div>
    </div>`;

    document.getElementById('cart-sidebar').innerHTML = `
    <div class="order-summary">
      <h3>Order Summary</h3>
      <div class="summary-row"><span>Items (${data.item_count})</span><span>${formatPrice(data.total)}</span></div>
      <div class="summary-row"><span>Shipping</span><span style="color:var(--success)">Free</span></div>
      <div class="summary-row total"><span>Total</span><span>${formatPrice(data.total)}</span></div>
      <a href="checkout.html" class="btn btn-primary btn-full btn-lg" style="margin-top:20px">
        Proceed to Checkout →
      </a>
      <a href="index.html" class="btn btn-secondary btn-full" style="margin-top:10px">
        Continue Shopping
      </a>
    </div>`;
}

function renderCartItem(item) {
    return `
    <div class="cart-item" id="cart-item-${item.product_id}">
      <div class="cart-item__img ${getCategoryClass('')}">${getCategoryIcon('')}</div>
      <div>
        <div class="cart-item__name">${item.product_name}</div>
        <div class="cart-item__cat">${formatPrice(item.unit_price)} each</div>
      </div>
      <div class="qty-stepper">
        <button onclick="changeQty(${item.product_id}, -1)">−</button>
        <span>${item.quantity}</span>
        <button onclick="changeQty(${item.product_id}, 1)">+</button>
      </div>
      <div style="display:flex;align-items:center;gap:12px">
        <div class="cart-item__price">${formatPrice(item.subtotal)}</div>
        <button class="btn btn-danger btn-sm" onclick="removeItem(${item.product_id})">✕</button>
      </div>
    </div>`;
}

async function changeQty(productId, delta) {
    try {
        if (delta > 0) await CartAPI.add(productId, 1);
        else await CartAPI.remove(productId, 1);
        await loadCart();
        updateCartBadge();
    } catch (err) {
        showToast(err.message, 'error');
    }
}

async function removeItem(productId) {
    try {
        await CartAPI.remove(productId, 999);
        showToast('Item removed from cart', 'info');
        await loadCart();
        updateCartBadge();
    } catch (err) {
        showToast(err.message, 'error');
    }
}

function renderEmptyAuth() {
    document.getElementById('cart-content').innerHTML = `
    <div class="empty-state">
      <div class="empty-state__icon">🔒</div>
      <h3>Login Required</h3>
      <p>Please login to view your cart</p>
      <a href="auth.html" class="btn btn-primary">Login / Register</a>
    </div>`;
}
