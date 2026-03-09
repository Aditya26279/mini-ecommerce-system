/*
 * cart.h — Shopping cart data model and prototypes
 * Mini E-Commerce System
 */

#ifndef CART_H
#define CART_H

#include "common.h"
#include "product.h"

/* ────────────────────────────────────────────────
   Cart Item Struct
   ──────────────────────────────────────────────── */
typedef struct {
    int    product_id;
    char   product_name[MAX_NAME_LEN];
    double unit_price;
    int    quantity;
} CartItem;

/* ────────────────────────────────────────────────
   Cart Struct
   ──────────────────────────────────────────────── */
typedef struct {
    int      user_id;
    CartItem items[MAX_CART_ITEMS];
    int      item_count;
    double   total;
} Cart;

/* ────────────────────────────────────────────────
   Cart Prototypes
   ──────────────────────────────────────────────── */

/* Load the cart for a user (from file); returns EC_OK */
int  cart_load(int user_id, Cart *out);

/* Save the cart for a user (to file); returns EC_OK */
int  cart_save(const Cart *cart);

/* Add a product (by id) with quantity; returns EC_OK or EC_NOT_FOUND */
int  cart_add_item(Cart *cart, int product_id, int quantity);

/* Remove or reduce a product from cart; returns EC_OK or EC_NOT_FOUND */
int  cart_remove_item(Cart *cart, int product_id, int quantity);

/* Clear all items from a cart */
void cart_clear(Cart *cart);

/* Recalculate the total field on the cart */
void cart_recalculate_total(Cart *cart);

/* Print the cart contents */
void cart_print(const Cart *cart);

#endif /* CART_H */
