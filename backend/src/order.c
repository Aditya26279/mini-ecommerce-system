/*
 * order.c — Order placement and retrieval using SQLite (Phase 2)
 * Mini E-Commerce System
 */

#include "../include/order.h"
#include "../include/db.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

/* ─── Helpers ─────────────────────────────────────────────────── */

static void timestamp_now(char *buf, int size) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

/* Load order items from order_items table into Order struct */
static void load_order_items(Order *o) {
    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT product_id, product_name, unit_price, quantity, subtotal"
        " FROM order_items WHERE order_id=? ORDER BY id;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK) return;
    sqlite3_bind_int(stmt, 1, o->id);

    int count = 0;
    while (count < MAX_ORDER_ITEMS && sqlite3_step(stmt) == SQLITE_ROW) {
        OrderItem *oi = &o->items[count++];
        oi->product_id = sqlite3_column_int   (stmt, 0);
        const char *nm = (const char *)sqlite3_column_text(stmt, 1);
        SAFE_STRNCPY(oi->product_name, nm ? nm : "", MAX_NAME_LEN);
        oi->unit_price = sqlite3_column_double(stmt, 2);
        oi->quantity   = sqlite3_column_int   (stmt, 3);
        oi->subtotal   = sqlite3_column_double(stmt, 4);
    }
    sqlite3_finalize(stmt);
    o->item_count = count;
}

/* Fill Order from an orders row (no items) */
static void row_to_order_header(sqlite3_stmt *stmt, Order *o) {
    o->id      = sqlite3_column_int   (stmt, 0);
    o->user_id = sqlite3_column_int   (stmt, 1);
    o->total   = sqlite3_column_double(stmt, 2);
    o->status  = sqlite3_column_int   (stmt, 3);
    const char *addr = (const char *)sqlite3_column_text(stmt, 4);
    const char *cat  = (const char *)sqlite3_column_text(stmt, 5);
    SAFE_STRNCPY(o->shipping_address, addr ? addr : "", MAX_ADDRESS_LEN);
    SAFE_STRNCPY(o->created_at,       cat  ? cat  : "", 32);
    o->item_count = 0;
}

/* ─── Order Implementations ───────────────────────────────────── */

int order_place(int user_id, const Cart *cart,
                const char *shipping_address, Order *out) {
    if (!cart || !out || cart->item_count == 0) return EC_INVALID_ARGS;

    sqlite3 *db = db_handle();
    char created_at[32];
    timestamp_now(created_at, sizeof(created_at));

    /* Begin transaction */
    db_exec("BEGIN;");

    /* Insert order header */
    sqlite3_stmt *hdr;
    const char *insert_order =
        "INSERT INTO orders (user_id, total, status, shipping_address, created_at)"
        " VALUES (?, ?, ?, ?, ?);";

    if (sqlite3_prepare_v2(db, insert_order, -1, &hdr, NULL) != SQLITE_OK) {
        db_exec("ROLLBACK;"); return EC_ERROR;
    }
    sqlite3_bind_int   (hdr, 1, user_id);
    sqlite3_bind_double(hdr, 2, cart->total);
    sqlite3_bind_int   (hdr, 3, ORDER_STATUS_CONFIRMED);
    sqlite3_bind_text  (hdr, 4, shipping_address ? shipping_address : "", -1, SQLITE_STATIC);
    sqlite3_bind_text  (hdr, 5, created_at, -1, SQLITE_STATIC);

    if (sqlite3_step(hdr) != SQLITE_DONE) {
        sqlite3_finalize(hdr); db_exec("ROLLBACK;"); return EC_ERROR;
    }
    int order_id = (int)sqlite3_last_insert_rowid(db);
    sqlite3_finalize(hdr);

    /* Insert order items */
    const char *insert_item =
        "INSERT INTO order_items (order_id, product_id, product_name, unit_price, quantity, subtotal)"
        " VALUES (?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *itm;
    if (sqlite3_prepare_v2(db, insert_item, -1, &itm, NULL) != SQLITE_OK) {
        db_exec("ROLLBACK;"); return EC_ERROR;
    }
    for (int i = 0; i < cart->item_count; i++) {
        const CartItem *ci = &cart->items[i];
        double sub = ci->unit_price * ci->quantity;
        sqlite3_reset(itm);
        sqlite3_bind_int   (itm, 1, order_id);
        sqlite3_bind_int   (itm, 2, ci->product_id);
        sqlite3_bind_text  (itm, 3, ci->product_name, -1, SQLITE_STATIC);
        sqlite3_bind_double(itm, 4, ci->unit_price);
        sqlite3_bind_int   (itm, 5, ci->quantity);
        sqlite3_bind_double(itm, 6, sub);
        sqlite3_step(itm);
    }
    sqlite3_finalize(itm);

    /* Decrement product stock for each item */
    sqlite3_stmt *upd_stock;
    sqlite3_prepare_v2(db,
        "UPDATE products SET stock = stock - ? WHERE id = ? AND stock >= ?;",
        -1, &upd_stock, NULL);
    for (int i = 0; i < cart->item_count; i++) {
        sqlite3_reset(upd_stock);
        sqlite3_bind_int(upd_stock, 1, cart->items[i].quantity);
        sqlite3_bind_int(upd_stock, 2, cart->items[i].product_id);
        sqlite3_bind_int(upd_stock, 3, cart->items[i].quantity);
        sqlite3_step(upd_stock);
    }
    sqlite3_finalize(upd_stock);

    db_exec("COMMIT;");

    /* Build output Order */
    memset(out, 0, sizeof(Order));
    out->id     = order_id;
    out->user_id = user_id;
    out->total  = cart->total;
    out->status = ORDER_STATUS_CONFIRMED;
    SAFE_STRNCPY(out->shipping_address, shipping_address ? shipping_address : "", MAX_ADDRESS_LEN);
    SAFE_STRNCPY(out->created_at, created_at, 32);
    out->item_count = cart->item_count;
    for (int i = 0; i < cart->item_count; i++) {
        OrderItem *oi = &out->items[i];
        oi->product_id = cart->items[i].product_id;
        oi->unit_price = cart->items[i].unit_price;
        oi->quantity   = cart->items[i].quantity;
        oi->subtotal   = cart->items[i].unit_price * cart->items[i].quantity;
        SAFE_STRNCPY(oi->product_name, cart->items[i].product_name, MAX_NAME_LEN);
    }

    fprintf(stderr, "[order_place] Order #%d placed -- total: $%.2f\n", order_id, cart->total);
    return order_id;
}

