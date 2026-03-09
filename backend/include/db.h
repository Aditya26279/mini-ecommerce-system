/*
 * db.h — SQLite3 database connection and helper prototypes
 * Mini E-Commerce System — Phase 2
 */

#ifndef DB_H
#define DB_H

#include "../lib/sqlite3.h"
#include "common.h"

/* ────────────────────────────────────────────────
   Database file path
   ──────────────────────────────────────────────── */
#define DB_FILE "data/ecommerce.db"

/* ────────────────────────────────────────────────
   Database Lifecycle
   ──────────────────────────────────────────────── */

/* Open the database and create tables if they don't exist.
   Returns EC_OK on success, EC_ERROR on failure. */
int  db_open(void);

/* Close the database connection. */
void db_close(void);

/* Return the global sqlite3* handle (valid after db_open). */
sqlite3 *db_handle(void);

/* Execute a raw SQL string (no result rows expected).
   Returns EC_OK or EC_ERROR. */
int  db_exec(const char *sql);

/* Print the last SQLite error message to stderr. */
void db_print_error(const char *context);

/* ────────────────────────────────────────────────
   Schema bootstrap
   ──────────────────────────────────────────────── */

/* Create all tables (products, users, orders, order_items).
   Safe to call on an existing database — uses IF NOT EXISTS. */
int db_create_schema(void);

#endif /* DB_H */
