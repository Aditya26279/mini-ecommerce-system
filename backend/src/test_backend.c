/*
 * test_backend.c — Automated unit tests for Phase 2 (SQLite backend)
 * Mini E-Commerce System
 */

#include "../include/product.h"
#include "../include/user.h"
#include "../include/cart.h"
#include "../include/order.h"
#include "../include/db.h"
#include <stdio.h>
#include <string.h>

/* ─── Test framework ─────────────────────────────────────────── */
static int tests_run    = 0;
static int tests_passed = 0;
static int tests_failed = 0;

#define CHECK(label, cond) \
    do { \
        tests_run++; \
        printf("  %-56s", label); \
        if (cond) { printf("[ PASS ]\n"); tests_passed++; } \
        else      { printf("[ FAIL ]\n"); tests_failed++;  } \
    } while (0)

/* ─── Cleanup: wipe the test DB ──────────────────────────────── */
static void reset_db(void) {
    db_close();
    remove("data/ecommerce.db");
    remove("data/ecommerce.db-wal");
    remove("data/ecommerce.db-shm");
    db_open();
}

/* ═══ Product Tests ══════════════════════════════════════════════ */
static void test_products(void) {
    printf("\n  [Products]\n");

    Product p1; memset(&p1, 0, sizeof(p1));
    strcpy(p1.name,        "Wireless Headphones");
    strcpy(p1.category,    "Electronics");
    strcpy(p1.description, "Premium noise-cancelling");
    p1.price = 79.99; p1.stock = 50;
    int id1 = product_add(&p1);
    CHECK("product_add returns positive id", id1 > 0);

    Product p2; memset(&p2, 0, sizeof(p2));
    strcpy(p2.name, "Mechanical Keyboard");
    strcpy(p2.category, "Electronics");
    p2.price = 129.99; p2.stock = 30;
    int id2 = product_add(&p2);
    CHECK("product_add increments id", id2 > id1);

    Product p3; memset(&p3, 0, sizeof(p3));
    strcpy(p3.name, "Running Shoes");
    strcpy(p3.category, "Sports");
    p3.price = 59.99; p3.stock = 100;
    int id3 = product_add(&p3);
    CHECK("product_add different category", id3 > 0);

    Product fetched;
    int rc = product_get_by_id(id1, &fetched);
    CHECK("product_get_by_id - found existing",
          rc == EC_OK && strcmp(fetched.name, "Wireless Headphones") == 0);

    rc = product_get_by_id(9999, &fetched);
    CHECK("product_get_by_id - missing id returns EC_NOT_FOUND", rc == EC_NOT_FOUND);

    Product list[20];
    int n = product_list(list, 20);
    CHECK("product_list - returns all active products", n == 3);

    Product results[20];
    int found = product_search("Electronics", results, 20);
    CHECK("product_search - by category 'Electronics'", found == 2);

    found = product_search("shoes", results, 20);
    CHECK("product_search - case-insensitive name match (LIKE)", found == 1);

    found = product_search("xyz_not_here", results, 20);
    CHECK("product_search - no match returns 0", found == 0);

    product_get_by_id(id1, &fetched);
    fetched.price = 89.99; fetched.stock = 45;
    rc = product_update(&fetched);
    CHECK("product_update - returns EC_OK", rc == EC_OK);

    Product updated;
    product_get_by_id(id1, &updated);
    {
        double d = updated.price - 89.99;
        if (d < 0) d = -d;
        CHECK("product_update - price and stock persisted",
              d < 1e-6 && updated.stock == 45);
    }

    rc = product_delete(id3);
    CHECK("product_delete - returns EC_OK", rc == EC_OK);

    n = product_list(list, 20);
    CHECK("product_delete - deleted product excluded from list", n == 2);

    rc = product_get_by_id(id3, &fetched);
    CHECK("product_delete - get_by_id returns EC_NOT_FOUND", rc == EC_NOT_FOUND);

    rc = product_add(NULL);
    CHECK("product_add - NULL input returns error", rc < 0);
}

