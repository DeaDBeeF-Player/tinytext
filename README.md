![tinytext mascot](docs/images/tinytext-mascot.jpg)

# tinytext

A minimal gettext replacement: a small C library which translates the user-visible strings of a program, from `.mo`
files or from tables compiled into the program.

**Status: translations from `.mo` files work. The tables which are compiled into the program are planned.**

## Goals

- **Small**: a few C files with one public header, and no dependencies but the C library.
- **Two sources of translations**, with the same lookup rules:
  - `.mo` files in the usual folders (`<localedir>/<language>/LC_MESSAGES/<name>.mo`), for programs which ship data files;
  - (planned) a generated C file with the tables of all languages, for libraries which ship as a single binary.
- **Linked dynamically or statically.** Linked dynamically, a program and its plugins share one set of translations.
  Linked statically into a library, the symbols are hidden, so that several copies can live in one process.
- **`.po` files stay the source.** The usual tools (`xgettext`, `msgmerge`, translation services) keep working, and
  `msgfmt` makes the `.mo` files. gettext is only a tool for developers and builds: programs don't link or ship it.
- **English (the source string) is the fallback**, always: without a catalog, without a translation, before the
  initialization.
- Contexts and plural forms are supported. All text is UTF-8.

## Building

The sources are in `src/`. There is no build system: add the files to the build of the program or library which uses
tinytext:

- as a dynamic library: define `TINYTEXT_BUILD` for the files of tinytext;
- compiled in: define `TINYTEXT_STATIC` for the files of tinytext and for the code which uses them. The symbols are
  hidden then.

## Not goals

- Character set conversion, several text domains in one copy of the library, formatting of numbers and dates.
- Extracting strings and editing or merging `.po` files.

## Use

```c
#include "tinytext.h"

// <localedir>/<language>/LC_MESSAGES/myprogram.mo; NULL: the language of the environment
tinytext_init ("/usr/share/locale", "myprogram", NULL);

puts (_("Hello"));
printf (P_("%d file\n", "%d files\n", count), count);
puts (C_("verb", "Open"));
```

The functions and macros are described in [src/tinytext.h](src/tinytext.h). The keywords for `xgettext`:
`--keyword=_ --keyword=N_ --keyword=C_:1c,2 --keyword=P_:1,2`.

## License

MIT, see [LICENSE](LICENSE).
