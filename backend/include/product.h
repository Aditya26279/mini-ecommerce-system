/*
 * product.h — Product data model and CRUD prototypes
 * Mini E-Commerce System
 */

#ifndef PRODUCT_H
#define PRODUCT_H

#include "common.h"

/* ────────────────────────────────────────────────
   Product Struct
   ──────────────────────────────────────────────── */
typedef struct {
    int    id;
    char   name[MAX_NAME_LEN];
    char   description[MAX_DESC_LEN];
    char   category[MAX_NAME_LEN];
    double price;
    int    stock;
    char   image_url[MAX_DESC_LEN];
    int    is_active;     /* 1 = available, 0 = hidden */
} Product;

/* ────────────────────────────────────────────────
   CRUD Prototypes
   ──────────────────────────────────────────────── */

/* Add a new product; returns the assigned id or EC_ERROR */
int  product_add(const Product *p);

/* Retrieve a product by id; returns EC_OK or EC_NOT_FOUND */
int  product_get_by_id(int id, Product *out);

/* List all active products; fills array, returns count */
int  product_list(Product *out, int max_count);

/* Search products by name/category; returns count */
int  product_search(const char *query, Product *out, int max_count);

/* Update an existing product; returns EC_OK or EC_NOT_FOUND */
int  product_update(const Product *p);

/* Soft-delete a product (marks is_active = 0) */
int  product_delete(int id);

/* Print a product to stdout */
void product_print(const Product *p);

/* Print a list of products */
void product_print_list(const Product *list, int count);

#endif /* PRODUCT_H */