/* ═══ User Tests ═════════════════════════════════════════════════ */
static void test_users(void) {
    printf("\n  [Users]\n");

    int uid1 = user_register("alice", "alice@shop.com", "pass1234", "123 Main St");
    CHECK("user_register - first user returns positive id", uid1 > 0);

    int uid2 = user_register("bob", "bob@shop.com", "pass5678", "456 Elm Ave");
    CHECK("user_register - second user id > first", uid2 > uid1);

    int dup = user_register("alice", "other@shop.com", "pass1234", "");
    CHECK("user_register - duplicate username returns EC_DUPLICATE", dup == EC_DUPLICATE);

    dup = user_register("charlie", "alice@shop.com", "pass1234", "");
    CHECK("user_register - duplicate email returns EC_DUPLICATE", dup == EC_DUPLICATE);

    User u;
    int rc = user_login("alice", "pass1234", &u);
    CHECK("user_login - correct credentials returns user id", rc == uid1);
    CHECK("user_login - first user is admin", u.role == ROLE_ADMIN);

    User u2;
    user_login("bob", "pass5678", &u2);
    CHECK("user_login - second user is customer", u2.role == ROLE_CUSTOMER);

    rc = user_login("alice", "wrongpass", &u);
    CHECK("user_login - wrong password returns EC_NOT_FOUND", rc == EC_NOT_FOUND);

    rc = user_login("nobody", "pass", &u);
    CHECK("user_login - unknown user returns EC_NOT_FOUND", rc == EC_NOT_FOUND);

    User fetched;
    rc = user_get_by_id(uid1, &fetched);
    CHECK("user_get_by_id - retrieves correct user",
          rc == EC_OK && strcmp(fetched.username, "alice") == 0);

    rc = user_get_by_id(9999, &fetched);
    CHECK("user_get_by_id - missing id returns EC_NOT_FOUND", rc == EC_NOT_FOUND);

    char h1[MAX_PASSWORD_LEN], h2[MAX_PASSWORD_LEN], h3[MAX_PASSWORD_LEN];
    user_hash_password("mypassword", h1, sizeof(h1));
    user_hash_password("mypassword", h2, sizeof(h2));
    user_hash_password("different",  h3, sizeof(h3));
    CHECK("user_hash_password - deterministic", strcmp(h1, h2) == 0);
    CHECK("user_hash_password - different inputs produce different hashes",
          strcmp(h1, h3) != 0);
}

/* ═══ Cart Tests ═════════════════════════════════════════════════ */
static void test_cart(void) {
    printf("\n  [Cart]\n");
    /* Products 1 and 2 (Electronics) are still active from test_products.
       Product 1 was updated to $89.99, stock=45. */

    Cart cart;
    int rc = cart_load(1, &cart);
    CHECK("cart_load - empty cart for new user",
          rc == EC_OK && cart.item_count == 0);

    rc = cart_add_item(&cart, 1, 2);
    CHECK("cart_add_item - add 2 of product 1",
          rc == EC_OK && cart.item_count == 1 && cart.items[0].quantity == 2);

    rc = cart_add_item(&cart, 2, 1);
    CHECK("cart_add_item - add 1 of product 2",
          rc == EC_OK && cart.item_count == 2);

    rc = cart_add_item(&cart, 1, 1);   /* increase existing */
    CHECK("cart_add_item - increase existing item quantity",
          rc == EC_OK && cart.items[0].quantity == 3);

    cart_recalculate_total(&cart);
    double expected = (89.99 * 3.0) + (129.99 * 1.0);
    double diff = cart.total - expected;
    if (diff < 0) diff = -diff;
    CHECK("cart_recalculate_total - correct total", diff < 0.01);

    /* Verify persistence by reloading from DB */
    Cart reloaded;
    cart_load(1, &reloaded);
    CHECK("cart_save and cart_load - items persisted", reloaded.item_count == 2);

    rc = cart_remove_item(&cart, 1, 1);
    CHECK("cart_remove_item - reduce quantity by 1",
          rc == EC_OK && cart.items[0].quantity == 2);

    rc = cart_remove_item(&cart, 2, 99);
    CHECK("cart_remove_item - remove entire item",
          rc == EC_OK && cart.item_count == 1);

    rc = cart_remove_item(&cart, 9999, 1);
    CHECK("cart_remove_item - product not in cart returns EC_NOT_FOUND",
          rc == EC_NOT_FOUND);

    rc = cart_add_item(&cart, 9999, 1);
    CHECK("cart_add_item - missing product returns EC_NOT_FOUND",
          rc == EC_NOT_FOUND);

    cart_clear(&cart);
    CHECK("cart_clear - empties cart",
          cart.item_count == 0 && cart.total == 0.0);
}

