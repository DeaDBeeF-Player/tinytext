# Working notes for agents

tinytext is a small C library which replaces the runtime part of gettext. What it is meant to do, and what not, is in
[README.md](README.md).

- Plain C99, and no dependencies but the C library; on macOS also CoreFoundation, for the languages of the user. It must
  build for Linux, macOS and Windows.
- The sources are in `src/`. Don't add a build system: tinytext is built by the build system of the program which uses it,
  so the sources must compile without generated files or a configuration step.
- Keep it small. A feature which is not in the goals of the README needs the maintainer's decision first.
- Catalogs are input from outside: a damaged file must never crash the program or make it read out of bounds.
- There are no locks. The program sets the language on its main thread before other threads look up strings. A lookup only
  reads (no hidden caches), so that lookups from several threads are fine, and catalogs are never freed.
- Keep the code, the documentation and the commit messages project-agnostic: do not tie them to a program which uses
  tinytext.
- Source files don't carry the full license text. They start with the copyright line and a reference to the LICENSE file:

  ```c
  // Copyright (c) 2026 Oleksiy Yakovenko
  // MIT license, see the LICENSE file
  ```

- Plans and backlogs are not kept in this repository, and their item numbers are never written into files or commit
  messages.
