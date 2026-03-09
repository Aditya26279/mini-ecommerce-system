/*
 * order.h — Order data model and prototypes
 * Mini E-Commerce System
 */

#ifndef ORDER_H
#define ORDER_H

#include "common.h"
#include "cart.h"

/* ────────────────────────────────────────────────
   Order Status Constants
   ──────────────────────────────────────────────── */
#define ORDER_STATUS_PENDING    0
#define ORDER_STATUS_CONFIRMED  1
#define ORDER_STATUS_SHIPPED    2
#define ORDER_STATUS_DELIVERED  3
#define ORDER_STATUS_CANCELLED  4

/* ────────────────────────────────────────────────
   Order Item Struct (snapshot of cart item at checkout)
   ──────────────────────────────────────────────── */
typedef struct {
    int    product_id;
    char   product_name[MAX_NAME_LEN];
    double unit_price;
    int    quantity;
    double subtotal;
} OrderItem;

/* ────────────────────────────────────────────────
   Order Struct
   ──────────────────────────────────────────────── */
typedef struct {
    int       id;
    int       user_id;
    OrderItem items[MAX_ORDER_ITEMS];
    int       item_count;
    double    total;
    int       status;            /* ORDER_STATUS_* */
    char      shipping_address[MAX_ADDRESS_LEN];
    char      created_at[32];   /* ISO timestamp string */
} Order;

/* ────────────────────────────────────────────────
   Order Prototypes
   ──────────────────────────────────────────────── */

/* Place an order from a Cart; clears the cart on success */
int  order_place(int user_id, const Cart *cart,
                 const char *shipping_address, Order *out);

/* Get a single order by id; returns EC_OK or EC_NOT_FOUND */
int  order_get_by_id(int id, Order *out);

/* List orders for a user; fills array, returns count */
int  order_list_by_user(int user_id, Order *out, int max_count);

/* Update order status; returns EC_OK or EC_NOT_FOUND */
int  order_update_status(int order_id, int new_status);

/* Convert status integer to readable string */
const char *order_status_str(int status);

/* Print order details */
void order_print(const Order *o);

#endif /* ORDER_H */
