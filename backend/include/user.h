/*
 * user.h — User authentication data model and prototypes
 * Mini E-Commerce System
 */

#ifndef USER_H
#define USER_H

#include "common.h"

/* ────────────────────────────────────────────────
   Role Constants
   ──────────────────────────────────────────────── */
#define ROLE_CUSTOMER  0
#define ROLE_ADMIN     1

/* ────────────────────────────────────────────────
   User Struct
   ──────────────────────────────────────────────── */
typedef struct {
    int    id;
    char   username[MAX_NAME_LEN];
    char   email[MAX_EMAIL_LEN];
    char   password_hash[MAX_PASSWORD_LEN]; /* hashed, never plain text */
    char   address[MAX_ADDRESS_LEN];
    int    role;           /* ROLE_CUSTOMER or ROLE_ADMIN */
    int    is_active;
} User;

/* ────────────────────────────────────────────────
   Auth Prototypes
   ──────────────────────────────────────────────── */

/* Register new user; returns assigned id or EC_DUPLICATE / EC_ERROR */
int  user_register(const char *username,
                   const char *email,
                   const char *password,
                   const char *address);

/* Login: returns user id on success, EC_NOT_FOUND / EC_ERROR on failure */
int  user_login(const char *username, const char *password, User *out);

/* Retrieve user by id; returns EC_OK or EC_NOT_FOUND */
int  user_get_by_id(int id, User *out);

/* Simple FNV-1a hash for password (returns hex string into out_hash) */
void user_hash_password(const char *password, char *out_hash, int out_size);

/* Print user info (masked password) */
void user_print(const User *u);

#endif /* USER_H */
