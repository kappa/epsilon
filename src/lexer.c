#include "token.h"

#include <inttypes.h>
#include <string.h>

static const char *const tok_names[] = {
    "EOF", "NAME", "PNAME", "NUMBER", "RADIX", "QUOTED", "STRING",
    "BEGIN", "END", "STOP", "GOTO", "YES", "WORD", "VECTOR", "WORDS_OF", "CONST", "CODE", "PROC", "CLOSED", "OPEN",
    "COMMA", "COLON", "SEMI", "ASSIGN", "EQ", "QUESTION", "LPAREN", "RPAREN", "LBRACK", "RBRACK", "STAR",
    "PLUS", "MINUS", "TIMES", "SLASH", "AND", "OR", "XOR", "SHL", "SHR", "UP",
    "LT", "LE", "GT", "GE", "NE", "IN", "NOTIN",
};
_Static_assert(sizeof tok_names / sizeof tok_names[0] == T_NOTIN + 1, "tok_names out of sync with TokKind");

const char *tok_name(TokKind k) {
    if ((size_t)k >= sizeof tok_names / sizeof tok_names[0]) return "?";
    return tok_names[k];
}

static const struct { const char *word; TokKind kind; } keywords[] = {
    { "начало", T_BEGIN }, { "конец", T_END }, { "стоп", T_STOP }, { "на", T_GOTO }, { "да", T_YES },
    { "слово", T_WORD }, { "слова", T_WORD }, { "список", T_VECTOR }, { "списки", T_VECTOR },
    { "слов", T_WORDS_OF }, { "константа", T_CONST }, { "константы", T_CONST },
    { "код", T_CODE }, { "коды", T_CODE }, { "процедура", T_PROC },
    { "замкнутая", T_CLOSED }, { "открытая", T_OPEN },
    /* LS Appendix E: the spellings of [PR74]. `vector of words` is folded by join_spaced. */
    { "begin", T_BEGIN }, { "end", T_END }, { "stop", T_STOP }, { "goto", T_GOTO }, { "yes", T_YES },
    { "word", T_WORD }, { "vector", T_VECTOR }, { "const", T_CONST }, { "code", T_CODE },
    { "procedure", T_PROC }, { "closed", T_CLOSED }, { "open", T_OPEN },
};

/* Longest spellings first so prefix matching is maximal munch. `canonical`
   marks an ASCII alias. */
static const struct { const char *text; TokKind kind; const char *canonical; } operators[] = {
    { ":=", T_ASSIGN, NULL }, { "<<", T_SHL, "←" }, { ">>", T_SHR, "→" }, { "<=", T_LE, "≤" },
    { ">=", T_GE, "≥" }, { "!=", T_NE, "≠" }, { "!~", T_NOTIN, "∉" },
    { ",", T_COMMA, NULL }, { ":", T_COLON, NULL }, { ";", T_SEMI, NULL }, { "=", T_EQ, NULL },
    { "?", T_QUESTION, NULL }, { "(", T_LPAREN, NULL }, { ")", T_RPAREN, NULL }, { "[", T_LBRACK, NULL },
    { "]", T_RBRACK, NULL }, { "*", T_STAR, NULL }, { "+", T_PLUS, NULL }, { "/", T_SLASH, NULL },
    { "&", T_AND, NULL }, { "<", T_LT, NULL }, { ">", T_GT, NULL },
    { "-", T_MINUS, NULL }, { "|", T_OR, "∨" }, { "^", T_XOR, "⊕" }, { "@", T_UP, "↑" }, { "~", T_IN, "∈" },
    { "×", T_TIMES, NULL }, { "∨", T_OR, NULL }, { "⊕", T_XOR, NULL },
    { "←", T_SHL, NULL }, { "→", T_SHR, NULL }, { "↑", T_UP, NULL }, { "≤", T_LE, NULL },
    { "≥", T_GE, NULL }, { "≠", T_NE, NULL }, { "∈", T_IN, NULL }, { "∉", T_NOTIN, NULL },
};

typedef struct {
    Arena *a; Diag *d; bool strict;
    bool begun;                       /* a T_BEGIN has been pushed; strict applies from there */
    const char *p, *end;
    SrcLoc loc;                       /* of *p */
    TokenVec toks;
} Lexer;

