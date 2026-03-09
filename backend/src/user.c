/*
 * user.c — User registration and authentication using SQLite (Phase 2)
 * Mini E-Commerce System
 */

#include "../include/user.h"
#include "../include/db.h"
#include <stdio.h>
#include <string.h>

/* ─── Password Hashing (FNV-1a 32-bit) ───────────────────────── */

void user_hash_password(const char *password, char *out_hash, int out_size) {
    unsigned int hash = 2166136261u;
    const unsigned char *p = (const unsigned char *)password;
    while (*p) {
        hash ^= (unsigned int)(*p++);
        hash *= 16777619u;
    }
    snprintf(out_hash, out_size, "%08x", hash);
}

/* ─── Helper: fill User from row ─────────────────────────────── */
static void row_to_user(sqlite3_stmt *stmt, User *u) {
    u->id        = sqlite3_column_int(stmt, 0);
    u->role      = sqlite3_column_int(stmt, 1);
    u->is_active = sqlite3_column_int(stmt, 2);

    const char *s;
    s = (const char *)sqlite3_column_text(stmt, 3);
    SAFE_STRNCPY(u->username,      s ? s : "", MAX_NAME_LEN);
    s = (const char *)sqlite3_column_text(stmt, 4);
    SAFE_STRNCPY(u->email,         s ? s : "", MAX_EMAIL_LEN);
    s = (const char *)sqlite3_column_text(stmt, 5);
    SAFE_STRNCPY(u->password_hash, s ? s : "", MAX_PASSWORD_LEN);
    s = (const char *)sqlite3_column_text(stmt, 6);
    SAFE_STRNCPY(u->address,       s ? s : "", MAX_ADDRESS_LEN);
}

/* ─── Auth implementations ───────────────────────────────────── */

int user_register(const char *username,
                  const char *email,
                  const char *password,
                  const char *address) {
    if (!username || !email || !password) return EC_INVALID_ARGS;
    if (strlen(username) == 0 || strlen(password) < 4) return EC_INVALID_ARGS;

    sqlite3 *db = db_handle();

    /* Determine role: first user in DB becomes admin */
    int role = ROLE_CUSTOMER;
    {
        sqlite3_stmt *cnt;
        sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM users;", -1, &cnt, NULL);
        if (sqlite3_step(cnt) == SQLITE_ROW && sqlite3_column_int(cnt, 0) == 0)
            role = ROLE_ADMIN;
        sqlite3_finalize(cnt);
    }

    char hash[MAX_PASSWORD_LEN];
    user_hash_password(password, hash, sizeof(hash));

    const char *sql =
        "INSERT INTO users (username, email, password_hash, address, role, is_active)"
        " VALUES (?, ?, ?, ?, ?, 1);";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        db_print_error("user_register"); return EC_ERROR;
    }
    sqlite3_bind_text(stmt, 1, username,      -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, email,         -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, hash,          -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, address ? address : "", -1, SQLITE_STATIC);
    sqlite3_bind_int (stmt, 5, role);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc == SQLITE_CONSTRAINT) return EC_DUPLICATE;
    if (rc != SQLITE_DONE) { db_print_error("user_register:step"); return EC_ERROR; }

    int new_id = (int)sqlite3_last_insert_rowid(db);
    fprintf(stderr, "[user_register] Registered user id=%d: %s (%s)\n",
           new_id, username, role == ROLE_ADMIN ? "admin" : "customer");
    return new_id;
}

int user_login(const char *username, const char *password, User *out) {
    if (!username || !password || !out) return EC_INVALID_ARGS;

    char hash[MAX_PASSWORD_LEN];
    user_hash_password(password, hash, sizeof(hash));

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT id, role, is_active, username, email, password_hash, address"
        " FROM users WHERE username=? AND password_hash=? AND is_active=1;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK)
        return EC_ERROR;

    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, hash,     -1, SQLITE_STATIC);

    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        row_to_user(stmt, out);
        sqlite3_finalize(stmt);
        fprintf(stderr, "[user_login] Login OK: id=%d, role=%s\n",
               out->id, out->role == ROLE_ADMIN ? "admin" : "customer");
        return out->id;
    }
    sqlite3_finalize(stmt);
    return EC_NOT_FOUND;
}

int user_get_by_id(int id, User *out) {
    if (!out) return EC_INVALID_ARGS;

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT id, role, is_active, username, email, password_hash, address"
        " FROM users WHERE id=? AND is_active=1;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK)
        return EC_ERROR;

    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) row_to_user(stmt, out);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_ROW) ? EC_OK : EC_NOT_FOUND;
}

void user_print(const User *u) {
    if (!u) return;
    printf("+-  User #%d ----------------------------------------+\n", u->id);
    printf("|  Username : %-40s |\n", u->username);
    printf("|  Email    : %-40s |\n", u->email);
    printf("|  Role     : %-40s |\n", u->role == ROLE_ADMIN ? "Admin" : "Customer");
    printf("|  Address  : %-40.40s |\n", u->address);
    printf("+---------------------------------------------------+\n");
}
