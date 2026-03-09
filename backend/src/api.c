/*
 * api.c — CGI HTTP API handler (Phase 3)
 * Mini E-Commerce System
 *
 * Deploy:  Copy api.exe to C:/xampp/cgi-bin/api.exe
 * Access:  http://localhost/cgi-bin/api.exe/<resource>
 *
 * Routes (PATH_INFO + REQUEST_METHOD):
 *   GET    /products                - list all products
 *   GET    /products?id=N           - get product by id
 *   GET    /products?search=QUERY   - search products
 *   POST   /products                - add product    [admin]
 *   PUT    /products?id=N           - update product [admin]
 *   DELETE /products?id=N           - delete product [admin]
 *   POST   /register                - register user
 *   POST   /login                   - login
 *   GET    /cart                    - get cart       [auth]
 *   POST   /cart                    - add to cart    [auth]
 *   DELETE /cart?product_id=N&quantity=N - remove    [auth]
 *   GET    /orders                  - list orders    [auth]
 *   GET    /orders?id=N             - get order      [auth]
 *   POST   /orders                  - place order    [auth]
 *
 * Session: pass X-User-Id header (Apache maps to HTTP_X_USER_ID env var)
 *          OR ?uid=N query param for testing with curl/browser.
 */

#include "../include/product.h"
#include "../include/user.h"
#include "../include/cart.h"
#include "../include/order.h"
#include "../include/db.h"
#include "../include/json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ═══════════════════════════════════════════════════════════════
   CGI helpers
   ═══════════════════════════════════════════════════════════════ */

/* URL-decode a percent-encoded string in-place */
static void url_decode(char *dst, const char *src, int dst_size) {
    int i = 0;
    while (*src && i < dst_size - 1) {
        if (*src == '%' && isxdigit((unsigned char)src[1]) && isxdigit((unsigned char)src[2])) {
            char hex[3] = { src[1], src[2], '\0' };
            dst[i++] = (char)strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            dst[i++] = ' '; src++;
        } else {
            dst[i++] = *src++;
        }
    }
    dst[i] = '\0';
}

/* Extract a key's value from query string "k1=v1&k2=v2".
   Returns 1 on found, 0 on not found. */
static int qs_get(const char *qs, const char *key, char *out, int out_size) {
    if (!qs || !key) return 0;
    char needle[128];
    snprintf(needle, sizeof(needle), "%s=", key);
    const char *p = qs;
    while (*p) {
        if (strncmp(p, needle, strlen(needle)) == 0) {
            p += strlen(needle);
            int i = 0;
            while (*p && *p != '&' && i < out_size - 1)
                out[i++] = *p++;
            out[i] = '\0';
            url_decode(out, out, out_size);   /* decode in place */
            return 1;
        }
        while (*p && *p != '&') p++;
        if (*p == '&') p++;
    }
    return 0;
}

static int qs_int(const char *qs, const char *key, int def) {
    char tmp[32];
    return qs_get(qs, key, tmp, sizeof(tmp)) ? atoi(tmp) : def;
}

/* Read stdin up to max_len bytes (for POST body) */
static int read_body(char *buf, int max_len) {
    char *cl_str = getenv("CONTENT_LENGTH");
    if (!cl_str) return 0;
    int cl = atoi(cl_str);
    if (cl <= 0 || cl >= max_len) return 0;
    int n = (int)fread(buf, 1, (size_t)cl, stdin);
    buf[n] = '\0';
    return n;
}

/* ═══════════════════════════════════════════════════════════════
   Minimal JSON body parser — extracts string/int/double values
   from flat {"key":"value",...} bodies.
   Only handles what our API needs (no nesting, no arrays).
   ═══════════════════════════════════════════════════════════════ */

/* Copy the value for `key` from a JSON body string into `out`.
   Returns 1 on success. Only handles string and number literals. */
