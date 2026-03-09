/*
 * json.c — Lightweight JSON builder implementation
 * Mini E-Commerce System — Phase 3
 */

#include "../include/json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JSON_INIT_CAP  4096
#define JSON_MAX_DEPTH 32

struct Json {
    char  *buf;
    int    pos;
    int    cap;
    int    depth;
    int    comma[JSON_MAX_DEPTH];  /* does this level need a comma before next value? */
};

/* ─── Internal: grow buffer ──────────────────────────────────── */
static void json_grow(Json *j, int needed) {
    while (j->pos + needed >= j->cap) {
        j->cap *= 2;
        j->buf = (char *)realloc(j->buf, (size_t)j->cap);
    }
}

static void json_raw(Json *j, const char *s) {
    int len = (int)strlen(s);
    json_grow(j, len + 1);
    memcpy(j->buf + j->pos, s, (size_t)len);
    j->pos += len;
    j->buf[j->pos] = '\0';
}

static void json_char(Json *j, char c) {
    json_grow(j, 2);
    j->buf[j->pos++] = c;
    j->buf[j->pos]   = '\0';
}

/* Emit comma if required, then mark that the next item will need one */
static void json_sep(Json *j) {
    if (j->depth > 0 && j->comma[j->depth]) json_char(j, ',');
    if (j->depth > 0) j->comma[j->depth] = 1;
}

/* Emit a JSON-escaped string (handles ", \, control chars) */
static void json_emit_string(Json *j, const char *s) {
    json_char(j, '"');
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if      (c == '"')  json_raw(j, "\\\"");
        else if (c == '\\') json_raw(j, "\\\\");
        else if (c == '\n') json_raw(j, "\\n");
        else if (c == '\r') json_raw(j, "\\r");
        else if (c == '\t') json_raw(j, "\\t");
        else if (c < 0x20) {
            char esc[8];
            snprintf(esc, sizeof(esc), "\\u%04x", c);
            json_raw(j, esc);
        } else {
            json_char(j, (char)c);
        }
    }
    json_char(j, '"');
}

/* ─── Lifecycle ──────────────────────────────────────────────── */

Json *json_new(void) {
    Json *j = (Json *)malloc(sizeof(Json));
    j->cap   = JSON_INIT_CAP;
    j->buf   = (char *)malloc((size_t)j->cap);
    j->pos   = 0;
    j->depth = 0;
    memset(j->comma, 0, sizeof(j->comma));
    j->buf[0] = '\0';
    return j;
}

void json_free(Json *j) {
    if (j) { free(j->buf); free(j); }
}

void json_reset(Json *j) {
    j->pos   = 0;
    j->depth = 0;
    memset(j->comma, 0, sizeof(j->comma));
    j->buf[0] = '\0';
}

const char *json_buf(const Json *j) { return j->buf; }

/* ─── Structure ──────────────────────────────────────────────── */

void json_obj_begin(Json *j) {
    json_sep(j);
    json_char(j, '{');
    if (j->depth < JSON_MAX_DEPTH - 1) j->depth++;
    j->comma[j->depth] = 0;
}

void json_obj_end(Json *j) {
    if (j->depth > 0) j->depth--;
    json_char(j, '}');
}

void json_arr_begin(Json *j) {
    json_sep(j);
    json_char(j, '[');
    if (j->depth < JSON_MAX_DEPTH - 1) j->depth++;
    j->comma[j->depth] = 0;
}

void json_arr_end(Json *j) {
    if (j->depth > 0) j->depth--;
    json_char(j, ']');
}

/* ─── Key ────────────────────────────────────────────────────── */

void json_key(Json *j, const char *key) {
    json_sep(j);
    json_emit_string(j, key);
    json_char(j, ':');
    /* suppress auto-sep for the value that follows */
    j->comma[j->depth] = 0;
}

/* ─── Typed values ───────────────────────────────────────────── */

void json_str(Json *j, const char *key, const char *val) {
    if (key) json_key(j, key);
    else     json_sep(j);
    json_emit_string(j, val ? val : "");
    j->comma[j->depth] = 1;
}

void json_int(Json *j, const char *key, int val) {
    if (key) json_key(j, key);
    else     json_sep(j);
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%d", val);
    json_raw(j, tmp);
    j->comma[j->depth] = 1;
}

void json_dbl(Json *j, const char *key, double val) {
    if (key) json_key(j, key);
    else     json_sep(j);
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "%.2f", val);
    json_raw(j, tmp);
    j->comma[j->depth] = 1;
}

void json_bool(Json *j, const char *key, int val) {
    if (key) json_key(j, key);
    else     json_sep(j);
    json_raw(j, val ? "true" : "false");
    j->comma[j->depth] = 1;
}

void json_null(Json *j, const char *key) {
    if (key) json_key(j, key);
    else     json_sep(j);
    json_raw(j, "null");
    j->comma[j->depth] = 1;
}

/* ─── Convenience wrappers ───────────────────────────────────── */

void json_ok(Json *j) {
    json_reset(j);
    json_obj_begin(j);
    json_str(j, "status", "ok");
}

void json_error(Json *j, const char *msg) {
    json_reset(j);
    json_obj_begin(j);
    json_str(j, "status", "error");
    json_str(j, "message", msg);
    json_obj_end(j);
}
