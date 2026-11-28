# Source text

**Status: implemented.**

How the translator reads a source file, on every machine: the encoding, the
letters, the reserved words in both languages, the ASCII aliases, and spaces
inside names and numbers. The header before `начало` has its own document,
`docs/program-header.md`.

## Encoding, letters and reserved words

LS §3.2–3.3 leave the source encoding implementation-defined. Source files are UTF-8.

- Whitespace (space, tab, CR, LF) separates tokens. Inside a name or a number it means nothing; see [Spaces inside names and numbers](#spaces-inside-names-and-numbers). A leading UTF-8 BOM is skipped.
- Letters: Latin `A–Z a–z`, Cyrillic U+0410–U+044F plus `Ё ё`, Greek U+0391–U+03A9 and U+03B1–U+03C9.
- Reserved words (exact lowercase spelling): `начало конец стоп на да слово список константа код процедура замкнутая открытая слов`, plus plural declarators `слова списки константы коды`, which lex to the same token kind as their singular; and their English spellings, see [English spellings](#english-spellings).
- The header words `язык машина описание описания библиотека нужно` and `language machine description descriptions library needs` are not reserved: after `начало` they are ordinary names.
- Invalid UTF-8 anywhere in the source, including inside quoted code names and
  annotations, is `E_BAD_UTF8`.
- Subtraction is the ASCII `-` and nothing else. The minus sign U+2212, which
  LS uses in its examples, is not a symbol here (`E_BAD_CHAR`, with a hint):
  in most fonts it cannot be told from the hyphen. No other dash is accepted
  either.
- Eleven operators are written with one character outside ASCII. Each has an
  ASCII alias, rejected with `E_ALIAS_IN_STRICT` under `--strict-1972`:

| Operator | `×` | `∨` | `⊕` | `←` | `→` | `↑` | `≤` | `≥` | `≠` | `∈` | `∉` |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Code point | U+00D7 | U+2228 | U+2295 | U+2190 | U+2192 | U+2191 | U+2264 | U+2265 | U+2260 | U+2208 | U+2209 |
| Alias | `*` | `\|` | `^` | `<<` | `>>` | `@` | `<=` | `>=` | `!=` | `~` | `!~` |

  These eleven and the Greek letters are the only characters of the language
  outside ASCII and the Russian alphabet.

`*` always lexes as `T_STAR`; the parser accepts it as `×` in expressions and vector declarations unless strict.

Names are case-sensitive and never normalised. Latin `A` and Cyrillic `А` are
different names; `W_CONFUSABLE` warns when a new implicit scalar looks
identical to an existing name.

## Comments

EPSILON as defined has no comments: the only free text is the one after a
procedure header (LS §3.6). Here a program may carry explanations in braces:

```
начало
    {Сумма чисел от 1 до 10}
    i:=0; s:=0;
М1: i:=i+1;            {счётчик}
    s:=s+i;
    i<10? да М1;
    стоп
конец*
```

The notation is the authors' own: their 1973 paper prints its notes on
EPSILON listings in braces (PR74 pp. 426–434), and says they are not part of
the program. Braces are no symbols of the language, so no existing program
changes meaning.

- A comment begins at `{` and ends at the first `}` after it. It may run
  over several lines. Comments do not nest: a `{` inside one is text.
- A comment may stand wherever a space may, in the header as well as in the
  program text. It separates nothing that a space would not: `id {note}
  list` is the name `idlist`, as `id list` is.
- Inside a comment nothing is read: quotes, `начало`, `конец*` and `;` mean
  nothing there. It must still be valid UTF-8.
- Inside a quoted code name or a string a brace is an ordinary character:
  `код '{'=…` declares a code named `{`.
- In the free text after a procedure header braces mean nothing either: that
  text ends at `начало` whatever it contains.
- A comment that is not closed is `E_UNTERMINATED_COMMENT`, reported where it
  opens. A `}` with no comment open is `E_BAD_CHAR`.
- `--strict-1972` rejects a comment, `E_COMMENT_IN_STRICT`.
- `epsilon tokens` does not show comments.

## English spellings

The authors' 1973 programs are printed with English keywords (PR74
pp. 426–434; LS Appendix E). Every keyword and header word has an English
spelling beside the Russian one. There is no mode: either spelling is
accepted anywhere.

| Russian | English |
|---|---|
| `начало` | `begin` |
| `конец` | `end` |
| `стоп` | `stop` |
| `на` | `goto` |
| `да` | `yes` |
| `слово`, `слова` | `word` |
| `список`, `списки` | `vector` |
| `список слов` | `vector of words` |
| `константа`, `константы` | `const` |
| `код`, `коды` | `code` |
| `процедура` | `procedure` |
| `замкнутая` | `closed` |
| `открытая` | `open` |

- The English words of the table are reserved in every program, like the
  Russian ones. There are no English plurals, and `proc`, which PR74 prints
  once, is a name.
- `of` and `words` are not reserved. Directly after the English `vector`
  the two words `of words` are the keyword phrase; anywhere else they are
  names. So the first vector declared after `vector` cannot have a name
  beginning `of words`; after `список`, or after a comma, it can.
- A file that mixes the two languages translates, with the warning
  `W_MIXED_KEYWORDS`: once per file, at the first keyword or header word in
  the other language than the file's first. Each needed file is judged on its
  own. Operators do not count.
- The program still ends with `*` after the final `end`.
- Free text may follow an open-procedure header as well as a closed one
  (LS §3.6; PR74 p. 427), in either language.
- The free text after a procedure header ends at the first `начало` or
  `begin`, so that prose cannot contain the word `begin` on its own. Under
  `--strict-1972` only `начало` ends it.
- `--strict-1972` rejects an English keyword with `E_ALIAS_IN_STRICT`.
- Messages name the Russian spelling (`expected 'начало'`).
- Names of machines, features and libraries have one spelling: `ФЭСМ`,
  `Эпсилон-1972`, `строки`, `Катунь`.

A program with ASCII names, the default machine and no library is pure ASCII:

```
begin
    vector a[10*9];
    i := 0;
k:  i := i+1; a[i] := i; i < 10 ? yes k;
    stop
end*
```

## Spaces inside names and numbers

Both historical sources write `S лев`, `id list`, `50 000`. As in ALGOL 60
(Revised Report §2.3), spaces and line breaks inside a name or a number have
no significance. LS §3.2 leaves this to the implementation.

- In the program text, from `начало` on, a name absorbs every name and number
  written directly after it: `id list` is `idlist`, `t 4` is `t4`, `q 9 a` is
  `q9a`.
- Adjacent numbers are one number, their digits written together: `50 000` is
  50000, and `001 010` keeps its leading zeros.
- A number followed by a name stays two tokens, an error as before.
- Quoted codes and strings are not joined.
- **The header is exempt.** `нужно строки` is two words, and a name in the
  header cannot contain spaces.
- Two spellings are one name when they are equal without their spaces. A
  machine's limit on significant characters counts the joined name: on `М220`
  `id list` is `idlis`.
- Messages and `--dump` show the joined name (`idlist`). `--dump "id list"`
  finds it too. `epsilon tokens FILE` shows the tokens before joining;
  `tokens --expanded` shows them joined.
- Allowed under `--strict-1972`: the 1972 manual prints such names.

**A name cannot contain a keyword.** In print the keywords were bold; in plain
text they are reserved words. `код символа`, `длина слова` and `конец строки`
are not names. A syntax error at a keyword directly after a name says so.

**What joining costs.** A missing operator between two names is no longer a
syntax error: `x := a b;` reads the name `ab`. Two warnings cover the likely
slips:

| Code | Fires when |
|---|---|
| `W_JOINED_NAME` | A name written with spaces comes into existence by being read: it is not declared, not a label, and its first use is not the left side of an assignment |
| `W_JOINED_NUMBER` | The digits are not grouped in threes: a group after the first is not exactly three digits, or the first is longer than three |

| Source | `W_JOINED_NAME`? |
|---|---|
| `con 1 : …` and `да con 1` | no: a label |
| `список id 1 […]`, a formal, a procedure name | no: declared |
| `t 4 := 5;`, `S лев := 0;` | no: an assignment |
| `x := t 4;` or `x := a b;` with no such name yet | yes |
| `x := t 4;` where `t4` exists | no |

`50 000`, `10 001 000` and `210 026 222 141 120` are silent; `1 2`, `12 34`
and `1234 567` give `W_JOINED_NUMBER`. Inside a `константа` or `код`
declaration the digits are bits (LS §3.4) and any grouping is silent:
`константа k = 1010 1100`. "New" and "first use" for `W_JOINED_NAME` mean
in the order of the text, so a spaced name read in a procedure body that
is assigned further down warns. Not caught: `t 4` typed for `t + 4`
when `t4` exists, `a b := 1`, and `A[1 234]`.

Joining happens before open procedures are expanded, which has three
consequences:

- A call of an open procedure without parameters must be followed by a
  separator: `m x := 2` is the name `mx`, not a call of `m`.
- Two formals side by side in a body are one name: with formals `f` and `g`,
  `f g := 7` assigns to `fg`, and neither is replaced. In a body `f 1` is the
  name `f1`.
- Tokens that become neighbours only through expansion are not joined.

The letter `x` is a name, never `×`; the ASCII spelling of `×` is `*`.

## Numbers in another radix

An unquoted number is decimal (LS §3.4). Ours in addition: a number may be
written with a prefix that names its radix.

| Prefix | Radix | Digits | Example |
|---|---|---|---|
| `0b` | 2 | `0` `1` | `0b1010` is 10 |
| `0o` | 8 | `0` to `7` | `0o377` is 255 |
| `0d` | 10 | `0` to `9` | `0d255` is 255 |
| `0x` | 16 | `0` to `9`, `A` to `F` or `a` to `f` | `0xFF` is 255 |

- **Where.** Anywhere a decimal number may stand: an operand, a subscript,
  the length and the widths of a declaration, an actual parameter. The
  value must fit in a word, as a decimal one must (`E_NUM_RANGE`).
- **In `константа` and `код`** (LS §3.4, §4.3) the old forms keep their
  meaning: digits without a prefix are binary, and a quoted body is octal.
  A number with a prefix is read as its prefix says, so `0d` is how a
  decimal value is written there.

  | Written | Read as | Value |
  |---|---|---|
  | `константа к = 1010` | binary | 10 |
  | `константа к = '12'` | octal | 10 |
  | `константа к = 0d10`, `0xA`, `0o12`, `0b1010` | as prefixed | 10 |

- **A code with `*`** is written in binary only, without a prefix or with
  `0b`: `код 'м' = 0b10**`. A `*` after any other prefix is `E_BAD_BITS`. A
  code written with `0o`, `0d` or `0x` is a whole word, and so may be either
  end of a range (`код 'цифры' = 0d48:0d57`); the other end is then read as a
  number too and may hold no `*`.
- **In a machine command and a data word** (`docs/fesm.md`) the old
  readings stay: the operation code and every number of a data word are
  octal without a prefix, and the other fields of a command are ordinary
  operands, decimal. A number with a prefix is read as its prefix says in
  all of them.

**Where the reading without a prefix is not decimal:**

| Place | Without a prefix | Warning |
|---|---|---|
| The right side of `константа` and `код` | Binary | None: a digit above 1 is `E_BAD_BITS` |
| The operation code of a machine command | Octal | `W_OCTAL` when the code is above 7, so that decimal would be another number |
| A number of a data word | Octal | None: a digit above 7 is `E_SYNTAX` |
- **Such a token is always a number.** LS §3.5 lets a program name, a label
  or a procedure, begin with a digit, so `0x1F` used to be a legal label. It
  no longer is: a name beginning `0b`, `0o`, `0d` or `0x` is a number, and one with
  no digits or with a character that is not a digit of its radix is
  `E_BAD_DIGIT`, not a name. Other names beginning with a digit, such as
  `2Р1`, are untouched.
- **The prefix is Latin and lower case.** `0х` and `0о` with the Cyrillic
  letter are `E_BAD_DIGIT` with a message that says so, as is a Cyrillic
  `А`, `В`, `С` or `Е` among hexadecimal digits. `0X1F` is not a number.
- **Spaces inside** work as in a decimal number: `0b 1010 1100` and
  `0x FF FF` are one number each. The zero and its letter stay together.
  Because a name absorbs what follows it, `x := 0xFF a` is the number
  `0xFFa`; `W_JOINED_NUMBER` is given unless the groups are of one length,
  the first allowed to be shorter.
- **`--strict-1972`** has none of this: the token is a program name, as in
  1972, and a constant or a code takes only the forms of LS.
- `epsilon tokens` shows the token as `RADIX`.

No extension syntax is accepted unless a feature selects it: no
nested expressions, no negative literals (LS §3.6, App. A item 5; PE §3). A
double-quoted string lexes as a token so that the header can use one; from
`начало` on it is `E_BAD_CHAR` unless the configuration selects `строки`.
