-- schema.sql — Mini E-Commerce System Database Schema
-- Phase 2 — SQLite3
-- This file is for reference only. The schema is created automatically
-- by db_create_schema() in src/db.c when the application first runs.

PRAGMA journal_mode = WAL;
PRAGMA foreign_keys = ON;

-- ── Products ────────────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS products (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    name        TEXT    NOT NULL,
    description TEXT    DEFAULT '',
    category    TEXT    DEFAULT '',
    price       REAL    NOT NULL CHECK(price >= 0),
    stock       INTEGER NOT NULL DEFAULT 0 CHECK(stock >= 0),
    image_url   TEXT    DEFAULT '',
    is_active   INTEGER NOT NULL DEFAULT 1
);

-- ── Users ───────────────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS users (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    username      TEXT    NOT NULL UNIQUE,
    email         TEXT    NOT NULL UNIQUE,
    password_hash TEXT    NOT NULL,         -- FNV-1a hex hash
    address       TEXT    DEFAULT '',
    role          INTEGER NOT NULL DEFAULT 0, -- 0=customer, 1=admin
    is_active     INTEGER NOT NULL DEFAULT 1
);

-- ── Cart Items ──────────────────────────────────────────────────
-- One row per (user, product) pair. Quantity tracked in the row.
CREATE TABLE IF NOT EXISTS cart_items (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id     INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    product_id  INTEGER NOT NULL REFERENCES products(id),
    quantity    INTEGER NOT NULL DEFAULT 1 CHECK(quantity > 0),
    UNIQUE(user_id, product_id)
);

-- ── Orders ──────────────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS orders (
    id               INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id          INTEGER NOT NULL REFERENCES users(id),
    total            REAL    NOT NULL DEFAULT 0,
    status           INTEGER NOT NULL DEFAULT 0,
    -- status: 0=pending, 1=confirmed, 2=shipped, 3=delivered, 4=cancelled
    shipping_address TEXT    DEFAULT '',
    created_at       TEXT    NOT NULL    -- ISO 8601 timestamp
);

-- ── Order Items ─────────────────────────────────────────────────
-- Snapshot of each product at time of purchase (price may change later)
CREATE TABLE IF NOT EXISTS order_items (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    order_id     INTEGER NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    product_id   INTEGER NOT NULL,   -- kept for reference, not FK (product may be deleted)
    product_name TEXT    NOT NULL,   -- snapshot
    unit_price   REAL    NOT NULL,   -- snapshot
    quantity     INTEGER NOT NULL,
    subtotal     REAL    NOT NULL
);

-- ── Indexes ─────────────────────────────────────────────────────
CREATE INDEX IF NOT EXISTS idx_products_category  ON products(category);
CREATE INDEX IF NOT EXISTS idx_cart_items_user    ON cart_items(user_id);
CREATE INDEX IF NOT EXISTS idx_orders_user        ON orders(user_id);
CREATE INDEX IF NOT EXISTS idx_order_items_order  ON order_items(order_id);
