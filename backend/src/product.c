/*
 * product.c — Product CRUD using SQLite (Phase 2)
 * Mini E-Commerce System
 */

#include "../include/product.h"
#include "../include/db.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* ─── Helper: fill Product struct from a prepared statement row ── */
static void row_to_product(sqlite3_stmt *stmt, Product *p) {
    p->id        = sqlite3_column_int (stmt, 0);
    p->price     = sqlite3_column_double(stmt, 1);
    p->stock     = sqlite3_column_int (stmt, 2);
    p->is_active = sqlite3_column_int (stmt, 3);

    const char *s;
    s = (const char *)sqlite3_column_text(stmt, 4);
    SAFE_STRNCPY(p->name,        s ? s : "", MAX_NAME_LEN);
    s = (const char *)sqlite3_column_text(stmt, 5);
    SAFE_STRNCPY(p->description, s ? s : "", MAX_DESC_LEN);
    s = (const char *)sqlite3_column_text(stmt, 6);
    SAFE_STRNCPY(p->category,    s ? s : "", MAX_NAME_LEN);
    s = (const char *)sqlite3_column_text(stmt, 7);
    SAFE_STRNCPY(p->image_url,   s ? s : "", MAX_DESC_LEN);
}

/* ─── CRUD ───────────────────────────────────────────────────── */

int product_add(const Product *p) {
    if (!p || p->price < 0 || p->stock < 0) return EC_INVALID_ARGS;

    sqlite3 *db = db_handle();
    const char *sql =
        "INSERT INTO products (name, description, category, price, stock, image_url, is_active)"
        " VALUES (?, ?, ?, ?, ?, ?, 1);";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        db_print_error("product_add"); return EC_ERROR;
    }
    sqlite3_bind_text  (stmt, 1, p->name,        -1, SQLITE_STATIC);
    sqlite3_bind_text  (stmt, 2, p->description, -1, SQLITE_STATIC);
    sqlite3_bind_text  (stmt, 3, p->category,    -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 4, p->price);
    sqlite3_bind_int   (stmt, 5, p->stock);
    sqlite3_bind_text  (stmt, 6, p->image_url,   -1, SQLITE_STATIC);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) { db_print_error("product_add:step"); return EC_ERROR; }

    int new_id = (int)sqlite3_last_insert_rowid(db);
    fprintf(stderr, "[product_add] Added product id=%d: %s\n", new_id, p->name);
    return new_id;
}

int product_get_by_id(int id, Product *out) {
    if (!out) return EC_INVALID_ARGS;

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT id, price, stock, is_active, name, description, category, image_url"
        " FROM products WHERE id=? AND is_active=1;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK)
        return EC_ERROR;

    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) { row_to_product(stmt, out); }
    sqlite3_finalize(stmt);
    return (rc == SQLITE_ROW) ? EC_OK : EC_NOT_FOUND;
}

int product_list(Product *out, int max_count) {
    if (!out || max_count <= 0) return 0;

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT id, price, stock, is_active, name, description, category, image_url"
        " FROM products WHERE is_active=1 ORDER BY id;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK) return 0;

    int count = 0;
    while (count < max_count && sqlite3_step(stmt) == SQLITE_ROW)
        row_to_product(stmt, &out[count++]);

    sqlite3_finalize(stmt);
    return count;
}

int product_search(const char *query, Product *out, int max_count) {
    if (!query || !out || max_count <= 0) return 0;

    /* Build LIKE pattern: %query% */
    char pattern[MAX_NAME_LEN + 2];
    snprintf(pattern, sizeof(pattern), "%%%s%%", query);

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT id, price, stock, is_active, name, description, category, image_url"
        " FROM products"
        " WHERE is_active=1 AND (name LIKE ? OR category LIKE ?)"
        " ORDER BY id;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK) return 0;
    sqlite3_bind_text(stmt, 1, pattern, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, pattern, -1, SQLITE_TRANSIENT);

    int count = 0;
    while (count < max_count && sqlite3_step(stmt) == SQLITE_ROW)
        row_to_product(stmt, &out[count++]);

    sqlite3_finalize(stmt);
    return count;
}

int product_update(const Product *p) {
    if (!p) return EC_INVALID_ARGS;

    sqlite3_stmt *stmt;
    const char *sql =
        "UPDATE products"
        " SET name=?, description=?, category=?, price=?, stock=?, image_url=?"
        " WHERE id=?;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK) {
        db_print_error("product_update"); return EC_ERROR;
    }
    sqlite3_bind_text  (stmt, 1, p->name,        -1, SQLITE_STATIC);
    sqlite3_bind_text  (stmt, 2, p->description, -1, SQLITE_STATIC);
    sqlite3_bind_text  (stmt, 3, p->category,    -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 4, p->price);
    sqlite3_bind_int   (stmt, 5, p->stock);
    sqlite3_bind_text  (stmt, 6, p->image_url,   -1, SQLITE_STATIC);
    sqlite3_bind_int   (stmt, 7, p->id);

    int rc = sqlite3_step(stmt);
    int changes = sqlite3_changes(db_handle());
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) { db_print_error("product_update:step"); return EC_ERROR; }
    if (changes == 0) return EC_NOT_FOUND;

    printf("[product_update] Updated product id=%d\n", p->id);
    return EC_OK;
}

int product_delete(int id) {
    sqlite3_stmt *stmt;
    const char *sql = "UPDATE products SET is_active=0 WHERE id=?;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK)
        return EC_ERROR;

    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    int changes = sqlite3_changes(db_handle());
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) return EC_ERROR;
    return (changes > 0) ? EC_OK : EC_NOT_FOUND;
}

/* ─── Display ─────────────────────────────────────────────────── */

void product_print(const Product *p) {
    if (!p) return;
    printf("+-  Product #%d -----------------------------------------+\n", p->id);
    printf("|  Name     : %-40s |\n", p->name);
    printf("|  Category : %-40s |\n", p->category);
    printf("|  Price    : $%-39.2f |\n", p->price);
    printf("|  Stock    : %-40d |\n", p->stock);
    printf("|  Desc     : %-40.40s |\n", p->description);
    printf("+---------------------------------------------------+\n");
}

void product_print_list(const Product *list, int count) {
    if (count == 0) { printf("  (No products found)\n"); return; }
    printf("\n  %-4s %-24s %-14s %8s %6s\n", "ID", "Name", "Category", "Price", "Stock");
    printf("  %-4s %-24s %-14s %8s %6s\n",
           "----", "------------------------", "--------------", "--------", "------");
    for (int i = 0; i < count; i++) {
        printf("  %-4d %-24.24s %-14.14s %8.2f %6d\n",
               list[i].id, list[i].name, list[i].category,
               list[i].price, list[i].stock);
    }
    printf("\n");
}
