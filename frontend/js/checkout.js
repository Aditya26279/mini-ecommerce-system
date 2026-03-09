/* checkout.js — Checkout & order placement */

let cartTotal = 0;

async function initCheckout() {
    buildNavbar('checkout');
    if (!Session.isLoggedIn()) { window.location.href = 'auth.html?redirect=checkout.html'; return; }

    const user = Session.load();
    if (user.address) document.getElementById('shipping-address').value = user.address;

    try {
        const res = await CartAPI.get();
        const cart = res.data;
        if (!cart || cart.item_count === 0) { window.location.href = 'cart.html'; return; }
        cartTotal = cart.total;
        renderOrderPreview(cart);
    } catch {
        window.location.href = 'cart.html';
    }
}

function renderOrderPreview(cart) {
    const preview = document.getElementById('order-preview');
    const items = cart.items || [];
    preview.innerHTML = `
    <div class="order-summary">
      <h3>Order Summary</h3>
      ${items.map(i => `
        <div class="summary-row">
          <span>${i.product_name} × ${i.quantity}</span>
          <span>${formatPrice(i.subtotal)}</span>
        </div>`).join('')}
      <div class="summary-row"><span>Shipping</span><span style="color:var(--success)">Free 🎉</span></div>
      <div class="summary-row total">
        <span>Total</span><span>${formatPrice(cart.total)}</span>
      </div>
    </div>`;
}

async function handleCheckout(e) {
    e.preventDefault();
    const btn = document.getElementById('place-order-btn');
    const name = document.getElementById('full-name').value.trim();
    const address = document.getElementById('shipping-address').value.trim();
    const city = document.getElementById('city').value.trim();
    const phone = document.getElementById('phone').value.trim();

    if (!name || !address || !city) { showToast('Please fill in all required fields', 'error'); return; }

    const fullAddress = `${name}, ${address}, ${city}${phone ? ', Ph: ' + phone : ''}`;

    btn.disabled = true; btn.textContent = 'Placing order...';
    try {
        const res = await OrdersAPI.place(fullAddress);
        const order = res.data;
        renderSuccess(order);
    } catch (err) {
        showToast(err.message || 'Failed to place order', 'error');
        btn.disabled = false; btn.textContent = 'Place Order';
    }
}

function renderSuccess(order) {
    document.getElementById('checkout-form-section').style.display = 'none';
    document.getElementById('order-preview').style.display = 'none';
    document.getElementById('success-section').style.display = 'block';
    document.getElementById('success-order-id').textContent = '#' + order.id;
    document.getElementById('success-total').textContent = formatPrice(order.total);
    updateCartBadge();
}
