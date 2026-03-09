# User Guide

This guide details how to build the MinGW C CGI executable, set up XAMPP, configure the database location, and run the automated Python Test Harness.

## 📦 Prerequisites
- **XAMPP / Apache**: Running on Windows (the backend relies on standard XAMPP paths for its output binary).
- **MinGW-w64 (GCC)**: Placed in your Windows path. Make sure `gcc` is accessible via command prompt.
- **Python 3.x**: (Optional, but required if you want to run `test_e2e.py`).

---

## 🛠 Setup & Installation

### 1. The Database and the Binary Path

By default, the build script creates the `api.exe` inside your global XAMPP directory:
`C:\xampp\cgi-bin\api.exe`

The `api.exe` engine expects to write its local database files within a subfolder here. **Before proceeding**:
1. Open Windows Explorer.
2. Navigate to `C:\xampp\cgi-bin\`.
3. Create a **new directory** called `data`.
4. Ensure the path `C:\xampp\cgi-bin\data` is fully accessible by Apache.

### 2. Configure Apache Overrides

Open the Apache Configuration File, usually located here:
`C:\xampp\apache\conf\httpd.conf`

Ensure that `mod_cgi.so` and `mod_alias.so` are uncommented:
```apache
LoadModule cgi_module modules/mod_cgi.so
LoadModule alias_module modules/mod_alias.so
```

Scroll to the absolute bottom and insert the following logic blocks:

```apache
# Enable CGI execution in cgi-bin
ScriptAlias /cgi-bin/ "C:/xampp/cgi-bin/"
<Directory "C:/xampp/cgi-bin">
    AllowOverride None
    Options +ExecCGI
    Require all granted
</Directory>

# Map the frontend to /ecommerce
Alias /ecommerce "C:/xampp/htdocs/Projects/Mini E-Commerce System/frontend"
<Directory "C:/xampp/htdocs/Projects/Mini E-Commerce System/frontend">
    Options Indexes FollowSymLinks
    AllowOverride All
    Require all granted
</Directory>
```

Restart Apache from the XAMPP Control Panel.

### 3. Build & Deploy Backend Source

1. Open your Command Prompt / PowerShell.
2. Navigate to the local backend repository path:
```bash
cd "C:\xampp\htdocs\Projects\Mini E-Commerce System\backend"
```
3. Execute the `build.bat` script.
```bash
build.bat
```
4. This script invokes MinGW GCC to compile the core C entities alongside SQLite's amalgamation file. When the executable succeeds, it is seamlessly copied to `C:\xampp\cgi-bin\api.exe`.

### 4. Running the Python Test Automation

Ensure `test_e2e.py` validates the complete integration logic via the live server:
1. Ensure Apache is currently running.
2. In the `backend` directory, run:
```bash
python test_e2e.py
```
3. A successful response will print `15 Passed | 0 Failed`, validating the full authentication, cart persistence, admin privileges, and order executions.

---

## 💻 Exploring the Frontend

1. Navigate to your internet browser.
2. Visit `http://localhost/ecommerce/`.
3. Read the prompt to log in or register. The backend designates **the first user account ever created as an Admin**. Use this account to navigate to the Admin Dashboard and seed the database with product entities!
4. Register another standard user account to assume the role of an online shopper.
