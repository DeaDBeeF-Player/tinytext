# tinytext

A minimal gettext replacement: a small C library which translates the user-visible strings of a program, from `.mo`
files or from tables compiled into the program.

**Status: just started. The repository has no code yet; this file describes what is planned.**

## Goals

- **Small**: a few C files with one public header, and no dependencies but the C library.
- **Two sources of translations**, with the same lookup rules:
  - `.mo` files in the usual folders (`<localedir>/<language>/LC_MESSAGES/<name>.mo`), for programs which ship data files;
  - a generated C file with the tables of all languages, for libraries which ship as a single binary.
- **Linked dynamically or statically.** Linked dynamically, a program and its plugins share one set of translations.
  Linked statically into a library, the symbols are hidden, so that several copies can live in one process.
- **`.po` files stay the source.** The usual tools (`xgettext`, `msgmerge`, translation services) keep working for
  extraction and translation. Building a program needs only the compiler which comes with tinytext, not gettext.
- **English (the source string) is the fallback**, always: without a catalog, without a translation, before the
  initialization.
- Contexts and plural forms are supported. All text is UTF-8.

## Building

The sources are in `src/`. There is no build system: add the files to the build of the program or library which uses
tinytext, as a dynamic library or compiled in.

## Not goals

- Character set conversion, several text domains in one copy of the library, formatting of numbers and dates.
- Extracting strings and editing or merging `.po` files.

## Planned interface

The names may change until the first version.

```c
int tinytext_init (const char *localedir, const char *name, const char *language); // .mo files
int tinytext_init_table (const tinytext_table_t *table, const char *language);     // compiled in
const char *tinytext_language (void); // the language which was really loaded, NULL if none

const char *tinytext_get (const char *context, const char *msgid);
const char *tinytext_get_plural (const char *context, const char *msgid, const char *plural, unsigned long n);
```

With `language` NULL the language comes from the environment. Initializing again switches the language; strings which were
returned before stay valid.

## License

MIT, see [LICENSE](LICENSE).