static int body_get_str(const char *body, const char *key,
                         char *out, int out_size) {
    if (!body || !key) return 0;
    /* Build search token: "key": */
    char needle[128];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *p = strstr(body, needle);
    if (!p) return 0;
    p += strlen(needle);
    while (*p == ' ' || *p == ':') p++;      /* skip : and spaces */

    int i = 0;
    if (*p == '"') {
        p++;                                  /* skip opening " */
        while (*p && *p != '"' && i < out_size - 1) {
            if (*p == '\\') p++;             /* skip escape prefix */
            if (*p) out[i++] = *p++;
        }
    } else {
        /* number / bool / null */
        while (*p && *p != ',' && *p != '}' && i < out_size - 1)
            out[i++] = *p++;
    }
    out[i] = '\0';
    /* trim trailing whitespace */
    while (i > 0 && (out[i-1] == ' ' || out[i-1] == '\r' || out[i-1] == '\n'))
        out[--i] = '\0';
    return (i > 0) ? 1 : 0;
}

static int body_get_int(const char *body, const char *key, int def) {
    char tmp[32];
    return body_get_str(body, key, tmp, sizeof(tmp)) ? atoi(tmp) : def;
}

static double body_get_dbl(const char *body, const char *key, double def) {
    char tmp[32];
    return body_get_str(body, key, tmp, sizeof(tmp)) ? atof(tmp) : def;
}

/* ═══════════════════════════════════════════════════════════════
   HTTP response helpers
   ═══════════════════════════════════════════════════════════════ */

static void send_response(int http_code, const char *json_body) {
    const char *reason = "OK";
    if      (http_code == 201) reason = "Created";
    else if (http_code == 400) reason = "Bad Request";
    else if (http_code == 401) reason = "Unauthorized";
    else if (http_code == 403) reason = "Forbidden";
    else if (http_code == 404) reason = "Not Found";
    else if (http_code == 409) reason = "Conflict";
    else if (http_code == 500) reason = "Internal Server Error";

    printf("Status: %d %s\r\n", http_code, reason);
    printf("Content-Type: application/json\r\n");
    printf("Access-Control-Allow-Origin: *\r\n");
    printf("Access-Control-Allow-Headers: Content-Type, X-User-Id\r\n");
    printf("Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n");
    printf("\r\n");
    if (json_body) printf("%s\n", json_body);
}

static void respond_ok(Json *j) {
    json_obj_end(j);
    send_response(200, json_buf(j));
}

static void respond_created(Json *j) {
    json_obj_end(j);
    send_response(201, json_buf(j));
}

static void respond_error(Json *j, int code, const char *msg) {
    json_error(j, msg);
    send_response(code, json_buf(j));
}

/* ═══════════════════════════════════════════════════════════════
   JSON serialization helpers
   ═══════════════════════════════════════════════════════════════ */

static void product_to_json(Json *j, const Product *p) {
    json_obj_begin(j);
    json_int(j, "id",          p->id);
    json_str(j, "name",        p->name);
    json_str(j, "description", p->description);
    json_str(j, "category",    p->category);
    json_dbl(j, "price",       p->price);
    json_int(j, "stock",       p->stock);
    json_str(j, "image_url",   p->image_url);
    json_int(j, "is_active",   p->is_active);
    json_obj_end(j);
}

static void cart_to_json(Json *j, const Cart *cart) {
    json_obj_begin(j);
    json_int(j, "user_id",    cart->user_id);
    json_int(j, "item_count", cart->item_count);
    json_dbl(j, "total",      cart->total);
    json_key(j, "items"); json_arr_begin(j);
    for (int i = 0; i < cart->item_count; i++) {
        const CartItem *ci = &cart->items[i];
        json_obj_begin(j);
        json_int(j, "product_id",   ci->product_id);
        json_str(j, "product_name", ci->product_name);
        json_dbl(j, "unit_price",   ci->unit_price);
        json_int(j, "quantity",     ci->quantity);
        json_dbl(j, "subtotal",     ci->unit_price * ci->quantity);
        json_obj_end(j);
    }
    json_arr_end(j);
    json_obj_end(j);
}

