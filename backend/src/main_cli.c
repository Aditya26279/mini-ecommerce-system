/*
 * main_cli.c — Interactive CLI for testing the C backend
 * Mini E-Commerce System — Phase 1
 *
 * Compile:  make
 * Run:      ./ecommerce_cli.exe
 */

#include "../include/product.h"
#include "../include/user.h"
#include "../include/cart.h"
#include "../include/order.h"

/* Logged-in session state */
static int     g_user_id   = 0;
static User    g_user;
static Cart    g_cart;
static int     g_logged_in = 0;

/* ─── Menu Helpers ────────────────────────────────────────────── */

static void clear_screen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

static void pause_prompt(void) {
    printf("\n  Press ENTER to continue...");
    while (getchar() != '\n');
}

static void banner(void) {
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════╗\n");
    printf("  ║       🛒  Mini E-Commerce System  v1.0           ║\n");
    printf("  ║          C Backend — Phase 1 CLI Demo            ║\n");
    printf("  ╚══════════════════════════════════════════════════╝\n");
    if (g_logged_in)
        printf("  Logged in as: %s [%s]\n\n",
               g_user.username, g_user.role == ROLE_ADMIN ? "Admin" : "Customer");
    else
        printf("  Not logged in.\n\n");
}

static int read_int(const char *prompt) {
    printf("  %s: ", prompt);
    int val; scanf("%d", &val);
    while (getchar() != '\n');
    return val;
}

static void read_str(const char *prompt, char *buf, int size) {
    printf("  %s: ", prompt);
    fgets(buf, size, stdin);
    buf[strcspn(buf, "\n")] = '\0';
}

/* ─── Sub Menus ───────────────────────────────────────────────── */

static void menu_products(void) {
    int choice;
    do {
        clear_screen(); banner();
        printf("  ── Products ───────────────────────────────────────\n");
        printf("  1. List all products\n");
        printf("  2. Search products\n");
        printf("  3. View product detail\n");
        if (g_logged_in && g_user.role == ROLE_ADMIN) {
            printf("  4. Add product [Admin]\n");
            printf("  5. Edit product [Admin]\n");
            printf("  6. Delete product [Admin]\n");
        }
        printf("  0. Back\n");
        choice = read_int("Choice");

        if (choice == 1) {
            Product list[MAX_PRODUCTS];
            int n = product_list(list, MAX_PRODUCTS);
            printf("\n  Total products: %d\n", n);
            product_print_list(list, n);
            pause_prompt();
        } else if (choice == 2) {
            char q[64];
            read_str("Enter search query", q, sizeof(q));
            Product list[MAX_PRODUCTS];
            int n = product_search(q, list, MAX_PRODUCTS);
            printf("\n  Found %d results:\n", n);
            product_print_list(list, n);
            pause_prompt();
        } else if (choice == 3) {
            int id = read_int("Product ID");
            Product p;
            if (product_get_by_id(id, &p) == EC_OK) product_print(&p);
            else printf("  Product not found.\n");
            pause_prompt();
        } else if (choice == 4 && g_logged_in && g_user.role == ROLE_ADMIN) {
            Product p; memset(&p, 0, sizeof(p));
            read_str("Name",        p.name,        MAX_NAME_LEN);
            read_str("Category",    p.category,    MAX_NAME_LEN);
            read_str("Description", p.description, MAX_DESC_LEN);
            printf("  Price: "); scanf("%lf", &p.price); while(getchar()!='\n');
            p.stock = read_int("Stock");
            product_add(&p);
            pause_prompt();
        } else if (choice == 5 && g_logged_in && g_user.role == ROLE_ADMIN) {
            int id = read_int("Product ID to edit");
            Product p;
            if (product_get_by_id(id, &p) == EC_OK) {
                read_str("New Name (blank=keep)",        p.name,        MAX_NAME_LEN);
                read_str("New Category (blank=keep)",    p.category,    MAX_NAME_LEN);
                printf("  New Price (0=keep): "); double pr; scanf("%lf",&pr); while(getchar()!='\n');
                if (pr > 0) p.price = pr;
                int st = read_int("New Stock (-1=keep)");
                if (st >= 0) p.stock = st;
                product_update(&p);
            } else printf("  Product not found.\n");
            pause_prompt();
        } else if (choice == 6 && g_logged_in && g_user.role == ROLE_ADMIN) {
            int id = read_int("Product ID to delete");
            product_delete(id);
            pause_prompt();
        }
    } while (choice != 0);
}

