// Copyright (c) 2026 Oleksiy Yakovenko
// MIT license, see the LICENSE file

// Reader for .mo files. Everything is checked when a file is loaded, so that the lookups cannot read outside of it.

#include "tinytext_private.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#    include <windows.h>
#endif

#define MAGIC 0x950412deu
#define MAGIC_SWAPPED 0xde120495u
#define HEADER_SIZE 20
#define MAX_FILE_SIZE (64 * 1024 * 1024)
#define CONTEXT_SEPARATOR '\004'

static uint32_t
read_u32 (const tinytext_mo_t *mo, size_t offset) {
    uint32_t value;
    memcpy (&value, mo->data + offset, 4);
    if (mo->swap) {
        value = value >> 24 | (value >> 8 & 0xff00) | (value << 8 & 0xff0000) | value << 24;
    }
    return value;
}

static FILE *
open_file (const char *path) {
#if defined(_WIN32)
    wchar_t wide_path[1024];
    if (!MultiByteToWideChar (CP_UTF8, 0, path, -1, wide_path, sizeof (wide_path) / sizeof (wide_path[0]))) {
        return NULL;
    }
    return _wfopen (wide_path, L"rb");
#else
    return fopen (path, "rb");
#endif
}

static int
read_file (tinytext_mo_t *mo, const char *path) {
    FILE *file = open_file (path);
    if (!file) {
        return -1;
    }
    long size = -1;
    if (!fseek (file, 0, SEEK_END)) {
        size = ftell (file);
    }
    if (size >= HEADER_SIZE && size <= MAX_FILE_SIZE && !fseek (file, 0, SEEK_SET)) {
        mo->data = malloc ((size_t)size + 1);
        if (mo->data && fread (mo->data, 1, (size_t)size, file) == (size_t)size) {
            mo->data[size] = 0;
            mo->size = (size_t)size;
        }
    }
    fclose (file);
    return mo->size ? 0 : -1;
}

// Each entry of a table is the length and the offset of a string, which must end with a 0
static int
check_table (const tinytext_mo_t *mo, uint32_t table) {
    if (table > mo->size || mo->count > (mo->size - table) / 8) {
        return -1;
    }
    for (uint32_t i = 0; i < mo->count; i++) {
        size_t length = read_u32 (mo, table + (size_t)i * 8);
        size_t offset = read_u32 (mo, table + (size_t)i * 8 + 4);
        if (offset >= mo->size || length >= mo->size - offset || mo->data[offset + length]) {
            return -1;
        }
    }
    return 0;
}

int
tinytext_mo_load (tinytext_mo_t *mo, const char *path) {
    memset (mo, 0, sizeof (*mo));
    if (read_file (mo, path)) {
        goto error;
    }

    uint32_t magic = read_u32 (mo, 0);
    if (magic != MAGIC && magic != MAGIC_SWAPPED) {
        goto error;
    }
    mo->swap = magic == MAGIC_SWAPPED;
    // the major version; the minor one only adds data which is not needed
    if (read_u32 (mo, 4) >> 16 > 1) {
        goto error;
    }
    mo->count = read_u32 (mo, 8);
    mo->originals = read_u32 (mo, 12);
    mo->translations = read_u32 (mo, 16);
    if (check_table (mo, mo->originals) || check_table (mo, mo->translations)) {
        goto error;
    }

    size_t length;
    const char *header = tinytext_mo_find (mo, NULL, "", &length);
    tinytext_plural_parse_header (header ? header : "", &mo->plural);
    return 0;

error:
    free (mo->data);
    memset (mo, 0, sizeof (*mo));
    return -1;
}

// Like strcmp of "<context>\004<msgid>" with text
static int
compare (const char *context, const char *msgid, const char *text) {
    if (context) {
        while (*context && *context == *text) {
            context++;
            text++;
        }
        if (*context) {
            return (unsigned char)*context - (unsigned char)*text;
        }
        if (*text != CONTEXT_SEPARATOR) {
            return CONTEXT_SEPARATOR - (unsigned char)*text;
        }
        text++;
    }
    return strcmp (msgid, text);
}

const char *
tinytext_mo_find (const tinytext_mo_t *mo, const char *context, const char *msgid, size_t *length) {
    uint32_t low = 0;
    uint32_t high = mo->count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        const char *text = mo->data + read_u32 (mo, mo->originals + (size_t)middle * 8 + 4);
        int order = compare (context, msgid, text);
        if (order == 0) {
            *length = read_u32 (mo, mo->translations + (size_t)middle * 8);
            return mo->data + read_u32 (mo, mo->translations + (size_t)middle * 8 + 4);
        }
        if (order < 0) {
            high = middle;
        }
        else {
            low = middle + 1;
        }
    }
    return NULL;
}