static void order_to_json(Json *j, const Order *o) {
    json_obj_begin(j);
    json_int(j, "id",               o->id);
    json_int(j, "user_id",          o->user_id);
    json_dbl(j, "total",            o->total);
    json_int(j, "status",           o->status);
    json_str(j, "status_label",     order_status_str(o->status));
    json_str(j, "shipping_address", o->shipping_address);
    json_str(j, "created_at",       o->created_at);
    json_key(j, "items"); json_arr_begin(j);
    for (int i = 0; i < o->item_count; i++) {
        const OrderItem *oi = &o->items[i];
        json_obj_begin(j);
        json_int(j, "product_id",   oi->product_id);
        json_str(j, "product_name", oi->product_name);
        json_dbl(j, "unit_price",   oi->unit_price);
        json_int(j, "quantity",     oi->quantity);
        json_dbl(j, "subtotal",     oi->subtotal);
        json_obj_end(j);
    }
    json_arr_end(j);
    json_obj_end(j);
}

/* ═══════════════════════════════════════════════════════════════
   Route Handlers
   ═══════════════════════════════════════════════════════════════ */

/* GET /products  or  GET /products?id=N  or  ?search=q */
static void handle_get_products(const char *qs, Json *j) {
    char search[128] = "";
    int  id          = qs_int(qs, "id", 0);

    if (id > 0) {
        /* Single product */
        Product p;
        if (product_get_by_id(id, &p) != EC_OK) {
            respond_error(j, 404, "Product not found"); return;
        }
        json_ok(j);
        json_key(j, "data");
        product_to_json(j, &p);
        respond_ok(j);
    } else if (qs_get(qs, "search", search, sizeof(search)) && search[0]) {
        /* Search */
        Product list[MAX_PRODUCTS];
        int n = product_search(search, list, MAX_PRODUCTS);
        json_ok(j);
        json_key(j, "data"); json_arr_begin(j);
        for (int i = 0; i < n; i++) product_to_json(j, &list[i]);
        json_arr_end(j);
        json_int(j, "count", n);
        respond_ok(j);
    } else {
        /* List all */
        Product list[MAX_PRODUCTS];
        int n = product_list(list, MAX_PRODUCTS);
        json_ok(j);
        json_key(j, "data"); json_arr_begin(j);
        for (int i = 0; i < n; i++) product_to_json(j, &list[i]);
        json_arr_end(j);
        json_int(j, "count", n);
        respond_ok(j);
    }
}

/* POST /products  (admin) */
static void handle_post_product(const char *body, int user_id, Json *j) {
    User u;
    if (user_get_by_id(user_id, &u) != EC_OK || u.role != ROLE_ADMIN) {
        respond_error(j, 403, "Admin access required"); return;
    }
    Product p; memset(&p, 0, sizeof(p));
    if (!body_get_str(body, "name",        p.name,        MAX_NAME_LEN) ||
        !body_get_str(body, "category",    p.category,    MAX_NAME_LEN)) {
        respond_error(j, 400, "name and category are required"); return;
    }
    body_get_str(body, "description", p.description, MAX_DESC_LEN);
    body_get_str(body, "image_url",   p.image_url,   MAX_DESC_LEN);
    p.price = body_get_dbl(body, "price", 0.0);
    p.stock = body_get_int(body, "stock", 0);

    int new_id = product_add(&p);
    if (new_id <= 0) { respond_error(j, 500, "Failed to add product"); return; }

    Product created;
    product_get_by_id(new_id, &created);
    json_ok(j);
    json_key(j, "data");
    product_to_json(j, &created);
    respond_created(j);
}

