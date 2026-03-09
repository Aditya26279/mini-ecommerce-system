/*
 * json.h — Lightweight JSON builder for C
 * Mini E-Commerce System — Phase 3
 *
 * Usage:
 *   Json *j = json_new();
 *   json_obj_begin(j);
 *     json_str(j, "status", "ok");
 *     json_key(j, "data"); json_obj_begin(j);
 *       json_int(j, "id", 42);
 *       json_dbl(j, "price", 9.99);
 *     json_obj_end(j);
 *   json_obj_end(j);
 *   puts(json_buf(j));
 *   json_free(j);
 */

#ifndef JSON_H
#define JSON_H

#include <stddef.h>

/* ─── Opaque builder handle ──────────────────────────────────── */
typedef struct Json Json;

/* ─── Lifecycle ──────────────────────────────────────────────── */
Json       *json_new(void);
void        json_free(Json *j);
void        json_reset(Json *j);
const char *json_buf(const Json *j);

/* ─── Structure ──────────────────────────────────────────────── */
void json_obj_begin(Json *j);              /* { */
void json_obj_end  (Json *j);              /* } */
void json_arr_begin(Json *j);              /* [ */
void json_arr_end  (Json *j);              /* ] */

/* ─── Key (use before a value inside an object) ─────────────── */
void json_key(Json *j, const char *key);

/* ─── Typed values  (key=NULL → bare value, useful in arrays) ── */
void json_str (Json *j, const char *key, const char *val);
void json_int (Json *j, const char *key, int val);
void json_dbl (Json *j, const char *key, double val);
void json_bool(Json *j, const char *key, int val);   /* val: 0=false else true */
void json_null(Json *j, const char *key);

/* ─── Convenience: status wrappers ──────────────────────────── */
void json_ok   (Json *j);                  /* {"status":"ok"} starter */
void json_error(Json *j, const char *msg); /* full error object */

#endif /* JSON_H */
