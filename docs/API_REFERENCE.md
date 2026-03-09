# 📡 C/CGI Backend API Reference

This document highlights the endpoint routing and functional constraints parsed by the C application logic located in `src/api.c`.

**Live API Base Path:** `http://localhost/cgi-bin/api.exe`

---

## 🔐 1. Authentication Roles & Headers
The application determines HTTP sessions manually via X-Headers. All secure operations pass an internal check against the requesting User ID.

> **Header Identifier:**
> `X-User-Id: <user_id>`

---

## 🙍 2. Users Endpoint

### `POST /register`
Generates a new user database row hash. **The very first user created receives default standard Admin (Role ID: 1) access status flags.**
- **Route Prefix**: `/register`
- **Method**: `POST`
- **Request Parameters**:
```json
{
  "username": "User",
  "email": "user@example.com",
  "password": "hashed_passwords_only"
}
```
- **Response Shape:** `{ "status": "ok", "message": "Registered successfully", "data": { "id": 7, "role": 0 } }`

### `POST /login`
Returns integer associations tied to the requested username & password combination for mapping subsequent X-User-Id session requests.
- **Route Prefix**: `/login`
- **HTTP Method**: `POST`
- **Request Fields**: `username`, `password`
- **Response Shape:** `{ "status": "ok", "message": "Login successful", "data": { "id": 7, "role": 0 } }`

---

## 🏷️ 3. E-Commerce Products

### `GET /products`
Populates main page grids with any product row where `is_active=1`.
- **Response Format**: List of nested JSON object instances.
```json
{ 
  "status": "ok", 
  "data": [ 
    { "id": 1, "name": "Laptop", "price": 1050.25, "stock": 50 } 
  ] 
}
```

### `GET /products?id=<int>`
Filters product queries to exact matched primary keys.

### `POST /products`
**ADMIN ROLE REQUIRED (`role=1`)**
Restricted capability to append new products to the core SQLite catalog table.
- **Headers Needed:** `X-User-Id: <admin_id>`
- **Fields Expected:** `name`, `description`, `category`, `price`, `stock`, `image_url`

### `PUT /products`
**ADMIN ROLE REQUIRED (`role=1`)**
Updates existing product information variables explicitly mapped to ID keys.
- **Headers Needed:** `X-User-Id: <admin_id>`
- **Fields Expected:** `id`, `price`, `stock`, `name`, `category` (etc)

### `DELETE /products?id=<int>`
**ADMIN ROLE REQUIRED (`role=1`)**
Invokes a soft delete flipping the SQLite database column flag parameter `is_active` to 0.

---

## 🛒 4. The Shopping Cart

### `GET /cart`
Identifies the persisted shopping cart schema currently owned by the authenticated customer.
- **Headers Required:** `X-User-Id: <customer_id>`
- **Response Elements:** Total active items, overall price sum calculation, iterated list containing individual IDs and per item quantities.
```json
{
  "status": "ok",
  "data": {
    "item_count": 1,
    "total": 1050.25,
    "items": [ ]
  }
}
```

### `POST /cart`
Creates or increments a shopping item node relative to a given product mapping table.
- **Headers Required:** `X-User-Id: <customer_id>`
- **Body Fields Expected:** `product_id`, `quantity`

### `DELETE /cart`
Decrements quantitative item cart counts until 0, at which point the memory map string removes the association string completely.
- **Headers Required:** `X-User-Id: <customer_id>`
- **Body Fields Expected:** `product_id`, `quantity`

---

## 📦 5. Orders & Logistics

### `POST /orders`
Migrates all current user cart parameters into a read-only unmodifiable `orders` table. Decrements total global available product `stock` concurrently. Clears out all cart schemas completely.
- **Headers Required:** `X-User-Id: <customer_id>`
- **Request Fields Expected:** `shipping_address`

### `GET /orders`
Fetches past order timestamps and global cost calculation schemas for simple user-history rendering sequences.
- **Headers Required:** `X-User-Id: <customer_id>`
