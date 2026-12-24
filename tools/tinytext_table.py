#!/usr/bin/env python3
# Copyright (c) 2026 Oleksiy Yakovenko
# MIT license, see the LICENSE file

"""Makes a C file with the translations of all languages, for tinytext_init_table.

    tinytext_table.py [--optional] [--msgfmt PROGRAM] --name NAME -o FILE.c LANGUAGE.po...

The file defines the array "const tinytext_table_t NAME[]". The language is the name of the .po file. The tool msgfmt of
gettext compiles the .po files. Without it the script fails; with --optional it prints a warning and makes an empty
table, so that the program is built in English.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

HEADER = """// Made by tinytext_table.py, do not edit

#include "tinytext.h"

// declared before the definition: the symbol is hidden, as those of tinytext are
extern TINYTEXT_API const tinytext_table_t %s[];
"""


def compile_po(msgfmt, path, folder):
    output = os.path.join(folder, "out.mo")
    # the byte order is fixed, so that the result does not depend on the computer; tinytext does not use the hash table
    subprocess.run([msgfmt, "--no-hash", "--endianness=little", "-o", output, path], check=True)
    with open(output, "rb") as file:
        return file.read()


def main():
    parser = argparse.ArgumentParser(description="Makes a C file with translations for tinytext_init_table.")
    parser.add_argument("--name", required=True, help="name of the array")
    parser.add_argument("--msgfmt", default="msgfmt", help="the program msgfmt")
    parser.add_argument("--optional", action="store_true", help="without msgfmt make an empty table")
    parser.add_argument("-o", "--output", required=True)
    parser.add_argument("po", nargs="*")
    args = parser.parse_args()
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", args.name):
        parser.error("the name must be a C identifier")

    files = sorted(args.po)
    if files and not shutil.which(args.msgfmt):
        if not args.optional:
            sys.exit("error: msgfmt not found (it is a part of gettext)")
        print("warning: msgfmt not found (it is a part of gettext), building without translations", file=sys.stderr)
        files = []

    text = [HEADER % args.name]
    entries = []
    with tempfile.TemporaryDirectory() as folder:
        for index, path in enumerate(files):
            language = os.path.splitext(os.path.basename(path))[0]
            if not re.fullmatch(r"[A-Za-z0-9_@]+", language):
                sys.exit("error: %s: the file name is not a language" % path)
            data = compile_po(args.msgfmt, path, folder)
            text.append("\n// %s\nstatic const unsigned char data_%d[] = {\n" % (language, index))
            for start in range(0, len(data), 24):
                text.append("    " + ",".join(str(byte) for byte in data[start:start + 24]) + ",\n")
            text.append("};\n")
            entries.append('    { "%s", data_%d, sizeof (data_%d) },\n' % (language, index, index))

    text.append("\nconst tinytext_table_t %s[] = {\n" % args.name)
    text += entries
    text.append("    { NULL, NULL, 0 },\n};\n")
    with open(args.output, "w", encoding="utf-8", newline="\n") as file:
        file.write("".join(text))


if __name__ == "__main__":
    main()