/* PUT /products?id=N  (admin) */
static void handle_put_product(const char *qs, const char *body, int user_id, Json *j) {
    User u;
    if (user_get_by_id(user_id, &u) != EC_OK || u.role != ROLE_ADMIN) {
        respond_error(j, 403, "Admin access required"); return;
    }
    int id = qs_int(qs, "id", 0);
    if (id <= 0) { respond_error(j, 400, "id is required"); return; }

    Product p;
    if (product_get_by_id(id, &p) != EC_OK) {
        respond_error(j, 404, "Product not found"); return;
    }
    /* Only update fields present in body */
    char tmp[MAX_DESC_LEN];
    if (body_get_str(body, "name",        tmp, MAX_NAME_LEN))  SAFE_STRNCPY(p.name,        tmp, MAX_NAME_LEN);
    if (body_get_str(body, "category",    tmp, MAX_NAME_LEN))  SAFE_STRNCPY(p.category,    tmp, MAX_NAME_LEN);
    if (body_get_str(body, "description", tmp, MAX_DESC_LEN))  SAFE_STRNCPY(p.description, tmp, MAX_DESC_LEN);
    if (body_get_str(body, "image_url",   tmp, MAX_DESC_LEN))  SAFE_STRNCPY(p.image_url,   tmp, MAX_DESC_LEN);
    char num[32];
    if (body_get_str(body, "price", num, sizeof(num))) p.price = atof(num);
    if (body_get_str(body, "stock", num, sizeof(num))) p.stock = atoi(num);

    if (product_update(&p) != EC_OK) { respond_error(j, 500, "Update failed"); return; }
    Product updated; product_get_by_id(id, &updated);
    json_ok(j);
    json_key(j, "data");
    product_to_json(j, &updated);
    respond_ok(j);
}

/* DELETE /products?id=N  (admin) */
static void handle_delete_product(const char *qs, int user_id, Json *j) {
    User u;
    if (user_get_by_id(user_id, &u) != EC_OK || u.role != ROLE_ADMIN) {
        respond_error(j, 403, "Admin access required"); return;
    }
    int id = qs_int(qs, "id", 0);
    if (id <= 0) { respond_error(j, 400, "id is required"); return; }
    int rc = product_delete(id);
    if (rc == EC_NOT_FOUND) { respond_error(j, 404, "Product not found"); return; }
    if (rc != EC_OK)        { respond_error(j, 500, "Delete failed");     return; }
    json_ok(j);
    json_int(j, "deleted_id", id);
    respond_ok(j);
}

/* POST /register */
static void handle_register(const char *body, Json *j) {
    char username[MAX_NAME_LEN]    = "";
    char email[MAX_EMAIL_LEN]      = "";
    char password[MAX_PASSWORD_LEN]= "";
    char address[MAX_ADDRESS_LEN]  = "";

    if (!body_get_str(body, "username", username, MAX_NAME_LEN) ||
        !body_get_str(body, "email",    email,    MAX_EMAIL_LEN) ||
        !body_get_str(body, "password", password, MAX_PASSWORD_LEN)) {
        respond_error(j, 400, "username, email, password required"); return;
    }
    body_get_str(body, "address", address, MAX_ADDRESS_LEN);

    int rc = user_register(username, email, password, address);
    if (rc == EC_DUPLICATE)    { respond_error(j, 409, "Username or email already exists"); return; }
    if (rc == EC_INVALID_ARGS) { respond_error(j, 400, "Password must be at least 4 characters"); return; }
    if (rc <= 0)               { respond_error(j, 500, "Registration failed"); return; }

    json_ok(j);
    json_int(j, "user_id", rc);
    json_str(j, "message", "Registration successful");
    respond_created(j);
}

/* POST /login */
static void handle_login(const char *body, Json *j) {
    char username[MAX_NAME_LEN]    = "";
    char password[MAX_PASSWORD_LEN]= "";

    if (!body_get_str(body, "username", username, MAX_NAME_LEN) ||
        !body_get_str(body, "password", password, MAX_PASSWORD_LEN)) {
        respond_error(j, 400, "username and password required"); return;
    }
    User u;
    int rc = user_login(username, password, &u);
    if (rc == EC_NOT_FOUND) { respond_error(j, 401, "Invalid credentials"); return; }
    if (rc <= 0)            { respond_error(j, 500, "Login error"); return; }

    json_ok(j);
    json_int(j, "id",       u.id);
    json_str(j, "username", u.username);
    json_str(j, "email",    u.email);
    json_int(j, "role",     u.role);
    json_str(j, "address",  u.address);
    respond_ok(j);
}

