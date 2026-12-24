// Copyright (c) 2026 Oleksiy Yakovenko
// MIT license, see the LICENSE file

// What the source files of tinytext share. Not for programs.

#ifndef TINYTEXT_PRIVATE_H
#define TINYTEXT_PRIVATE_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) && !defined(__clang__)
#    define TINYTEXT_HIDDEN
#else
#    define TINYTEXT_HIDDEN __attribute__ ((visibility ("hidden")))
#endif

#define TINYTEXT_MAX_LANGUAGE 64

// plural.c

typedef struct {
    const char *expression; // up to ';', a line end or the end of the string; NULL for the rule of English
    unsigned long count;
} tinytext_plural_rule_t;

// Find the rule in the header of a catalog; the rule of English if there is none, or if it is damaged.
// The rule points into the header.
TINYTEXT_HIDDEN void
tinytext_plural_parse_header (const char *header, tinytext_plural_rule_t *rule);

// The index of the plural form for n, always less than rule->count
TINYTEXT_HIDDEN unsigned long
tinytext_plural_form (const tinytext_plural_rule_t *rule, unsigned long n);

// mo.c

typedef struct {
    const char *data; // the whole file
    size_t size;
    int swap; // the file has the other byte order
    uint32_t count;
    uint32_t originals; // offsets of the tables
    uint32_t translations;
    tinytext_plural_rule_t plural;
} tinytext_mo_t;

// Returns 0, or -1 if the file cannot be read or is damaged. mo->data is allocated with malloc.
TINYTEXT_HIDDEN int
tinytext_mo_load (tinytext_mo_t *mo, const char *path);

// The same for the content of a file, which is not copied. Returns 0, or -1 if it is damaged.
TINYTEXT_HIDDEN int
tinytext_mo_open (tinytext_mo_t *mo, const void *data, size_t size);

// The translation, or NULL. length has all plural forms with a 0 between them; the text ends with a 0.
TINYTEXT_HIDDEN const char *
tinytext_mo_find (const tinytext_mo_t *mo, const char *context, const char *msgid, size_t *length);

// language.c

// Called with each name to try, "de_AT" and then "de". Returns 1 if there is a catalog for it, otherwise 0.
typedef int (*tinytext_try_language_t) (const char *language, void *user_data);

// Try all languages of the list, or of the environment if it is NULL or empty, the preferred one first
TINYTEXT_HIDDEN void
tinytext_find_languages (const char *languages, tinytext_try_language_t try_language, void *user_data);

#endif // TINYTEXT_PRIVATE_H
