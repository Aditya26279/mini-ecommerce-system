# 🛒 Mini E-Commerce System

A full-stack e-commerce system built entirely from scratch with a **C Backend (CGI API)**, **SQLite3 Database**, and **Vanilla Web Technologies** (HTML, CSS3, JavaScript). 

This project explores what it's like to build a web application using system-level languages, custom JSON serializers, and lightweight executable APIs underneath a gorgeous modern frontend UI.

---

## 🔥 Features
- **Extremely Fast CGI Executable Engine:** Powered by a pure C executable (`api.exe`) that receives requests directly via CGI protocol variables.
- **Embedded SQLite3 WAL:** Uses a SQLite database with WAL enabled for optimal concurrent reads and writes.
- **Pure Vanilla Web UI:** A vibrant glassmorphism dark-theme dashboard entirely built without external UI frameworks like Tailwind or React.
- **Full E2E Python Test Suite:** Python 3 testing harness seamlessly testing registration, login, admin rights, payloads, product listings, and checkout pipelines.

## 🛠 Tech Stack

| Layer | Technology |
|-------|-----------|
| **Core Logic** | Pure C (structs, headers, HTTP string parsing) |
| **Database** | SQLite3 via standard C libraries |
| **API Boundary** | C CGI (`stdin`/`stdout` pipelines under XAMPP Apache) |
| **Frontend** | HTML5, CSS3, Vanilla JS Web APIs |

---

## 📂 Project Structure

```
Mini E-Commerce System/
├── backend/
│   ├── include/          ← C header files (.h)
│   ├── src/              ← Core C source files (.c): db, api, json, users, products, cart, order
│   ├── lib/              ← SQLite3 source files
│   ├── build.bat         ← Batch script to compile the API core via MinGW GCC
│   ├── test_e2e.py       ← End-To-End HTTP python validation scripts
│   └── apache_cgi.conf   ← The Apache .conf override mapping the API & frontend
├── frontend/             ← Single-page application logic layout
│   ├── css/style.css     ← Premium dark glassmorphism theme logic
│   ├── js/               ← Vanilla JS endpoints mapping to /ecommerce requests
│   ├── index.html        ← The primary app layout
│   └── *.html            ← Sub-component UI files
├── docs/                 ← Documentation files
│   ├── API_REFERENCE.md  ← Detailed backend API route definitions
│   └── USER_GUIDE.md     ← Build and manual execution steps
└── README.md             ← This file
```

## 📖 Next Steps

To compile the application, deploy it locally, and start interacting with it, please jump straight into the **[User Guide](docs/USER_GUIDE.md)**.

For a comprehensive layout of the CGI HTTP request structure and parameter constraints, check out the **[API Reference](docs/API_REFERENCE.md)**.
# mini-ecommerce-system