static void menu_cart(void) {
    if (!g_logged_in) { printf("  Please login first.\n"); pause_prompt(); return; }
    cart_load(g_user_id, &g_cart);

    int choice;
    do {
        clear_screen(); banner();
        printf("  ── Shopping Cart ──────────────────────────────────\n");
        cart_print(&g_cart);
        printf("  1. Add item\n  2. Remove item\n  3. Clear cart\n  0. Back\n");
        choice = read_int("Choice");

        if (choice == 1) {
            int pid = read_int("Product ID");
            int qty = read_int("Quantity");
            cart_add_item(&g_cart, pid, qty);
            pause_prompt();
        } else if (choice == 2) {
            int pid = read_int("Product ID");
            int qty = read_int("Quantity to remove");
            cart_remove_item(&g_cart, pid, qty);
            pause_prompt();
        } else if (choice == 3) {
            cart_clear(&g_cart);
            printf("  Cart cleared.\n");
            pause_prompt();
        }
    } while (choice != 0);
}

static void menu_checkout(void) {
    if (!g_logged_in) { printf("  Please login first.\n"); pause_prompt(); return; }
    cart_load(g_user_id, &g_cart);
    if (g_cart.item_count == 0) {
        printf("  Your cart is empty!\n"); pause_prompt(); return;
    }
    cart_print(&g_cart);
    char addr[MAX_ADDRESS_LEN];
    read_str("Shipping address", addr, sizeof(addr));

    Order order;
    int rc = order_place(g_user_id, &g_cart, addr, &order);
    if (rc > 0) {
        cart_clear(&g_cart);
        printf("\n  ✅ Order placed successfully!\n");
        order_print(&order);
    } else {
        printf("  ❌ Failed to place order.\n");
    }
    pause_prompt();
}

static void menu_orders(void) {
    if (!g_logged_in) { printf("  Please login first.\n"); pause_prompt(); return; }
    Order orders[20];
    int n = order_list_by_user(g_user_id, orders, 20);
    printf("\n  Your Orders (%d total):\n\n", n);
    for (int i = 0; i < n; i++) order_print(&orders[i]);
    pause_prompt();
}

static void menu_auth(void) {
    if (g_logged_in) {
        printf("\n  Logging out...\n");
        g_logged_in = 0; g_user_id = 0;
        memset(&g_user, 0, sizeof(g_user));
        pause_prompt(); return;
    }
    int choice;
    clear_screen(); banner();
    printf("  1. Login\n  2. Register\n  0. Back\n");
    choice = read_int("Choice");

    char uname[MAX_NAME_LEN], pass[MAX_PASSWORD_LEN];
    if (choice == 1) {
        read_str("Username", uname, sizeof(uname));
        read_str("Password", pass,  sizeof(pass));
        int rc = user_login(uname, pass, &g_user);
        if (rc > 0) {
            g_user_id = rc; g_logged_in = 1;
            printf("\n  ✅ Welcome back, %s!\n", g_user.username);
            cart_load(g_user_id, &g_cart);
        } else {
            printf("\n  ❌ Invalid username or password.\n");
        }
    } else if (choice == 2) {
        char email[MAX_EMAIL_LEN], addr[MAX_ADDRESS_LEN];
        read_str("Username", uname, sizeof(uname));
        read_str("Email",    email, sizeof(email));
        read_str("Password", pass,  sizeof(pass));
        read_str("Address",  addr,  sizeof(addr));
        int rc = user_register(uname, email, pass, addr);
        if (rc > 0) printf("\n  ✅ Registered successfully! Please login.\n");
        else if (rc == EC_DUPLICATE) printf("\n  ❌ Username/email already exists.\n");
        else printf("\n  ❌ Registration failed.\n");
    }
    pause_prompt();
}

/* ─── Main Menu ───────────────────────────────────────────────── */

int main(void) {
    int choice;
    do {
        clear_screen(); banner();
        printf("  ── Main Menu ──────────────────────────────────────\n");
        printf("  1. Products\n");
        printf("  2. Shopping Cart\n");
        printf("  3. Checkout\n");
        printf("  4. My Orders\n");
        printf("  5. %s\n", g_logged_in ? "Logout" : "Login / Register");
        printf("  0. Exit\n");
        choice = read_int("Choice");

        switch (choice) {
            case 1: menu_products();  break;
            case 2: menu_cart();      break;
            case 3: menu_checkout();  break;
            case 4: menu_orders();    break;
            case 5: menu_auth();      break;
        }
    } while (choice != 0);

    printf("\n  Goodbye! 👋\n\n");
    return 0;
}
