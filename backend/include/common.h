/*
 * common.h — Shared constants, macros, and utility types
 * Mini E-Commerce System
 */

#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ────────────────────────────────────────────────
   Constants
   ──────────────────────────────────────────────── */
#define MAX_NAME_LEN       64
#define MAX_DESC_LEN       256
#define MAX_EMAIL_LEN      128
#define MAX_PASSWORD_LEN   64
#define MAX_ADDRESS_LEN    256
#define MAX_PRODUCTS       100
#define MAX_CART_ITEMS     50
#define MAX_ORDER_ITEMS    50

/* ────────────────────────────────────────────────
   Return Codes
   ──────────────────────────────────────────────── */
#define EC_OK              0
#define EC_ERROR          -1
#define EC_NOT_FOUND      -2
#define EC_DUPLICATE      -3
#define EC_INVALID_ARGS   -4

/* ────────────────────────────────────────────────
   Boolean (C89 compatible)
   ──────────────────────────────────────────────── */
typedef int bool_t;
#define TRUE  1
#define FALSE 0

/* ────────────────────────────────────────────────
   Utility Macros
   ──────────────────────────────────────────────── */
#define SAFE_STRNCPY(dst, src, size) \
    do { strncpy(dst, src, (size) - 1); dst[(size) - 1] = '\0'; } while (0)

#define PRINT_SEPARATOR() \
    printf("──────────────────────────────────────────────\n")

#endif /* COMMON_H */
