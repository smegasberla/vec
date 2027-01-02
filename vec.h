#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>

#define START_CAP 64

#define DEFINE_VEC(TYPE, NAME) \
    typedef struct { \
        TYPE   *data; \
        size_t  length; \
        size_t  capacity; \
    } NAME; \
                                                                                      \
    static inline bool NAME##_push(NAME *v, TYPE value) { \
        if (v->length == v->capacity) { \
            size_t nc = v->capacity ? v->capacity * 2 : START_CAP; \
            if (nc > SIZE_MAX / sizeof(TYPE)) return false; \
            TYPE *nd = realloc(v->data, nc * sizeof *nd); \
            if (!nd) return false; \
            v->data = nd; \
            v->capacity = nc; \
        } \
        v->data[v->length++] = value; \
        return true; \
    } \
                                                                                      \
    static inline bool NAME##_pop(NAME *v, size_t i) { \
        if (i >= v->length) return false; \
                                                                                      \
        if (i + 1 < v->length) \
            memmove(&v->data[i], &v->data[i + 1], \
                    (v->length - i - 1) * sizeof *v->data); \
                                                                                      \
        v->length--; \
        return true; \
    } \
    static inline bool NAME##_pop_last(NAME *v) { \
        \
        if(v->length == 0) return false; \
        \
        v->length--; \
        return true; \
        \
    } \
    static inline TYPE *NAME##_get(NAME *v, size_t i) { \
        \
        if(i >= v->length) return NULL; \
        \
        return &v->data[i]; \
        \
    } \
    static inline bool NAME##_set(NAME *v, TYPE data ,size_t i) { \
        \
        if(v->length == 0) return false; \
        if(i >= v->length) return false; \
        \
        v->data[i] = data; \
        return true; \
        \
    } \
    static inline bool NAME##_free(NAME *v) { \
        \
        if(v->data == NULL) return false; \
        \
        v->length = 0; \
        v->capacity = 0; \
        free(v->data); \
        v->data = NULL; \
        \
        return true; \
        \
    } \
    static inline bool NAME##_clear(NAME *v) { \
        \
        if(v->length == 0) return false; \
        \
        v->length = 0; \
        return true; \
        \
    } \
    static inline bool NAME##_is_empty(NAME *v) { \
        \
        if(v->length != 0) \
            return false; \
        \
        return true; \
        \
    } \
    static inline TYPE *NAME##_first(NAME *v) { \
        \
        if(v->length == 0) return NULL; \
        \
        return &v->data[0]; \
        \
    } \
    static inline TYPE *NAME##_last(NAME *v) { \
        \
        if(v->length == 0) return NULL; \
        \
        return &v->data[v->length - 1]; \
        \
    } \
        static inline bool NAME##_insert(NAME *v, TYPE data, size_t i) { \
        if (i > v->length) return false; \
        \
        if (v->length == v->capacity) { \
            size_t nc = v->capacity ? v->capacity * 2 : START_CAP; \
            if (nc > SIZE_MAX / sizeof(TYPE)) return false; \
            TYPE *nd = realloc(v->data, nc * sizeof *nd); \
            if (!nd) return false; \
            v->data = nd; \
            v->capacity = nc; \
        } \
        \
        if (i < v->length) { \
            memmove(&v->data[i + 1], &v->data[i], \
                    (v->length - i) * sizeof *v->data); \
        } \
        \
        v->data[i] = data; \
        v->length++; \
        return true; \
    } \