/* GET /cart */
static void handle_get_cart(int user_id, Json *j) {
    if (user_id <= 0) { respond_error(j, 401, "Login required"); return; }
    Cart cart;
    cart_load(user_id, &cart);
    json_ok(j);
    json_key(j, "data");
    cart_to_json(j, &cart);
    respond_ok(j);
}

/* POST /cart — body: {"product_id":N,"quantity":N} */
static void handle_post_cart(const char *body, int user_id, Json *j) {
    if (user_id <= 0) { respond_error(j, 401, "Login required"); return; }
    int pid = body_get_int(body, "product_id", 0);
    int qty = body_get_int(body, "quantity",   1);
    if (pid <= 0) { respond_error(j, 400, "product_id required"); return; }

    Cart cart;
    cart_load(user_id, &cart);
    int rc = cart_add_item(&cart, pid, qty);
    if (rc == EC_NOT_FOUND) { respond_error(j, 404, "Product not found");    return; }
    if (rc != EC_OK)        { respond_error(j, 400, "Cannot add to cart (stock?)"); return; }

    json_ok(j);
    json_key(j, "data");
    cart_to_json(j, &cart);
    respond_ok(j);
}

/* DELETE /cart?product_id=N&quantity=N */
static void handle_delete_cart(const char *qs, int user_id, Json *j) {
    if (user_id <= 0) { respond_error(j, 401, "Login required"); return; }
    int pid = qs_int(qs, "product_id", 0);
    int qty = qs_int(qs, "quantity",   1);
    if (pid <= 0) { respond_error(j, 400, "product_id required"); return; }

    Cart cart;
    cart_load(user_id, &cart);
    int rc = cart_remove_item(&cart, pid, qty);
    if (rc == EC_NOT_FOUND) { respond_error(j, 404, "Item not in cart"); return; }
    if (rc != EC_OK)        { respond_error(j, 500, "Remove failed");    return; }

    json_ok(j);
    json_key(j, "data");
    cart_to_json(j, &cart);
    respond_ok(j);
}

/* GET /orders  or  GET /orders?id=N */
static void handle_get_orders(const char *qs, int user_id, Json *j) {
    if (user_id <= 0) { respond_error(j, 401, "Login required"); return; }
    int id = qs_int(qs, "id", 0);

    if (id > 0) {
        Order o;
        if (order_get_by_id(id, &o) != EC_OK) {
            respond_error(j, 404, "Order not found"); return;
        }
        /* Only allow user to see own orders */
        if (o.user_id != user_id) {
            respond_error(j, 403, "Forbidden"); return;
        }
        json_ok(j);
        json_key(j, "data");
        order_to_json(j, &o);
        respond_ok(j);
    } else {
        Order list[50];
        int n = order_list_by_user(user_id, list, 50);
        json_ok(j);
        json_key(j, "data"); json_arr_begin(j);
        for (int i = 0; i < n; i++) order_to_json(j, &list[i]);
        json_arr_end(j);
        json_int(j, "count", n);
        respond_ok(j);
    }
}

/* POST /orders — body: {"shipping_address":"..."} */
static void handle_post_order(const char *body, int user_id, Json *j) {
    if (user_id <= 0) { respond_error(j, 401, "Login required"); return; }
    char addr[MAX_ADDRESS_LEN] = "";
    body_get_str(body, "shipping_address", addr, MAX_ADDRESS_LEN);

    Cart cart;
    cart_load(user_id, &cart);
    if (cart.item_count == 0) {
        respond_error(j, 400, "Cart is empty"); return;
    }
    Order order;
    int oid = order_place(user_id, &cart, addr, &order);
    if (oid <= 0) { respond_error(j, 500, "Failed to place order"); return; }
    cart_clear(&cart);

    json_ok(j);
    json_key(j, "data");
    order_to_json(j, &order);
    respond_created(j);
}

