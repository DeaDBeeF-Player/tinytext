// Copyright (c) 2026 Oleksiy Yakovenko
// MIT license, see the LICENSE file

// Which catalogs to try, and in which order

#include "tinytext_private.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#    include <windows.h>
#elif defined(__APPLE__)
#    include <CoreFoundation/CoreFoundation.h>
#endif

// "zh-Hans-CN" and the like (Windows, macOS) for the names which catalogs have
static const struct {
    const char *prefix;
    const char *language;
} aliases[] = {
    { "zh_Hans", "zh_CN" },
    { "zh_Hant", "zh_TW" },
    { "sr_Latn", "sr@latin" },
    { "sr_Cyrl", "sr" },
    { "no", "nb" },
};

static int
has_prefix (const char *name, const char *prefix) {
    size_t length = strlen (prefix);
    return !strncmp (name, prefix, length) && (name[length] == 0 || name[length] == '_');
}

static int
is_untranslated (const char *name) {
    return !strcmp (name, "C") || !strncmp (name, "C.", 2) || !strcmp (name, "POSIX");
}

// Try language[_territory][.codeset][@modifier] without the codeset: first all of it, then without the territory, then
// without the modifier, and the language alone, as gettext does.
// Returns the number of catalogs; *stop is set if no other language is to be tried.
static int
try_name (const char *name, tinytext_try_language_t try_language, void *user_data, int *stop) {
    int found = 0;
    char language[TINYTEXT_MAX_LANGUAGE];
    if (strlen (name) >= sizeof (language) || strpbrk (name, "/\\")) {
        return 0;
    }
    if (is_untranslated (name)) {
        *stop = 1;
        return 0;
    }

    strcpy (language, name);
    for (char *p = language; *p; p++) {
        if (*p == '-') {
            *p = '_';
        }
    }
    for (size_t i = 0; i < sizeof (aliases) / sizeof (aliases[0]); i++) {
        if (has_prefix (language, aliases[i].prefix)) {
            strcpy (language, aliases[i].language);
            break;
        }
    }

    char modifier[TINYTEXT_MAX_LANGUAGE] = "";
    char *at = strchr (language, '@');
    if (at) {
        strcpy (modifier, at);
        *at = 0;
    }
    char *codeset = strchr (language, '.');
    if (codeset) {
        *codeset = 0;
    }
    char territory[TINYTEXT_MAX_LANGUAGE] = "";
    char *underscore = strchr (language, '_');
    if (underscore) {
        strcpy (territory, underscore);
        *underscore = 0;
    }
    if (!*language || *language == '.') {
        return 0;
    }

    for (int with_modifier = *modifier != 0; with_modifier >= 0; with_modifier--) {
        for (int with_territory = *territory != 0; with_territory >= 0; with_territory--) {
            char candidate[TINYTEXT_MAX_LANGUAGE * 3];
            snprintf (
                candidate,
                sizeof (candidate),
                "%s%s%s",
                language,
                with_territory ? territory : "",
                with_modifier ? modifier : "");
            found += try_language (candidate, user_data);
        }
    }

    // the texts of the program are English: don't go on to a language which the user likes less
    if (!strcmp (language, "en")) {
        *stop = 1;
    }
    return found;
}

static void
try_list (const char *list, tinytext_try_language_t try_language, void *user_data) {
    int stop = 0;
    while (*list && !stop) {
        size_t length = strcspn (list, ":");
        char name[TINYTEXT_MAX_LANGUAGE];
        if (length > 0 && length < sizeof (name)) {
            memcpy (name, list, length);
            name[length] = 0;
            try_name (name, try_language, user_data, &stop);
        }
        list += length;
        if (*list == ':') {
            list++;
        }
    }
}

#if defined(_WIN32)
// Only the first language which has a catalog is used: the user did not ask for a mix of languages
static void
try_system_languages (tinytext_try_language_t try_language, void *user_data) {
    wchar_t names[1024];
    ULONG count = 0;
    ULONG size = sizeof (names) / sizeof (names[0]);
    if (!GetUserPreferredUILanguages (MUI_LANGUAGE_NAME, &count, names, &size)) {
        return;
    }
    int stop = 0;
    for (const wchar_t *p = names; *p && !stop; p += wcslen (p) + 1) {
        char name[TINYTEXT_MAX_LANGUAGE];
        if (!WideCharToMultiByte (CP_UTF8, 0, p, -1, name, sizeof (name), NULL, NULL)) {
            continue;
        }
        if (try_name (name, try_language, user_data, &stop)) {
            return;
        }
    }
}
#elif defined(__APPLE__)
// The same for macOS, where programs which are not started from a terminal have no language in the environment
static void
try_system_languages (tinytext_try_language_t try_language, void *user_data) {
    CFArrayRef names = CFLocaleCopyPreferredLanguages ();
    if (!names) {
        return;
    }
    int stop = 0;
    int found = 0;
    for (CFIndex i = 0; i < CFArrayGetCount (names) && !found && !stop; i++) {
        char name[TINYTEXT_MAX_LANGUAGE];
        if (CFStringGetCString (CFArrayGetValueAtIndex (names, i), name, sizeof (name), kCFStringEncodingUTF8)) {
            found = try_name (name, try_language, user_data, &stop);
        }
    }
    CFRelease (names);
}
#endif

static const char *
get_variable (const char *name) {
    const char *value = getenv (name);
    return value && *value ? value : NULL;
}

void
tinytext_find_languages (const char *languages, tinytext_try_language_t try_language, void *user_data) {
    if (languages && *languages) {
        try_list (languages, try_language, user_data);
        return;
    }

    const char *locale = get_variable ("LC_ALL");
    if (!locale) {
        locale = get_variable ("LC_MESSAGES");
    }
    if (!locale) {
        locale = get_variable ("LANG");
    }
    // The "C" locale wins over LANGUAGE, as in gettext: scripts set it to get the untranslated texts
    if (locale && is_untranslated (locale)) {
        return;
    }
    languages = get_variable ("LANGUAGE");
    if (languages) {
        try_list (languages, try_language, user_data);
    }
    else if (locale) {
        try_list (locale, try_language, user_data);
    }
#if defined(_WIN32) || defined(__APPLE__)
    else {
        try_system_languages (try_language, user_data);
    }
#endif
}
