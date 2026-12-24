// Copyright (c) 2026 Oleksiy Yakovenko
// MIT license, see the LICENSE file

#define TINYTEXT_NO_MACROS
#include "tinytext.h"
#include "tinytext_private.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CATALOGS 16

// Catalogs are never freed, since the program may keep the texts. One which was loaded before is used again.
typedef struct catalog_s {
    struct catalog_s *next;
    tinytext_mo_t mo;
    char language[TINYTEXT_MAX_LANGUAGE];
    char path[]; // empty for a compiled-in catalog
} catalog_t;

static catalog_t *_loaded;

// The catalogs in use, the preferred one first: a text which "pt_BR" lacks can come from "pt"
static const catalog_t *_current[MAX_CATALOGS];
static int _current_count;

typedef struct {
    const char *localedir;
    const char *name;
} location_t;

static int
is_current (const catalog_t *catalog) {
    for (int i = 0; i < _current_count; i++) {
        if (_current[i] == catalog) {
            return 1;
        }
    }
    return 0;
}

static const catalog_t *
load_catalog (const location_t *location, const char *language) {
    static const char format[] = "%s/%s/LC_MESSAGES/%s.mo";

    int length = snprintf (NULL, 0, format, location->localedir, language, location->name);
    if (length < 0 || strlen (language) >= TINYTEXT_MAX_LANGUAGE) {
        return NULL;
    }
    catalog_t *catalog = calloc (1, sizeof (catalog_t) + (size_t)length + 1);
    if (!catalog) {
        return NULL;
    }
    snprintf (catalog->path, (size_t)length + 1, format, location->localedir, language, location->name);
    strcpy (catalog->language, language);

    for (const catalog_t *loaded = _loaded; loaded; loaded = loaded->next) {
        if (!strcmp (loaded->path, catalog->path)) {
            free (catalog);
            return loaded;
        }
    }

    if (tinytext_mo_load (&catalog->mo, catalog->path)) {
        free (catalog);
        return NULL;
    }
    catalog->next = _loaded;
    _loaded = catalog;
    return catalog;
}

static const catalog_t *
open_catalog (const tinytext_table_t *table, const char *language) {
    while (table->language && strcmp (table->language, language)) {
        table++;
    }
    if (!table->language || strlen (language) >= TINYTEXT_MAX_LANGUAGE) {
        return NULL;
    }

    for (const catalog_t *loaded = _loaded; loaded; loaded = loaded->next) {
        if (loaded->mo.data == table->data) {
            return loaded;
        }
    }

    catalog_t *catalog = calloc (1, sizeof (catalog_t) + 1);
    if (!catalog) {
        return NULL;
    }
    if (tinytext_mo_open (&catalog->mo, table->data, table->size)) {
        free (catalog);
        return NULL;
    }
    strcpy (catalog->language, language);
    catalog->next = _loaded;
    _loaded = catalog;
    return catalog;
}

static int
add_catalog (const catalog_t *catalog) {
    if (!catalog) {
        return 0;
    }
    if (!is_current (catalog)) {
        _current[_current_count++] = catalog;
    }
    return 1;
}

static int
add_language (const char *language, void *user_data) {
    return _current_count < MAX_CATALOGS && add_catalog (load_catalog (user_data, language));
}

static int
add_table_language (const char *language, void *user_data) {
    return _current_count < MAX_CATALOGS && add_catalog (open_catalog (*(const tinytext_table_t **)user_data, language));
}

int
tinytext_init (const char *localedir, const char *name, const char *language) {
    location_t location = { localedir, name };
    _current_count = 0;
    tinytext_find_languages (language, add_language, &location);
    return _current_count ? 0 : -1;
}

int
tinytext_init_table (const tinytext_table_t *table, const char *language) {
    _current_count = 0;
    tinytext_find_languages (language, add_table_language, &table);
    return _current_count ? 0 : -1;
}

const char *
tinytext_language (void) {
    return _current_count ? _current[0]->language : NULL;
}

const char *
tinytext_get (const char *context, const char *msgid) {
    // the translation of "" is the header of the catalog
    if (!msgid || !*msgid) {
        return msgid;
    }
    for (int i = 0; i < _current_count; i++) {
        size_t length;
        const char *text = tinytext_mo_find (&_current[i]->mo, context, msgid, &length);
        if (text && *text) {
            return text;
        }
    }
    return msgid;
}

static const char *
find_plural (const catalog_t *catalog, const char *context, const char *msgid, unsigned long n) {
    size_t length;
    const char *forms = tinytext_mo_find (&catalog->mo, context, msgid, &length);
    if (!forms) {
        return NULL;
    }
    const char *text = forms;
    for (unsigned long form = tinytext_plural_form (&catalog->mo.plural, n); form > 0; form--) {
        text += strlen (text) + 1;
        if (text > forms + length) {
            // fewer forms than the rule has
            return forms;
        }
    }
    return text;
}

const char *
tinytext_get_plural (const char *context, const char *msgid, const char *plural, unsigned long n) {
    for (int i = 0; msgid && *msgid && i < _current_count; i++) {
        const char *text = find_plural (_current[i], context, msgid, n);
        if (text && *text) {
            return text;
        }
    }
    return n == 1 ? msgid : plural;
}
