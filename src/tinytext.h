// Copyright (c) 2026 Oleksiy Yakovenko
// MIT license, see the LICENSE file

// tinytext: a minimal gettext replacement, which translates the texts of a program with .mo files. See README.md.

#ifndef TINYTEXT_H
#define TINYTEXT_H

// How the library is linked:
// - TINYTEXT_STATIC: compiled into the program or library which uses it. The symbols are hidden, so that several copies
//   can live in one process. Define it for the sources of tinytext and for the code which uses them.
// - otherwise it is a dynamic library. Define TINYTEXT_BUILD for the sources of tinytext only.
#if defined(TINYTEXT_STATIC)
// On Windows only a library which exports all its symbols (--export-all-symbols of MinGW) needs it. clang tells the linker
// to leave out hidden symbols then; gcc doesn't know the attribute there.
#    if defined(_WIN32) && !defined(__clang__)
#        define TINYTEXT_API
#    else
#        define TINYTEXT_API __attribute__ ((visibility ("hidden")))
#    endif
#elif defined(_WIN32)
#    if defined(TINYTEXT_BUILD)
#        define TINYTEXT_API __declspec(dllexport)
#    else
#        define TINYTEXT_API __declspec(dllimport)
#    endif
#else
#    define TINYTEXT_API __attribute__ ((visibility ("default")))
#endif

// The result is a format string with the same arguments as parameter x: lets the compiler check printf calls
#if defined(__GNUC__) || defined(__clang__)
#    define TINYTEXT_FORMAT_ARG(x) __attribute__ ((format_arg (x)))
#else
#    define TINYTEXT_FORMAT_ARG(x)
#endif

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Load <localedir>/<language>/LC_MESSAGES/<name>.mo and use it for all lookups from now on.
//
// language is a locale name ("de", "pt_BR", "sr@latin", also "zh-Hans-CN"), or a list of them separated by colons, the
// preferred one first. NULL or "" takes it from the environment, like gettext: LANGUAGE, LC_ALL, LC_MESSAGES, LANG; and
// on Windows and macOS, if none of them is set, from the settings of the user. "de_AT" also finds "de".
//
// A text which a catalog lacks is taken from the next one, as in gettext: "pt_BR" and then "pt", then the next language
// of the list. "en" ends the list, since the texts in the program are English.
//
// Returns 0, or -1 if there is no catalog for the language: then the lookups return the texts of the program.
//
// Call it on the main thread, before other threads look up texts: there is no lock. It can be called again to switch
// the language; the texts which were returned before stay valid.
TINYTEXT_API int
tinytext_init (const char *localedir, const char *name, const char *language);

// The catalogs of all languages, compiled into the program: tools/tinytext_table.py makes a C file with such an array.
// The last entry has the language NULL.
typedef struct {
    const char *language;
    const void *data; // the content of the .mo file
    size_t size;
} tinytext_table_t;

// Like tinytext_init, with compiled-in catalogs in place of the .mo files. The table must stay valid.
TINYTEXT_API int
tinytext_init_table (const tinytext_table_t *table, const char *language);

// The name of the loaded catalog (the preferred one), for example "de", or NULL if there is none
TINYTEXT_API const char *
tinytext_language (void);

// The translation of msgid, or msgid itself if there is none. context can be NULL.
TINYTEXT_API const char *
tinytext_get (const char *context, const char *msgid) TINYTEXT_FORMAT_ARG (2);

// The translation in the plural form for n; without one, msgid if n is 1, and plural otherwise. context can be NULL.
TINYTEXT_API const char *
tinytext_get_plural (const char *context, const char *msgid, const char *plural, unsigned long n)
    TINYTEXT_FORMAT_ARG (2) TINYTEXT_FORMAT_ARG (3);

#ifdef __cplusplus
}
#endif

// The macros for marking texts; xgettext needs --keyword=_ --keyword=N_ --keyword=C_:1c,2 --keyword=P_:1,2
#ifndef TINYTEXT_NO_MACROS
#    define _(s) tinytext_get (NULL, s)
#    define C_(context, s) tinytext_get (context, s)
#    define P_(s, plural, n) tinytext_get_plural (NULL, s, plural, n)
// Only marks the text, for example in a static array; it is to be translated with _() later
#    define N_(s) s
#endif

#endif // TINYTEXT_H