/* ═══════════════════════════════════════════════════════════════
   Main — CGI entry point
   ═══════════════════════════════════════════════════════════════ */

int main(void) {
    /* ── Read CGI environment ─────────────────────────────────── */
    const char *method   = getenv("REQUEST_METHOD");
    const char *path     = getenv("PATH_INFO");
    const char *qs_raw   = getenv("QUERY_STRING");
    const char *uid_hdr  = getenv("HTTP_X_USER_ID");   /* X-User-Id header */

    if (!method) method = "GET";
    if (!path)   path   = "/";
    if (!qs_raw) qs_raw = "";

    /* ── Handle CORS preflight ───────────────────────────────── */
    if (strcmp(method, "OPTIONS") == 0) {
        printf("Status: 204 No Content\r\n");
        printf("Access-Control-Allow-Origin: *\r\n");
        printf("Access-Control-Allow-Headers: Content-Type, X-User-Id\r\n");
        printf("Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n");
        printf("\r\n");
        return 0;
    }

    /* ── Build combined query string (path?qs + uid fallback) ── */
    /* uid can come from header or ?uid= query param */
    int user_id = uid_hdr ? atoi(uid_hdr) : qs_int(qs_raw, "uid", 0);

    /* ── Read body ───────────────────────────────────────────── */
    char body[8192] = "";
    if (strcmp(method, "POST") == 0 || strcmp(method, "PUT") == 0)
        read_body(body, sizeof(body));

    /* ── Open DB ─────────────────────────────────────────────── */
    if (db_open() != EC_OK) {
        printf("Status: 500 Internal Server Error\r\n");
        printf("Content-Type: application/json\r\n\r\n");
        printf("{\"status\":\"error\",\"message\":\"Database unavailable\"}\n");
        return 1;
    }

    /* ── Route ───────────────────────────────────────────────── */
    Json *j = json_new();

    /* Normalise path: strip trailing slash */
    char route[128] = "";
    SAFE_STRNCPY(route, path, sizeof(route));
    int rlen = (int)strlen(route);
    if (rlen > 1 && route[rlen - 1] == '/') route[--rlen] = '\0';

    /* /products — all methods */
    if (strncmp(route, "/products", 9) == 0) {
        if      (strcmp(method, "GET")    == 0) handle_get_products(qs_raw, j);
        else if (strcmp(method, "POST")   == 0) handle_post_product(body, user_id, j);
        else if (strcmp(method, "PUT")    == 0) handle_put_product(qs_raw, body, user_id, j);
        else if (strcmp(method, "DELETE") == 0) handle_delete_product(qs_raw, user_id, j);
        else respond_error(j, 405, "Method not allowed");
    }
    /* /register */
    else if (strcmp(route, "/register") == 0) {
        if (strcmp(method, "POST") == 0) handle_register(body, j);
        else respond_error(j, 405, "Method not allowed");
    }
    /* /login */
    else if (strcmp(route, "/login") == 0) {
        if (strcmp(method, "POST") == 0) handle_login(body, j);
        else respond_error(j, 405, "Method not allowed");
    }
    /* /cart */
    else if (strcmp(route, "/cart") == 0) {
        if      (strcmp(method, "GET")    == 0) handle_get_cart(user_id, j);
        else if (strcmp(method, "POST")   == 0) handle_post_cart(body, user_id, j);
        else if (strcmp(method, "DELETE") == 0) handle_delete_cart(qs_raw, user_id, j);
        else respond_error(j, 405, "Method not allowed");
    }
    /* /orders */
    else if (strcmp(route, "/orders") == 0) {
        if      (strcmp(method, "GET")  == 0) handle_get_orders(qs_raw, user_id, j);
        else if (strcmp(method, "POST") == 0) handle_post_order(body, user_id, j);
        else respond_error(j, 405, "Method not allowed");
    }
    else {
        respond_error(j, 404, "Route not found");
    }

    json_free(j);
    db_close();
    return 0;
}
