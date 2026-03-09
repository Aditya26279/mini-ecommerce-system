/*
 * cart.c — Shopping cart management using SQLite (Phase 2)
 * Mini E-Commerce System
 *
 * Cart items are stored in the `cart_items` table.
 * The Cart struct is still used as an in-memory representation —
 * cart_load() populates it from DB and cart_save() writes it back.
 */

#include "../include/cart.h"
#include "../include/db.h"
#include <stdio.h>
#include <string.h>

/* ─── Load / Save ─────────────────────────────────────────────── */

int cart_load(int user_id, Cart *out) {
    if (!out) return EC_INVALID_ARGS;
    memset(out, 0, sizeof(Cart));
    out->user_id = user_id;

    sqlite3_stmt *stmt;
    const char *sql =
        "SELECT ci.product_id, p.name, p.price, ci.quantity"
        " FROM cart_items ci"
        " JOIN products p ON p.id = ci.product_id"
        " WHERE ci.user_id = ? AND p.is_active = 1"
        " ORDER BY ci.id;";

    if (sqlite3_prepare_v2(db_handle(), sql, -1, &stmt, NULL) != SQLITE_OK) {
        db_print_error("cart_load"); return EC_ERROR;
    }
    sqlite3_bind_int(stmt, 1, user_id);

    int count = 0;
    while (count < MAX_CART_ITEMS && sqlite3_step(stmt) == SQLITE_ROW) {
        CartItem *ci = &out->items[count++];
        ci->product_id = sqlite3_column_int   (stmt, 0);
        const char *nm = (const char *)sqlite3_column_text(stmt, 1);
        SAFE_STRNCPY(ci->product_name, nm ? nm : "", MAX_NAME_LEN);
        ci->unit_price = sqlite3_column_double(stmt, 2);
        ci->quantity   = sqlite3_column_int   (stmt, 3);
    }
    sqlite3_finalize(stmt);
    out->item_count = count;
    cart_recalculate_total(out);
    return EC_OK;
}

int cart_save(const Cart *cart) {
    if (!cart) return EC_INVALID_ARGS;

    sqlite3 *db = db_handle();

    /* Delete existing rows for this user */
    sqlite3_stmt *del;
    sqlite3_prepare_v2(db, "DELETE FROM cart_items WHERE user_id=?;", -1, &del, NULL);
    sqlite3_bind_int(del, 1, cart->user_id);
    sqlite3_step(del);
    sqlite3_finalize(del);

    /* Re-insert all current items */
    const char *ins =
        "INSERT INTO cart_items (user_id, product_id, quantity) VALUES (?, ?, ?);";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, ins, -1, &stmt, NULL) != SQLITE_OK) {
        db_print_error("cart_save:prepare"); return EC_ERROR;
    }

    for (int i = 0; i < cart->item_count; i++) {
        sqlite3_reset(stmt);
        sqlite3_bind_int(stmt, 1, cart->user_id);
        sqlite3_bind_int(stmt, 2, cart->items[i].product_id);
        sqlite3_bind_int(stmt, 3, cart->items[i].quantity);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            db_print_error("cart_save:insert");
        }
    }
    sqlite3_finalize(stmt);
    return EC_OK;
}

/* ─── Operations ──────────────────────────────────────────────── */

int cart_add_item(Cart *cart, int product_id, int quantity) {
    if (!cart || quantity <= 0) return EC_INVALID_ARGS;

    Product p;
    if (product_get_by_id(product_id, &p) != EC_OK) return EC_NOT_FOUND;
    if (p.stock < quantity) {
        fprintf(stderr, "[cart_add_item] Insufficient stock for product %d\n", product_id);
        return EC_ERROR;
    }

    /* Existing item? */
    for (int i = 0; i < cart->item_count; i++) {
        if (cart->items[i].product_id == product_id) {
            cart->items[i].quantity += quantity;
            cart_recalculate_total(cart);
            cart_save(cart);
            return EC_OK;
        }
    }

    if (cart->item_count >= MAX_CART_ITEMS) return EC_ERROR;
    CartItem *ci = &cart->items[cart->item_count++];
    ci->product_id = product_id;
    ci->unit_price = p.price;
    ci->quantity   = quantity;
    SAFE_STRNCPY(ci->product_name, p.name, MAX_NAME_LEN);

    cart_recalculate_total(cart);
    cart_save(cart);
    fprintf(stderr, "[cart_add_item] Added %dx %s to cart\n", quantity, p.name);
    return EC_OK;
}

int cart_remove_item(Cart *cart, int product_id, int quantity) {
    if (!cart || quantity <= 0) return EC_INVALID_ARGS;

    for (int i = 0; i < cart->item_count; i++) {
        if (cart->items[i].product_id == product_id) {
            cart->items[i].quantity -= quantity;
            if (cart->items[i].quantity <= 0) {
                for (int j = i; j < cart->item_count - 1; j++)
                    cart->items[j] = cart->items[j + 1];
                cart->item_count--;
            }
            cart_recalculate_total(cart);
            cart_save(cart);
            return EC_OK;
        }
    }
    return EC_NOT_FOUND;
}

void cart_clear(Cart *cart) {
    if (!cart) return;
    cart->item_count = 0;
    cart->total      = 0.0;
    cart_save(cart);
}

void cart_recalculate_total(Cart *cart) {
    if (!cart) return;
    cart->total = 0.0;
    for (int i = 0; i < cart->item_count; i++)
        cart->total += cart->items[i].unit_price * cart->items[i].quantity;
}

/* ─── Display ─────────────────────────────────────────────────── */

void cart_print(const Cart *cart) {
    if (!cart || cart->item_count == 0) {
        printf("  (cart is empty)\n"); return;
    }
    printf("\n  Cart for User #%d\n", cart->user_id);
    printf("  %-4s %-24s %10s %6s %12s\n",
           "ID", "Product", "Unit", "Qty", "Subtotal");
    printf("  %-4s %-24s %10s %6s %12s\n",
           "----", "------------------------", "----------", "------", "------------");
    for (int i = 0; i < cart->item_count; i++) {
        const CartItem *ci = &cart->items[i];
        printf("  %-4d %-24.24s %10.2f %6d %12.2f\n",
               ci->product_id, ci->product_name,
               ci->unit_price, ci->quantity,
               ci->unit_price * ci->quantity);
    }
    printf("  %50s %12.2f\n", "TOTAL:", cart->total);
    printf("\n");
}
