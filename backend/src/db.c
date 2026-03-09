/*
 * db.c — SQLite3 connection management and schema creation
 * Mini E-Commerce System — Phase 2
 */

#include "../include/db.h"
#include <stdio.h>
#include <stdlib.h>

/* ─── Module-level handle ────────────────────────────────────── */
static sqlite3 *g_db = NULL;

/* ─── Lifecycle ──────────────────────────────────────────────── */

int db_open(void) {
    if (g_db) return EC_OK;   /* already open */

    int rc = sqlite3_open(DB_FILE, &g_db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[db_open] Cannot open '%s': %s\n",
                DB_FILE, sqlite3_errmsg(g_db));
        sqlite3_close(g_db);
        g_db = NULL;
        return EC_ERROR;
    }

    /* Enable WAL for better concurrent read performance */
    sqlite3_exec(g_db, "PRAGMA journal_mode=WAL;", NULL, NULL, NULL);
    /* Enforce foreign keys */
    sqlite3_exec(g_db, "PRAGMA foreign_keys=ON;",  NULL, NULL, NULL);

    return db_create_schema();
}

void db_close(void) {
    if (g_db) {
        sqlite3_close(g_db);
        g_db = NULL;
    }
}

sqlite3 *db_handle(void) {
    return g_db;
}

/* ─── Helpers ────────────────────────────────────────────────── */

int db_exec(const char *sql) {
    char *err = NULL;
    int rc = sqlite3_exec(g_db, sql, NULL, NULL, &err);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[db_exec] Error: %s\nSQL: %s\n", err, sql);
        sqlite3_free(err);
        return EC_ERROR;
    }
    return EC_OK;
}

void db_print_error(const char *context) {
    fprintf(stderr, "[%s] SQLite error: %s\n",
            context, g_db ? sqlite3_errmsg(g_db) : "no db handle");
}

/* ─── Schema ─────────────────────────────────────────────────── */

int db_create_schema(void) {
    const char *sql =

    /* ── Products ──────────────────────────────────────────────── */
    "CREATE TABLE IF NOT EXISTS products ("
    "  id          INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  name        TEXT    NOT NULL,"
    "  description TEXT    DEFAULT '',"
    "  category    TEXT    DEFAULT '',"
    "  price       REAL    NOT NULL CHECK(price >= 0),"
    "  stock       INTEGER NOT NULL DEFAULT 0 CHECK(stock >= 0),"
    "  image_url   TEXT    DEFAULT '',"
    "  is_active   INTEGER NOT NULL DEFAULT 1"
    ");"

    /* ── Users ─────────────────────────────────────────────────── */
    "CREATE TABLE IF NOT EXISTS users ("
    "  id            INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  username      TEXT    NOT NULL UNIQUE,"
    "  email         TEXT    NOT NULL UNIQUE,"
    "  password_hash TEXT    NOT NULL,"
    "  address       TEXT    DEFAULT '',"
    "  role          INTEGER NOT NULL DEFAULT 0,"   /* 0=customer,1=admin */
    "  is_active     INTEGER NOT NULL DEFAULT 1"
    ");"

    /* ── Cart items ─────────────────────────────────────────────── */
    "CREATE TABLE IF NOT EXISTS cart_items ("
    "  id          INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  user_id     INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,"
    "  product_id  INTEGER NOT NULL REFERENCES products(id),"
    "  quantity    INTEGER NOT NULL DEFAULT 1 CHECK(quantity > 0),"
    "  UNIQUE(user_id, product_id)"
    ");"

    /* ── Orders ─────────────────────────────────────────────────── */
    "CREATE TABLE IF NOT EXISTS orders ("
    "  id               INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  user_id          INTEGER NOT NULL REFERENCES users(id),"
    "  total            REAL    NOT NULL DEFAULT 0,"
    "  status           INTEGER NOT NULL DEFAULT 0,"
    "  shipping_address TEXT    DEFAULT '',"
    "  created_at       TEXT    NOT NULL"
    ");"

    /* ── Order items ────────────────────────────────────────────── */
    "CREATE TABLE IF NOT EXISTS order_items ("
    "  id           INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  order_id     INTEGER NOT NULL REFERENCES orders(id) ON DELETE CASCADE,"
    "  product_id   INTEGER NOT NULL,"
    "  product_name TEXT    NOT NULL,"
    "  unit_price   REAL    NOT NULL,"
    "  quantity     INTEGER NOT NULL,"
    "  subtotal     REAL    NOT NULL"
    ");";

    return db_exec(sql);
}