int order_get_by_id(int id, Order *out) {
    if (!out) return EC_INVALID_ARGS;

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT id, user_id, total, status, shipping_address, created_at"
        " FROM orders WHERE id=?;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK)
        return EC_ERROR;

    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) row_to_order_header(stmt, out);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_ROW) return EC_NOT_FOUND;
    load_order_items(out);
    return EC_OK;
}

int order_list_by_user(int user_id, Order *out, int max_count) {
    if (!out || max_count <= 0) return 0;

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT id, user_id, total, status, shipping_address, created_at"
        " FROM orders WHERE user_id=? ORDER BY id;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK) return 0;
    sqlite3_bind_int(stmt, 1, user_id);

    int count = 0;
    while (count < max_count && sqlite3_step(stmt) == SQLITE_ROW) {
        row_to_order_header(stmt, &out[count]);
        load_order_items(&out[count]);
        count++;
    }
    sqlite3_finalize(stmt);
    return count;
}

int order_update_status(int order_id, int new_status) {
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db_handle(),
            "UPDATE orders SET status=? WHERE id=?;", -1, &stmt, NULL) != SQLITE_OK)
        return EC_ERROR;

    sqlite3_bind_int(stmt, 1, new_status);
    sqlite3_bind_int(stmt, 2, order_id);
    int rc = sqlite3_step(stmt);
    int changes = sqlite3_changes(db_handle());
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) return EC_ERROR;
    return (changes > 0) ? EC_OK : EC_NOT_FOUND;
}

const char *order_status_str(int status) {
    switch (status) {
        case ORDER_STATUS_PENDING:   return "Pending";
        case ORDER_STATUS_CONFIRMED: return "Confirmed";
        case ORDER_STATUS_SHIPPED:   return "Shipped";
        case ORDER_STATUS_DELIVERED: return "Delivered";
        case ORDER_STATUS_CANCELLED: return "Cancelled";
        default:                     return "Unknown";
    }
}

void order_print(const Order *o) {
    if (!o) return;
    printf("+-  Order #%d ------------------------------------------+\n", o->id);
    printf("|  User     : #%-38d |\n", o->user_id);
    printf("|  Status   : %-40s |\n", order_status_str(o->status));
    printf("|  Date     : %-40s |\n", o->created_at);
    printf("|  Ship to  : %-40.40s |\n", o->shipping_address);
    printf("+----------------------------------------------------------+\n");
    printf("|  %-4s  %-22s  %8s  %6s  %12s |\n",
           "ID", "Product", "Price", "Qty", "Subtotal");
    for (int i = 0; i < o->item_count; i++) {
        const OrderItem *oi = &o->items[i];
        printf("|  %-4d  %-22.22s  %8.2f  %6d  %12.2f |\n",
               oi->product_id, oi->product_name,
               oi->unit_price, oi->quantity, oi->subtotal);
    }
    printf("|%58s  %12.2f |\n", "TOTAL:", o->total);
    printf("+-----------------------------------------------------------+\n");
}
