// Copyright (c) 2026 Oleksiy Yakovenko
// MIT license, see the LICENSE file

// The Plural-Forms rule of a catalog, for example "nplurals=2; plural=(n != 1);". The expression has the operators of C.
// It is evaluated straight from the text: it is short, and this needs no memory.

#include "tinytext_private.h"
#include <string.h>

#define MAX_DEPTH 100
#define MAX_FORMS 100

typedef struct {
    const char *p;
    unsigned long n;
    int depth;
    int skip; // inside of a part whose value is not used, such as the other branch of ?:
    int error;
} parser_t;

static unsigned long
parse_conditional (parser_t *parser);

static void
skip_spaces (parser_t *parser) {
    while (*parser->p == ' ' || *parser->p == '\t') {
        parser->p++;
    }
}

static int
accept (parser_t *parser, const char *token) {
    skip_spaces (parser);
    size_t length = strlen (token);
    if (strncmp (parser->p, token, length)) {
        return 0;
    }
    parser->p += length;
    return 1;
}

static unsigned long
parse_unary (parser_t *parser) {
    if (parser->error || ++parser->depth > MAX_DEPTH) {
        parser->error = 1;
        return 0;
    }

    unsigned long value = 0;
    skip_spaces (parser);
    if (*parser->p == '!' && parser->p[1] != '=') {
        parser->p++;
        value = !parse_unary (parser);
    }
    else if (accept (parser, "(")) {
        value = parse_conditional (parser);
        if (!accept (parser, ")")) {
            parser->error = 1;
        }
    }
    else if (accept (parser, "n")) {
        value = parser->n;
    }
    else if (*parser->p >= '0' && *parser->p <= '9') {
        while (*parser->p >= '0' && *parser->p <= '9') {
            value = value * 10 + (unsigned long)(*parser->p++ - '0');
        }
    }
    else {
        parser->error = 1;
    }
    parser->depth--;
    return value;
}

static unsigned long
parse_product (parser_t *parser) {
    unsigned long value = parse_unary (parser);
    while (!parser->error) {
        skip_spaces (parser);
        char op = *parser->p;
        if (op != '*' && op != '/' && op != '%') {
            break;
        }
        parser->p++;
        unsigned long right = parse_unary (parser);
        if (op == '*') {
            value *= right;
        }
        else if (right == 0) {
            if (!parser->skip) {
                parser->error = 1;
            }
            value = 0;
        }
        else {
            value = op == '/' ? value / right : value % right;
        }
    }
    return value;
}

static unsigned long
parse_sum (parser_t *parser) {
    unsigned long value = parse_product (parser);
    while (!parser->error) {
        if (accept (parser, "+")) {
            value += parse_product (parser);
        }
        else if (accept (parser, "-")) {
            value -= parse_product (parser);
        }
        else {
            break;
        }
    }
    return value;
}

static unsigned long
parse_relation (parser_t *parser) {
    unsigned long value = parse_sum (parser);
    while (!parser->error) {
        if (accept (parser, "<=")) {
            value = value <= parse_sum (parser);
        }
        else if (accept (parser, ">=")) {
            value = value >= parse_sum (parser);
        }
        else if (accept (parser, "<")) {
            value = value < parse_sum (parser);
        }
        else if (accept (parser, ">")) {
            value = value > parse_sum (parser);
        }
        else {
            break;
        }
    }
    return value;
}

static unsigned long
parse_equality (parser_t *parser) {
    unsigned long value = parse_relation (parser);
    while (!parser->error) {
        if (accept (parser, "==")) {
            value = value == parse_relation (parser);
        }
        else if (accept (parser, "!=")) {
            value = value != parse_relation (parser);
        }
        else {
            break;
        }
    }
    return value;
}

static unsigned long
parse_and (parser_t *parser) {
    unsigned long value = parse_equality (parser);
    while (!parser->error && accept (parser, "&&")) {
        parser->skip += !value;
        unsigned long right = parse_equality (parser);
        parser->skip -= !value;
        value = value && right;
    }
    return value;
}

static unsigned long
parse_or (parser_t *parser) {
    unsigned long value = parse_and (parser);
    while (!parser->error && accept (parser, "||")) {
        parser->skip += !!value;
        unsigned long right = parse_and (parser);
        parser->skip -= !!value;
        value = value || right;
    }
    return value;
}

static unsigned long
parse_conditional (parser_t *parser) {
    if (parser->error || ++parser->depth > MAX_DEPTH) {
        parser->error = 1;
        return 0;
    }
    unsigned long value = parse_or (parser);
    if (!parser->error && accept (parser, "?")) {
        parser->skip += !value;
        unsigned long yes = parse_conditional (parser);
        parser->skip -= !value;
        if (!accept (parser, ":")) {
            parser->error = 1;
        }
        parser->skip += !!value;
        unsigned long no = parse_conditional (parser);
        parser->skip -= !!value;
        value = value ? yes : no;
    }
    parser->depth--;
    return value;
}

static int
evaluate (const char *expression, unsigned long n, unsigned long *value) {
    parser_t parser = { .p = expression, .n = n };
    *value = parse_conditional (&parser);
    skip_spaces (&parser);
    char end = *parser.p;
    return parser.error || (end != 0 && end != ';' && end != '\n' && end != '\r') ? -1 : 0;
}

// The text after key, inside of the line
static const char *
find_in_line (const char *line, const char *key) {
    size_t length = strlen (key);
    for (; *line && *line != '\n'; line++) {
        if (!strncmp (line, key, length)) {
            return line + length;
        }
    }
    return NULL;
}

void
tinytext_plural_parse_header (const char *header, tinytext_plural_rule_t *rule) {
    static const char field[] = "Plural-Forms:";

    rule->expression = NULL;
    rule->count = 2;

    const char *line = header;
    while (line && strncmp (line, field, sizeof (field) - 1)) {
        line = strchr (line, '\n');
        if (line) {
            line++;
        }
    }
    if (!line) {
        return;
    }

    const char *count_text = find_in_line (line, "nplurals=");
    const char *expression = find_in_line (line, " plural=");
    if (!expression) {
        expression = find_in_line (line, ";plural=");
    }
    if (!count_text || !expression) {
        return;
    }

    unsigned long count = 0;
    while (*count_text >= '0' && *count_text <= '9' && count <= MAX_FORMS) {
        count = count * 10 + (unsigned long)(*count_text++ - '0');
    }
    unsigned long value;
    if (count < 1 || count > MAX_FORMS || evaluate (expression, 1, &value)) {
        return;
    }

    rule->expression = expression;
    rule->count = count;
}

unsigned long
tinytext_plural_form (const tinytext_plural_rule_t *rule, unsigned long n) {
    if (!rule->expression) {
        return n != 1;
    }
    unsigned long form;
    if (evaluate (rule->expression, n, &form) || form >= rule->count) {
        return 0;
    }
    return form;
}