static bool is_letter(uint32_t c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= 0x410 && c <= 0x44F) || c == 0x401 || c == 0x451 ||
           (c >= 0x391 && c <= 0x3A9) || (c >= 0x3B1 && c <= 0x3C9);
}
static bool is_digit(uint32_t c) { return c >= '0' && c <= '9'; }
static bool is_space(uint32_t c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

/* Decodes the code point at lx->p without consuming it. */
static uint32_t peek(Lexer *lx, int *len) {
    uint32_t cp;
    *len = utf8_decode(lx->p, lx->end, &cp);
    if (!*len) diag_fail(lx->d, E_BAD_UTF8, lx->loc, "invalid UTF-8 byte 0x%02X", (unsigned)(unsigned char)*lx->p);
    return cp;
}

static void advance(Lexer *lx, uint32_t cp, int len) {
    lx->p += len;
    if (cp == '\n') { lx->loc.line++; lx->loc.col = 1; }
    else lx->loc.col++;
}

/* Consumes a maximal run of letters and digits. */
static void scan_run(Lexer *lx) {
    while (lx->p < lx->end) {
        int len; uint32_t cp = peek(lx, &len);
        if (!is_letter(cp) && !is_digit(cp)) return;
        advance(lx, cp, len);
    }
}

static void push(Lexer *lx, TokKind kind, const char *text, size_t len, SrcLoc loc) {
    Token t = { kind, arena_strndup(lx->a, text, len), (uint32_t)len, loc };
    VEC_PUSH(lx->a, lx->toks, t);
}

static TokKind classify_run(const char *s, size_t len) {
    bool all_digits = true;
    for (size_t i = 0; i < len; i++)
        if (!is_digit((unsigned char)s[i])) { all_digits = false; break; }
    if (all_digits) return T_NUMBER;
    for (size_t i = 0; i < sizeof keywords / sizeof keywords[0]; i++)
        if (strlen(keywords[i].word) == len && memcmp(keywords[i].word, s, len) == 0) return keywords[i].kind;
    return is_digit((unsigned char)s[0]) ? T_PNAME : T_NAME;
}

/* `'…'` and `"…"`: one line, no escapes. */
static void lex_quoted(Lexer *lx, char delim, TokKind kind) {
    SrcLoc open = lx->loc;
    advance(lx, (uint32_t)delim, 1);
    const char *start = lx->p;
    for (;;) {
        if (lx->p == lx->end || *lx->p == '\n' || *lx->p == '\r')
            diag_fail(lx->d, E_UNTERMINATED_QUOTE, open, "quotation not closed before end of line or file");
        int len; uint32_t cp = peek(lx, &len);
        if (cp == (uint32_t)delim) break;
        if (cp == 0) diag_fail(lx->d, E_BAD_CHAR, lx->loc, "character U+0000 is not allowed inside quotes");
        advance(lx, cp, len);
    }
    push(lx, kind, start, (size_t)(lx->p - start), open);
    advance(lx, (uint32_t)delim, 1);
}

/* docs/source-text.md, "Comments": `{ … }`, as [PR74] prints its notes; no nesting. */
static void skip_comment(Lexer *lx) {
    SrcLoc open = lx->loc;
    if (lx->strict) diag_fail(lx->d, E_COMMENT_IN_STRICT, open, "a comment in braces is not allowed under --strict-1972");
    for (;;) {
        if (lx->p == lx->end) diag_fail(lx->d, E_UNTERMINATED_COMMENT, open, "the comment opened here is not closed by '}'");
        int len; uint32_t cp = peek(lx, &len);
        advance(lx, cp, len);
        if (cp == '}') return;
    }
}

static void lex_operator(Lexer *lx, uint32_t cp) {
    size_t left = (size_t)(lx->end - lx->p);
    for (size_t i = 0; i < sizeof operators / sizeof operators[0]; i++) {
        size_t n = strlen(operators[i].text);
        if (n > left || memcmp(operators[i].text, lx->p, n) != 0) continue;
        if (operators[i].canonical && lx->strict && lx->begun)
            diag_fail(lx->d, E_ALIAS_IN_STRICT, lx->loc,
                      "ASCII alias '%s' for '%s' is not allowed under --strict-1972",
                      operators[i].text, operators[i].canonical);
        push(lx, operators[i].kind, lx->p, n, lx->loc);
        lx->p += n;
        lx->loc.col += (operators[i].text[0] & 0x80) ? 1 : (uint32_t)n;   /* non-ASCII ones are one code point */
        return;
    }
    if (cp == 0x2212)
        diag_fail(lx->d, E_BAD_CHAR, lx->loc, "character U+2212 (minus sign) is not an EPSILON symbol; subtraction is written '-'");
    diag_fail(lx->d, E_BAD_CHAR, lx->loc, "character U+%04lX is not an EPSILON symbol", (unsigned long)cp);
}

/* LS §3.6: free text between a procedure header and its `начало` or `begin` (an open one too, PR74 p. 427).
   Stops in front of that run, which is then lexed normally. */
static void skip_annotation(Lexer *lx) {
    static const char begin[] = "начало";
    bool english = !lx->strict;
    SrcLoc from = lx->loc;
    while (lx->p < lx->end) {
        int len; uint32_t cp = peek(lx, &len);
        if (!is_letter(cp) && !is_digit(cp)) { advance(lx, cp, len); continue; }
        const char *start = lx->p; SrcLoc at = lx->loc;
        scan_run(lx);
        size_t run = (size_t)(lx->p - start);
        if ((run == sizeof begin - 1 && memcmp(start, begin, run) == 0) || (english && run == 5 && memcmp(start, "begin", 5) == 0)) {
            lx->p = start; lx->loc = at;
            return;
        }
    }
    diag_fail(lx->d, E_SYNTAX, lx->loc,
              "end of file in the annotation starting at %" PRIu32 ":%" PRIu32 "; expected 'начало'",
              from.line, from.col);
}

TokenVec lex(Arena *a, Diag *d, const char *src, size_t n, bool strict, uint32_t file) {
    Lexer lx = { a, d, strict, false, src, src + n, { 1, 1, 0, file }, { 0 } };
    if (n >= 3 && memcmp(src, "\xEF\xBB\xBF", 3) == 0) lx.p += 3;

    bool in_header = false;        /* inside a procedure header */
    unsigned depth = 0;               /* parentheses open in that header */
    for (;;) {
        int len; uint32_t cp = 0;
        while (lx.p < lx.end && is_space(cp = peek(&lx, &len))) advance(&lx, cp, len);
        if (lx.p == lx.end) break;
        if (cp == '{') { skip_comment(&lx); continue; }

        const char *start = lx.p; SrcLoc at = lx.loc;
        if (is_letter(cp) || is_digit(cp)) {
            scan_run(&lx);
            size_t run = (size_t)(lx.p - start);
            TokKind kind = classify_run(start, run);
            if (strict && kind >= T_BEGIN && kind <= T_OPEN && !(*start & 0x80))
                diag_fail(d, E_ALIAS_IN_STRICT, at, "the English keyword '%.*s' is not allowed under --strict-1972", (int)run, start);
            push(&lx, kind, start, run, at);
        } else if (cp == '\'') {
            lex_quoted(&lx, '\'', T_QUOTED);
        } else if (cp == '"') {
            lex_quoted(&lx, '"', T_STRING);
        } else {
            lex_operator(&lx, cp);
        }

        switch (lx.toks.data[lx.toks.len - 1].kind) {
        case T_BEGIN: lx.begun = true; break;
        case T_CLOSED: case T_OPEN: in_header = true; depth = 0; break;
        case T_LPAREN: if (in_header) depth++; break;
        case T_RPAREN: if (in_header && depth) depth--; break;
        case T_SEMI:
            if (in_header && !depth) { in_header = false; skip_annotation(&lx); }
            break;
        default: break;
        }
    }
    push(&lx, T_EOF, "", 0, lx.loc);
    return lx.toks;
}

static bool is_name_part(TokKind k) { return k == T_NAME || k == T_PNAME; }
static bool is_word(const Token *t, const char *word) { return t->kind == T_NAME && strcmp(t->text, word) == 0; }

/* docs/source-text.md, "Numbers in another radix": a name that begins 0b, 0o, 0d or 0x is a number,
   and never a program name. Gives the radix, 0 for any other name. bare: 0b alone is allowed, the
   start of a code pattern whose first position is `*`. */
static unsigned radix_of(Diag *d, const Token *tok, bool bare) {
    static const char *const digits = "0123456789abcdef";
    const char *s = tok->text;
    if (s[0] != '0') return 0;
    if (!strncmp(s + 1, "х", 2) || !strncmp(s + 1, "о", 2))
        diag_fail(d, E_BAD_DIGIT, tok->loc, "'%s' begins with a Cyrillic letter; the prefix of a number is the Latin 0x or 0o", s);
    unsigned radix = s[1] == 'b' ? 2 : s[1] == 'o' ? 8 : s[1] == 'd' ? 10 : s[1] == 'x' ? 16 : 0;
    if (!radix) return 0;
    if (!s[2] && !(bare && radix == 2)) diag_fail(d, E_BAD_DIGIT, tok->loc, "'%s' has no digits after its prefix", s);
    for (const char *p = s + 2; *p; p++) {
        const char *at = (*p & 0x80) ? NULL : strchr(digits, *p >= 'A' && *p <= 'F' ? *p + 32 : *p);
        if (!at || (unsigned)(at - digits) >= radix)
            diag_fail(d, E_BAD_DIGIT, tok->loc, "'%s' is a number in base %u, and holds a character that is not one of its digits%s",
                      s, radix, (*p & 0x80) ? " (the digits A to F are Latin letters)" : "");
    }
    return radix;
}

bool radix_value(const Token *t, uint64_t max, uint64_t *v) {
    unsigned radix = t->text[1] == 'b' ? 2 : t->text[1] == 'o' ? 8 : t->text[1] == 'd' ? 10 : 16;
    *v = 0;
    for (uint32_t i = 2; i < t->len; i++) {
        char c = t->text[i];
        unsigned digit = c <= '9' ? (unsigned)(c - '0') : (unsigned)((c | 32) - 'a') + 10;
        if (*v > (max - digit) / radix) return false;
        *v = *v * radix + digit;
    }
    return true;
}

TokenVec join_spaced(Arena *a, Diag *d, const Token *t, size_t n, bool strict) {
    TokenVec v = { 0 };
    bool bits = false;                /* inside a constant or code declaration: bit groups, LS §3.4 */
    for (size_t i = 0, j; i < n; i = j) {
        Token tok = t[i];
        bool name = is_name_part(tok.kind), threes = tok.len <= 3;
        j = i + 1;
        if (tok.kind == T_CONST || tok.kind == T_CODE) bits = true;
        else if (tok.kind == T_SEMI) bits = false;
        if (v.len && v.data[v.len - 1].kind == T_VECTOR && !(v.data[v.len - 1].text[0] & 0x80) && is_word(&tok, "of") && j < n && is_word(&t[j], "words")) {
            VEC_PUSH(a, v, (Token){ T_WORDS_OF, "of words", 8, tok.loc });
            j++;
            continue;
        }
        if (name)
            while (j < n && (is_name_part(t[j].kind) || t[j].kind == T_NUMBER)) j++;
        else if (tok.kind == T_NUMBER)
            for (; j < n && t[j].kind == T_NUMBER; j++) threes = threes && t[j].len == 3;
        if (j > i + 1) {
            size_t len = 0;
            for (size_t k = i; k < j; k++) len += t[k].len;
            char *text = arena_alloc(a, len + 1);
            for (size_t k = i, at = 0; k < j; at += t[k++].len) memcpy(text + at, t[k].text, t[k].len);
            tok.text = text;
            tok.len = (uint32_t)len;
        }
        bool radix = name && !strict && radix_of(d, &tok, bits && j < n && t[j].kind == T_STAR);
        if (radix) tok.kind = T_RADIX;
        if (j > i + 1) {
            if (radix) {                              /* groups of one length; the first, after the prefix, may be shorter */
                size_t first = t[i].len > 2 ? i : i + 1;
                threes = t[first].len - (first == i ? 2 : 0) <= t[j - 1].len;
                for (size_t k = first + 1; k < j; k++) threes = threes && t[k].len == t[j - 1].len;
            }
            if (name && !radix) VEC_PUSH(a, d->joins, tok.loc);
            else if (!threes && (radix || !bits))
                diag_warn(d, W_JOINED_NUMBER, tok.loc, "the digit groups '%s %s…' are read as one number, %s", t[i].text, t[i + 1].text, tok.text);
        }
        VEC_PUSH(a, v, tok);
    }
    return v;
}