/* ═══ Order Tests ════════════════════════════════════════════════ */
static void test_orders(void) {
    printf("\n  [Orders]\n");

    /* Build cart for user 1: 2x product1 ($89.99), 1x product2 ($129.99) */
    Cart c1;
    cart_load(1, &c1);
    cart_add_item(&c1, 1, 2);
    cart_add_item(&c1, 2, 1);
    cart_recalculate_total(&c1);

    Order order;
    int oid = order_place(1, &c1, "123 Main St, Springfield", &order);
    CHECK("order_place - returns positive order id", oid > 0);
    CHECK("order_place - correct item count", order.item_count == 2);

    double expected = (89.99 * 2.0) + (129.99 * 1.0);
    double diff = order.total - expected;
    if (diff < 0) diff = -diff;
    CHECK("order_place - correct total", diff < 0.01);
    CHECK("order_place - status is CONFIRMED",
          order.status == ORDER_STATUS_CONFIRMED);
    CHECK("order_place - shipping address saved",
          strcmp(order.shipping_address, "123 Main St, Springfield") == 0);

    /* Verify stock was decremented */
    Product after_order;
    product_get_by_id(1, &after_order);
    CHECK("order_place - stock decremented (product 1)", after_order.stock == 43);

    Order fetched;
    int rc = order_get_by_id(oid, &fetched);
    CHECK("order_get_by_id - found existing order",
          rc == EC_OK && fetched.id == oid);
    CHECK("order_get_by_id - items loaded",  fetched.item_count == 2);

    rc = order_get_by_id(9999, &fetched);
    CHECK("order_get_by_id - missing id returns EC_NOT_FOUND", rc == EC_NOT_FOUND);

    /* Order from user 2 */
    Cart c2;
    cart_load(2, &c2);
    cart_add_item(&c2, 1, 1);
    int oid2 = order_place(2, &c2, "789 Oak Lane", &order);

    Order list[10];
    int n = order_list_by_user(1, list, 10);
    CHECK("order_list_by_user - user 1 has 1 order", n == 1);
    n = order_list_by_user(2, list, 10);
    CHECK("order_list_by_user - user 2 has 1 order", n == 1);

    rc = order_update_status(oid, ORDER_STATUS_SHIPPED);
    CHECK("order_update_status - returns EC_OK", rc == EC_OK);
    order_get_by_id(oid, &fetched);
    CHECK("order_update_status - status persisted",
          fetched.status == ORDER_STATUS_SHIPPED);

    int labels_ok =
        strcmp(order_status_str(ORDER_STATUS_PENDING),   "Pending")   == 0 &&
        strcmp(order_status_str(ORDER_STATUS_CONFIRMED),  "Confirmed") == 0 &&
        strcmp(order_status_str(ORDER_STATUS_SHIPPED),    "Shipped")   == 0 &&
        strcmp(order_status_str(ORDER_STATUS_DELIVERED),  "Delivered") == 0 &&
        strcmp(order_status_str(ORDER_STATUS_CANCELLED),  "Cancelled") == 0;
    CHECK("order_status_str - all status labels correct", labels_ok);

    Cart empty; cart_load(99, &empty);
    int bad = order_place(99, &empty, "nowhere", &order);
    CHECK("order_place - empty cart returns EC_INVALID_ARGS", bad < 0);

    (void)oid2;
}

/* ─── Main ───────────────────────────────────────────────────── */
int main(void) {
    printf("\n");
    printf("  +===========================================================+\n");
    printf("  |   Mini E-Commerce System -- Phase 2 Unit Tests (SQLite)   |\n");
    printf("  +===========================================================+\n");

    if (db_open() != EC_OK) {
        fprintf(stderr, "  [FATAL] Could not open database.\n");
        return 1;
    }
    printf("  Database: %s\n", DB_FILE);

    reset_db();

    test_products();
    test_users();
    test_cart();
    test_orders();

    db_close();

    printf("\n  ==========================================================\n");
    printf("  Results:  %d tests run, %d passed, %d failed\n",
           tests_run, tests_passed, tests_failed);
    printf("  ==========================================================\n\n");

    return (tests_failed == 0) ? 0 : 1;
}
