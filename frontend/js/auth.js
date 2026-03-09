/* auth.js — Login / Register page */

function initAuth() {
    buildNavbar('auth');
    if (Session.isLoggedIn()) { window.location.href = 'index.html'; return; }
    const params = new URLSearchParams(window.location.search);
    if (params.get('tab') === 'register') switchTab('register');
}

function switchTab(tab) {
    document.getElementById('tab-login').classList.toggle('active', tab === 'login');
    document.getElementById('tab-register').classList.toggle('active', tab === 'register');
    document.getElementById('form-login').style.display = tab === 'login' ? 'block' : 'none';
    document.getElementById('form-register').style.display = tab === 'register' ? 'block' : 'none';
}

async function handleLogin(e) {
    e.preventDefault();
    const btn = e.target.querySelector('button[type=submit]');
    const username = document.getElementById('login-username').value.trim();
    const password = document.getElementById('login-password').value;

    if (!username || !password) { showToast('Please fill in all fields', 'error'); return; }

    btn.disabled = true; btn.textContent = 'Logging in...';
    try {
        const res = await AuthAPI.login({ username, password });
        Session.save(res);
        showToast(`Welcome back, ${res.username}! 👋`, 'success');
        setTimeout(() => {
            const redir = new URLSearchParams(window.location.search).get('redirect') || 'index.html';
            window.location.href = redir;
        }, 600);
    } catch (err) {
        showToast(err.message || 'Login failed', 'error');
        btn.disabled = false; btn.textContent = 'Login';
    }
}

async function handleRegister(e) {
    e.preventDefault();
    const btn = e.target.querySelector('button[type=submit]');
    const username = document.getElementById('reg-username').value.trim();
    const email = document.getElementById('reg-email').value.trim();
    const password = document.getElementById('reg-password').value;
    const address = document.getElementById('reg-address').value.trim();

    if (!username || !email || !password) { showToast('Please fill in all required fields', 'error'); return; }
    if (password.length < 4) { showToast('Password must be at least 4 characters', 'error'); return; }

    btn.disabled = true; btn.textContent = 'Creating account...';
    try {
        await AuthAPI.register({ username, email, password, address });
        showToast('Account created! Please login.', 'success');
        setTimeout(() => switchTab('login'), 800);
        document.getElementById('login-username').value = username;
    } catch (err) {
        showToast(err.message || 'Registration failed', 'error');
    } finally {
        btn.disabled = false; btn.textContent = 'Create Account';
    }
}
