# The EPSILON Programming Language
## Reconstructed Reference Specification — Version 0.3

**Version:** 0.3 · **Date:** 2026-11-21 · **Status:** historical reconstruction, not an official historical standard.  
**Evidence:** Katkov & Rar's 1972 manual [KR72], the 1970 Tbilisi proceedings [TB70], and Pottosin & Rar's Trondheim paper [PR74] (presented 1973; published 1974). All page citations are to **printed book pages**. The formal companion monograph [SYS72] remains unavailable. Full source details are in Appendix C.

---

# 0. Front matter: version, scope, conformance, notation

This specification reconstructs the **1972 documented EPSILON reference language**, including open procedures, from [KR72], with machine profiles informed by [TB70]. The 1972 manual explicitly describes a **two-level language**: an abstract (*эталонный*) level plus machine-dependent concrete representations. This is an **implementer-oriented reconstruction**, not the missing formal [SYS72] standard. The 1965–66 SIGMA drafts and later SIGMA macroassembler do not define this target.

**Normative** content is §§0–9 and Appendix A except material marked **informative**, **profile**, **extension**, **tentative** or **unresolved**. Appendices B–E are informative. Appendix D gives terminology cross-references; Appendix E documents author-attested bilingual source spellings but does not by itself require any historical compiler to accept both forms. Conforming implementations MUST recognize the documented constructs, carry out the defined semantics, distinguish unsupported profiles from syntax errors, and disclose all machine-specific choices. They MUST NOT claim historical binary or I/O compatibility merely from core conformance.

**Terminology:** **MUST / MUST NOT** impose requirements on implementations of *this specification*. **ERROR** requires a diagnosis. **UNDEFINED** promises no result. **UNSPECIFIED** intentionally permits multiple outcomes without requiring a fixed choice. **IMPLEMENTATION-DEFINED** permits a documented implementation choice. **PROFILE-DEFINED** requires a named execution profile to specify the behavior; the reference language does not prescribe one universal choice. **UNRESOLVED** identifies insufficient historical evidence; it does not authorize inventing historical behavior.

**Notation:** EBNF: `,` concatenation; `|` alternation; `[ ]` option; `{ }` repetition; `( )` grouping; quoted terminals; `;` ends productions. Examples use Unicode `× ∨ ⊕ ∈ ∉ ← → ↑`; input encoding is **profile-defined**.

# 1. Overview

**Kind of language.** EPSILON is an untyped, machine-oriented language for manipulating symbolic data represented as bit patterns in scalars, machine words, packed bit-fields, and lists. Its historical arithmetic interprets operands as nonnegative integers. It has elementary arithmetic and bitwise expressions; arbitrary symbolic encodings are described as *codes*. It has no block-scoped variables or built-in structured loops [KR72, pp. 3–4, 10–17, 38–40].

**Program.** A source program is one sequence of semicolon-separated operators, beginning with `начало` and ending with `конец*`. Operators include declarations, assignments, transfers, conditional transfers, calls, machine commands, and termination. A procedure description consists of a header and a `начало` / `конец` body. User-defined names and standard-library names share a global namespace subject to the historical name classes and reserved prefixes [KR72, pp. 5–9, 19–37].

**Execution model.** A translator replaces source operators with machine instructions. Execution normally proceeds to the next operator; jumps and procedures redirect control, and `стоп` terminates execution. List declarations may allocate memory *when executed*. A closed procedure executes a single generated body with global formal-parameter locations; an open procedure is substituted into source **during translation**, and is not a runtime call [KR72, pp. 7, 15, 20–22, 26–35].

# 2. Basic concepts

## 2.1 The two-level language and machines

The **reference level** defines general source constructs and a partial meaning. A **concrete representation** supplies a character alphabet, significant identifier length, word width, code encodings, machine-command syntax, numerical restrictions, and additional runtime details. A program is portable only if its meaning is determined at the reference level **and** its resource assumptions hold under each relevant concrete representation [KR72, pp. 3, 5–9, 13, 16, 36–37].

| Property | M-220 family | BESM-6 | Minsk-22 |
|:--|:--|:--|:--|
| Machine word width | 45 bits | 48 bits | 36 bits |
| Significant characters of names/code names | 5 | 6 | 6 |
| Mentioned source alphabets | Upper/lower Russian, Latin, Greek | Upper/lower Russian, Latin, Greek | Uppercase Latin |
| Maximum arithmetic operand/result width mentioned | 36 low bits | 40 low bits | 36 low bits |
| Word/list index | Only constant or scalar (no index sum/difference) | Reference form including simple sum/difference | Reference form including simple sum/difference |
| Closed procedure formal | Fresh scalar only, not used before procedure description | Scalar, word or list header | Scalar, word or list header |

**Authority:** [KR72, pp. 5, 8–9, 13–16, 26]. Machine I/O, overflows and instruction behavior require a separate profile. Some book examples are reference-language examples and **do not compile unchanged** for M-220; this is explicitly noted by the authors [KR72, p. 30].

## 2.2 Values, objects, and mutability

An EPSILON **value** is a finite bit sequence without an intrinsic type. Its interpretation depends on the operation applied to it. Historical arithmetic operations interpret operands as nonnegative integers. The language does not have distinct runtime integer, string, Boolean, record or pointer types. A **constant** has a fixed value; a **scalar** is a mutable machine-word-sized location; a **word** names a location whose constituent bit fields (*слоги*) are individually addressable; a **list** names a mutable header containing an address to separately stored elements; a **label** may denote an instruction location and, in special machine-code contexts, its instruction word [KR72, pp. 9–17, 36–37].

**Word, list and label are object kinds, not modern static types.** A whole word is usable like a scalar. A list header is usable like a scalar address. A list element or word field is a mutable location of a particular bit width. Literal codes are **not strings**: simple codes provide bit values, and pattern/range codes denote sets usable in membership tests [KR72, pp. 10–17].

## 2.3 Names, binding and scope

Names are **global**. There are no nested lexical environments, local variables, or shadowing. All otherwise undescribed *value names* are treated as scalars. Every explicit declaration of a constant, code, word, list or procedure MUST precede the first use of the declared name. A name MUST NOT be declared twice. Labels require definition by labeling operators and MUST be unique in the completed program. The compiler determines identity using the profile's **significant prefix**, not necessarily the full spelling [KR72, pp. 8–9, 17, 19, 36].

Closed-procedure formal parameters are **global storage locations**, assigned from the actual arguments at each call. They are not local variables, and no copy-out occurs on return. In the reference language a formal may be a scalar, whole word or list header; for M-220 it MUST be a previously unused scalar [KR72, pp. 4, 26–31]. Open-procedure parameters, by contrast, are **source substitution placeholders**, not runtime bindings; they can stand for names, expressions or statements [KR72, pp. 32–35].

## 2.4 Identity, equality and membership

For arithmetic and bitwise values, equality tests bit/numerical **value**, not object identity; `=` and `≠` form relations, not expressions. The language does not define pointer/reference identity as a separate predicate. For a list, an unindexed list name reads the *address in the header*, so copying that value into another list header makes the two names refer to the same underlying memory; it does not copy the elements [KR72, pp. 14–17, 21, 30, 42]. Membership (`∈`, `∉`) instead compares a bit value with a **named set of encodings** (§4.3).

## 2.5 Evaluation and observable ordering

The textually next operator normally executes after the current operator. Assignment evaluates its right-hand expression before replacing the destination value. A conditional branch evaluates its relation and transfers to its label only if true. A closed procedure assigns actual-argument values to formal-parameter locations, executes its body, then returns to the following operator unless its body transfers outside. An open procedure is fully expanded **before** execution. **Relative evaluation order** among distinct operands and the precise handling of aliasing formal parameters are **UNRESOLVED** in [KR72]; a reimplementation MUST document its choices [KR72, pp. 19–21, 26–33].

## 2.6 Storage and lifetime

A scalar/whole word/list header is held in a machine memory location. List elements occupy **contiguous allocated cells**, packed by declared element width and machine-word boundary; a list element does not straddle a machine word in the M-220 example. Executing a list declaration computes the number of words needed, obtains storage from the runtime administrative system, and stores the starting address in its header. **Executing the same list declaration again allocates new storage**; the previous allocation remains unavailable for subsequent list access unless another address/header preserves it. No general-purpose free or garbage collection operation is described [KR72, pp. 12–15, 40–42].

The program may assign an arbitrary address to a list header to override automatic placement or alias another allocation. This is intentional, low-level, and potentially unsafe. The reference level does not specify out-of-bounds protection or reclamation. M-220/Minsk-22 stop execution on exhaustion of the list-memory region; BESM-6 calls a profile-specific standard error label [KR72, pp. 15, 41–42].

**Historical layout (informative).** [PR74, pp. 419–420] describes three memory fields: **program** (instructions and constants), **static** (scalars, words, and vector headers), and **dynamic** (vector elements allocated in declaration-execution order). This describes a historical memory organization, **not** a requirement that every modern translator physically use three distinct regions. The required interface is the observable behavior of addresses, headers, allocation, and aliasing specified above. Profiles exposing raw addresses or machine commands should document any memory-layout choices observable to programs.

## 2.7 Errors and diagnostics

A source violating a syntactic or explicitly stated static restriction is an **ERROR**, detectable by the translator. Violations include duplicate declarations, repeated labels, malformed code ranges, unsupported field widths, and incorrect closed-procedure argument counts. The machine administration system reports list-memory exhaustion **during execution**. Certain other events are explicitly **UNDEFINED** (such as assigning a value too wide for a field); they are not to be silently specified as truncation or wraparound. §9 collects gaps and implementation choices [KR72, pp. 11–16, 19–21, 26–27, 41–42].

# 3. Lexical structure

## 3.1 Source representation

The 1972 book does **not** specify Unicode, UTF-8, byte encodings, newline representation, or a canonical electronic spelling of mathematical operators. Every concrete implementation MUST define its source alphabet and transliteration/normalization policy. In this specification, all sample text is UTF-8 with Unicode symbols. This is an **editorial representation**, not an assertion that original 1960s punched input used these characters [KR72, pp. 5–6].

The documented alphabet contains three groups: **principal symbols** (letters, digits, operators, separators, brackets, describers), **supplementary symbols** (profile-specific, usable only in code names and annotations), and **quotation marks**. Historical examples use **one pair of single quotation marks** for code names and octal constant bodies. A quoted code name is not a modern string literal [KR72, pp. 5–6, 8–11].

## 3.2 Whitespace and source layout

Line boundaries do not affect program execution and can occur inside tokens as printed in the manual. No exponent, superscript, subscript or other off-line typography is allowed in the source. Whitespace/line-break folding **within unquoted names** and exact spacing of keyword compounds are insufficiently specified for a modern lexer and therefore **IMPLEMENTATION-DEFINED** pending [SYS72]. A compiler SHOULD expose a `strict-1972` token view alongside a practical Unicode source adapter. Within quotation marks or free-form annotations, the original characters are preserved except as the selected profile requires [KR72, pp. 6–7].

## 3.3 Tokens and reserved words

The reference-level literal words are: `начало`, `конец`, `стоп`, `на`, `да`, `слово`, `список`, `константа`, `код`, `процедура`, `замкнутая`, `открытая`. The book allows grammatical-number/gender variations of describers in compressed declarations (e.g., `списки`); they denote the same describer [KR72, pp. 6, 17–18]. Machine-dependent command names, library-procedure names and debug commands are **not** additional core keywords. **Bilingual cross-reference:** see Appendices D and E for terminology and the English-language forms printed by the authors in [PR74]; their appearance in that paper is not proof that an original Soviet translator accepted English input.

The principal punctuation includes `,`, `:`, `;`, `:=`, `=`, `?`, `(`, `)`, `[`, `]`, and the program-final `*` after `конец`. Operators include `+`, `−`, `×`, `/`, `&`, `∨`, `⊕`, `←`, `→`, `↑`, `<`, `≤`, `>`, `≥`, `=`, `≠`, `∈`, `∉`. The printed separator table has **one additional glyph** whose exact shape/meaning is not established from this scan; it is **UNRESOLVED** and not assigned invented semantics here. **Note:** `*` inside a code pattern denotes a bit wildcard; as part of `конец*` it terminates a source program. A source adapter MAY accept ASCII aliases but MUST document them [KR72, pp. 5–7, 10–11, 16–17, 21].

## 3.4 Decimal numbers and quoted octal bodies

An unquoted numeral is a **nonnegative decimal integer**, even when it begins with zero: `012` means decimal twelve. Quoted **octal** digit sequences are used on the right of a `константа` declaration and as octal machine-operation/address forms in some profiles. For example, `константа C='23'` denotes the bit value encoded by octal 23; bare `23` in an ordinary arithmetic expression is decimal. Binary bit sequences on the right of `константа ... =` are **not** ordinary decimal tokens [KR72, pp. 7, 9].

## 3.5 Identifiers and collisions

A **value name** is a nonempty sequence of letters/digits starting with a letter. A **program name** (label or procedure) is a nonempty sequence of letters/digits containing at least one letter, but it **may begin with a digit**. A **code name** is an arbitrary profile-allowed sequence enclosed in single quotes. Only the profile's first **N significant characters** participate in comparing value/program/code names; a program name's significant prefix must contain at least one letter. M-220 uses N=5; BESM-6 and Minsk-22 N=6 [KR72, pp. 7–9].

For standard-library integration, user source MUST NOT create names beginning with Cyrillic soft sign `Ь` / `ь`; these are reserved for library internals. Names beginning with Cyrillic hard sign `Ъ` / `ъ` are used for standard result scalars [KR72, p. 36]. Exact case equivalence, alphabet normalization and whether reserved-prefix rules apply identically on Minsk-22 are **UNRESOLVED**.

## 3.6 Annotation text and comments

After the semicolon that ends a **closed procedure header**, and before its body's `начало`, arbitrary explanatory text may appear; it has no runtime or translation effect, and MUST NOT contain `начало` as a token. The manual also mentions annotations associated with program fragments and coded text but does **not** establish a general line-comment or block-comment marker. A modern translator MUST NOT treat `//`, `#`, or `/*...*/` as historical EPSILON comments unless a named extension is enabled [KR72, pp. 5, 27].

# 4. Types and values

There is **no static type system** comparable with ALGOL/Pascal. The kinds below are compile-time object classifications with machine-representation constraints, not runtime tagged types [KR72, pp. 4, 9–17].

## 4.1 Scalar, constant and machine word

A scalar stores a mutable machine word. A constant is an immutable value denoted by a decimal integer or by an explicitly declared name. `константа a=10 011;` defines a binary bit pattern; `константа c='23';` defines an octal value. A whole declared `слово` also acts as a scalar word. No source-defined signed arithmetic or floating-point value exists. Subtraction is defined only when the minuend is at least the subtrahend; division takes the integer part of the quotient; machine-specific arithmetic width restrictions apply [KR72, pp. 7, 9, 12–13, 16].

## 4.2 Words and fields (*слова* and *слоги*)

A declaration `слово A[3:6:13:20];` partitions the leftmost 42 bits of one machine word into **four ordered fields** of those widths; the remaining three bits of an M-220 word are outside the fields. Field positions are numbered **1, 2, ... from the left**. The sum of the widths MUST NOT exceed the profile's machine word width, and each width MUST be a **positive literal number**, not a scalar or calculation. Reading `A[i]` yields that field's bits shifted to the **rightmost** position; writing a field preserves unrelated fields. The exact bit placement of oversized assignment results is **UNDEFINED** [KR72, pp. 12–13, 16, 20].

## 4.3 Codes: individual values and sets

`код '+'=1010;` associates the quoted code name `'+'` with one binary representation: a **simple code**. `код 'digits'=0100:1101;` associates a name with a range. A `*` in a binary pattern is a don't-care bit; a pattern such as `10**` denotes four possible codes. Two endpoints separated by `:` denote all bit patterns in the **inclusive numerical interval after wildcard positions have been removed from comparison**, with wildcard positions unconstrained. Endpoints MUST have equal length, MUST have `*` in matching positions, and the masked low endpoint MUST NOT exceed the high endpoint. Non-simple codes are **sets**, not ordinary scalar operands; they occur in membership relations [KR72, pp. 10–11, 16, 21]. **Code declarations describe representations of program data; they do not define the encoding of EPSILON source text or external I/O streams.**

## 4.4 Lists and headers

`список A[100×9];` introduces a mutable header `A` containing an address and a sequence of **100 nine-bit elements**, with 1-based indexing. The first element occupies the leftmost bits of the first allocated machine word; elements follow until the word has insufficient remaining bits, then continue at the next word. The declared **length** may be a constant or scalar; **element width** MUST be a positive number. Every execution of the declaration allocates space using the then-current length, including a **zero-length** declaration used deliberately for a *fictitious list header*. `A` without brackets reads/writes its header address; `A[i]` reads/writes an element [KR72, pp. 13–15, 29–30, 41–42].

## 4.5 Lists of words (optional core facility)

A **list of words** (`список слов`, *vector of words*) is an array of machine words, each partitioned into fields. For example, `список слов L[10000×3:6:12:12];` defines elements with the specified field layout. `L[i]` denotes the whole ith word and `L[i,j]` denotes its jth field [KR72, p. 15].

This is an **optional, useful core-language facility**, attested in multiple historical implementations: [PR74, p. 418] says that it is available in "some language implementations" and uses it in published EPSILON source listings [PR74, pp. 426, 429]. Its availability is **PROFILE-DEFINED**. A profile that supports it MUST implement the stated access semantics; a profile that does not support it MUST diagnose declarations and references using the facility. No conclusion about a particular historical machine's support is required for the reference-language rule.

## 4.6 Addresses and labels

Addresses are ordinary numeric values, not a distinct pointer type. `↑A[i]` returns the address of the **containing machine cell**, not a bit offset; `↑A` returns the location of the **header**. For a list whose header contains its first element's address, the values of `↑A[1]` and `A` coincide. A label denotes a control-transfer target; if it labels a raw machine command, the label itself can be treated as a variable containing that instruction for constructing/patching machine commands [KR72, pp. 16–17, 36–37]. The latter is profile-dependent and potentially self-modifying.

# 5. Syntax: program structure

## 5.1 Program and translation unit

**Syntax.** A complete program has the form `начало operator ; ... ; operator конец*`. There are **no modules, imports, namespaces, source-file declarations or separately specified compilation-unit syntax** in the 1972 reference grammar. Physical source-file concatenation and linking/complexation are tools and implementation facilities rather than core syntax [KR72, pp. 7, 43–44].

**Scope / binding.** One program creates one global namespace. Names of declared objects and procedures are visible only after their declaration; labels may be referred to by jumps and MUST be unique throughout the completed program.

**Type rule.** The source sequence must resolve to valid operators. There is no declaration of a program result type.

**Evaluation.** After translation, execution begins at the first executable operator and proceeds sequentially unless redirected. Declarations may have no generated instructions, or in the case of lists generate executable allocation operations.

**Errors.** Missing `начало`/`конец*`, malformed separators, duplicate names and unresolved targets are errors. The fate of control falling through `конец` without `стоп` is not specified; **program termination is not automatic**.

**Example.** `начало A:=1; стоп конец*`. For contrast, `начало A:=1 конец*` may reach the physical end without stopping; do not assume an implicit return-to-OS operation. [KR72, pp. 7, 15, 22].

## 5.2 Declaration placement

Descriptions (declarations) are themselves operators in the program stream. A constant, code, word, list or procedure description MUST appear before the first use of the described name. A repeated description of a name is invalid. Common describers may be written once for several comma-separated descriptions, e.g., `списки A[100×45], Б[200×45];`; that is shorthand for separate declarations [KR72, pp. 17–18]. A **runtime list declaration** differs from other definitions and is covered by §7.3.

## 5.3 Procedure bodies and absence of blocks

`начало`/`конец` brackets form a procedure body and delimit a whole program, but **not a lexical block introducing new local names**. A procedure body is a sequence of operators. Open-procedure definitions may be nested inside other open procedures, subject to restrictions (§7.9); nested descriptions do not thereby create a local namespace [KR72, pp. 4, 26–27, 32–33].

## 5.4 Program examples and source fragment status

Some printed demonstrations contain ellipses for machine-specific input and output. Ellipses in those demonstrations are **placeholders**, not an EPSILON executable operator. An implementer test corpus MUST distinguish exact source programs from illustrative fragments; §7.12 provides a self-contained example using only documented arithmetic and branching [KR72, pp. 22–25].

# 6. Expressions

Each construct below follows the six-part form: **Syntax — Scope/binding — Type rule — Evaluation — Errors — Example**.

## 6.1 Primary expressions

**Syntax.** `primary = decimalNumber | constantName | simpleCodeName | variableReference`. A variable reference is a scalar, whole word, unindexed list header, indexed word field, indexed list element, or (where supported) a label used as data. An arbitrary named code range is **not** a primary expression [KR72, pp. 9–17].

**Scope / binding.** A bare value name without explicit description denotes a scalar. Described names denote their declared object kind. A simple code name resolves to a preceding code declaration. An index resolves relative to the named word/list.

**Type rule.** The primary contributes a finite nonnegative bit sequence. An indexed field has its declared bit width; a header and scalar have machine-word representation.

**Evaluation.** Read the specified value. Reading a field/list element right-justifies the selected bits in a machine word. Index calculations use §6.5.

**Errors.** An undeclared code or use of a non-simple code as an operand is invalid. Uninitialized scalar contents and invalid index addresses are **UNRESOLVED**, not silently zeroed.

**Example.** `Б[6]` reads element 6; `Б` reads the pointer in its header. `↑Б` is a different expression (§6.4).

## 6.2 Binary arithmetic

**Syntax.** `arithmeticExpression = primary, arithmeticOp, primary`; `arithmeticOp = '+' | '−' | '×' | '/'`. **Only one binary operation** may occur in a single expression; general parenthesized/recursive arithmetic expressions are not part of the reference grammar [KR72, pp. 4, 16].

**Scope / binding.** Operand names resolve globally. Arithmetic introduces no bindings.

**Type rule.** Both operands are scalar-like bit values interpreted as nonnegative integers. For M-220/Minsk-22 the documented arithmetic working width is **at most 36 low bits**; for BESM-6 **at most 40 low bits**.

**Evaluation.** `+`, `−`, and `×` have ordinary nonnegative-integer meanings within the profile's range. `/` takes the **integer part** of the quotient. Arithmetic operations are not guaranteed to be modular by the reference manual.

**Errors.** Subtracting a larger operand from a smaller operand violates the language's nonnegative-number condition; the result is not specified. Division by zero, intermediate/result overflow, sign bits and arithmetic flag behavior are **UNRESOLVED** until a machine profile completes them.

**Example.** `S:=S+A[i];` is valid. `S:=S+A[i]×2;` is not one reference-language expression; split it into two assignments using a temporary variable. [KR72, pp. 4, 16].

## 6.3 Bitwise operations and shifts

**Syntax.** `bitwiseExpression = primary, ('&' | '∨' | '⊕'), primary`; `shiftExpression = primary, ('←' | '→'), decimalNumber`. The book requires the **right shift operand to be a number**, not an arbitrary expression or scalar [KR72, pp. 5, 16–17].

**Scope / binding.** Operands resolve by ordinary global-name rules; no bindings are introduced.

**Type rule.** Bitwise operands are machine-word bit sequences; shifts act on the first operand's word-sized value, with a numeric bit count. Bitwise `&` is AND, `∨` OR, and `⊕` XOR.

**Evaluation.** Bitwise operators combine corresponding bits independently. `←` shifts left and `→` shifts right by the indicated number of bit positions; the example in the manual shows zeros entering the vacated bit positions.

**Errors.** Shift counts outside machine width, bits discarded past the edge, and treatment of non-data/sign bits are not fully described: **profile-dependent / unresolved**. The normalizer MUST NOT rewrite these as arithmetic multiplication/division without checking machine-word behavior.

**Example.** `A:=A←2;` and `M:=C&Текст[i−2];` are valid reference forms; `A:=A←K;` is **not established** as valid since `K` is not a literal number. [KR72, pp. 16–17].

## 6.4 Address extraction (`↑`)

**Syntax.** `addressExpression = '↑', primary`; specifically the primary must denote an addressable object (scalar, word, header, field, list element, or profile-defined command label) [KR72, pp. 16–17].

**Scope / binding.** It refers to the global storage denoted by its operand; it introduces no name.

**Type rule.** Result is a numeric **machine-cell address**. It is not a tagged pointer, bit pointer or high-level reference.

**Evaluation.** Return the cell address containing the object. Indexed packed elements in the same machine word have the **same** extracted cell address. For a list, `↑A` addresses the header; `↑A[1]` addresses the first data cell.

**Errors.** The book gives no portable meaning for `↑` applied to a pure numeric literal or to a non-addressable literal code, despite its broad wording “primary expression”; such uses are **UNRESOLVED** and SHOULD be rejected in a strict reconstructive profile until [SYS72] is examined.

**Example.** Given header `Б` in cell 503 pointing to data cell 2006, `↑Б` is 503 and `↑Б[1]` is 2006. [KR72, p. 17].

## 6.5 Index expressions and subscripts

**Syntax.** `index = indexAtom | indexAtom, ('+' | '−'), indexAtom`, where `indexAtom` is a constant or scalar; `elementReference = valueName, '[', index, ']'`; a profile supporting lists of words permits two comma-separated indexes for such references. **M-220 restricts an index to one constant or scalar**, excluding the sum/difference forms [KR72, pp. 13–15].

**Scope / binding.** A subscript is evaluated in the global environment. It neither binds nor shadows a name.

**Type rule.** The result of an index is a natural-number element or field position, **1-based**. Word fields have a statically fixed count; lists have a declared runtime length.

**Evaluation.** Evaluate the index, locate the requested field/element, and read or write its low-aligned bits. List packing and cell boundaries are defined in §4.4.

**Errors.** Zero/negative/out-of-bounds subscript, overflow during subscript arithmetic, or a subscript with unsupported expression complexity are errors or undefined behavior according to the profile. The source does not promise bounds checks.

**Example.** `A[K+1]` is shown in the general language; for strict M-220 source, first calculate `T:=K+1;` and use `A[T]`. [KR72, pp. 13–15].

## 6.6 Relations: comparison and set membership

**Syntax.** `relation = primary, comparisonOp, primary | primary, membershipOp, codeName`, where `comparisonOp = '<'|'≤'|'>'|'≥'|'='|'≠'` and `membershipOp = '∈'|'∉'`. A relation is **not** a first-class Boolean expression; it appears in a conditional statement (§7.6) [KR72, pp. 5–6, 20–21].

**Scope / binding.** Primary operands and the code name resolve in the global context; no bindings are introduced.

**Type rule.** Comparison operates on two numeric/bit-sequence values. Membership operates on a value and a declared code-set name, possibly a wildcard/range set.

**Evaluation.** Comparison yields an internal truth value. `∈` is true if the operand's encoding lies in the named set; `∉` is its negation. For wildcard ranges, ignore the wildcard positions when checking numerical interval inclusion (§4.3).

**Errors.** A non-simple code as a comparison operand is invalid; an undeclared code name is invalid. Equality of unequal-width bit patterns and treatment of high unused bits are **not fully specified**; implementations must declare how they normalize values.

**Example.** `A[i]∈'буква'? да L;` branches for any member of the `'буква'` code set; `A[i]≠0? да L;` performs a numeric comparison.

# 7. Statements and declarations

## 7.1 General operator and labels

**Syntax.** `operator = [programName, ':'], operatorBody`; a label prefixes **one** operator. An operator body may be **empty**, leaving a label followed by a separator/terminator [KR72, pp. 19, 22].

**Scope / binding.** Labels are program names, global and unique. Their full spelling is subject to the profile's significant-prefix rule.

**Type rule.** A label denotes a jump target. When it labels a machine command, its value as a data object is a profile-specific machine instruction (§7.11).

**Evaluation.** Encountering a label does nothing by itself; execution proceeds with the attached operator, or with the next operator if the body is empty.

**Errors.** Duplicate labels and unresolvable targets are errors. Jumping into an arbitrary procedure body is not forbidden in the text, but stack/return behavior is unspecified.

**Example.** `Выход:` is an empty operator used as an exit target in the GCD example [KR72, p. 28].

## 7.2 Constants and codes

**Syntax.** `константа a=10 011;` or `константа c='23';`; `код '+'=1010;` or `код 'letters'=0100:1101;`. Multiple descriptions may share a plural describer and commas (§5.2).

**Scope / binding.** Constant value names and code names become available after their declarations. They cannot be redeclared, and there is no local scope.

**Type rule.** A constant is an immutable bit value. A simple code is a bit value; a wildcard/range code describes a set and cannot be used as a primary arithmetic value.

**Evaluation.** Definitions normally generate no runtime instructions; their values and code sets are resolved at translation time.

**Errors.** Invalid binary/octal digits, mismatched wildcard range lengths/positions, descending ranges, use before definition or name collisions are errors.

**Example.** `код 'плюсы и минусы'=10**;` denotes four encodings; it is usable in `x∈'плюсы и минусы'? да L;` but **not** as an ordinary arithmetic operand. [KR72, pp. 9–11, 17].

## 7.3 Words and lists

**Syntax.** `слово A[3:6:13:20];`; `список T[100×9];`; `список T[N×9];`. Where the optional list-of-words facility is supported: `список слов L[100×3:6:12:12];`. The colon separates field widths; `×` separates list length from element width or word field layout [KR72, pp. 12–15].

**Scope / binding.** Each declaration introduces one global name. A word declaration establishes a partition of a single storage word. A list declaration establishes the header name and the element structure.

**Type rule.** Field widths and ordinary list element widths MUST be positive numeric literals. Their sum for one word MUST be no greater than machine-word width. List length may be a constant or a scalar evaluated at execution.

**Evaluation.** Word structure is fixed by translation. A list description **executes**, computes required cells, allocates them and assigns the base address to the header. If execution returns to the description, it allocates a new region [KR72, pp. 15, 41].

**Errors.** Oversized word layout, invalid zero field width, unsupported list-of-words profile and exhaustion of list memory are errors. A length-zero *ordinary list* is deliberately useful as a fictitious header, although it allocates no element cells.

**Example.** `список Ф[0×7];` introduces a header that can later be assigned `Ф:=А;` to access A's data through `Ф[i]`. This is a documented technique, not an ordinary deep copy [KR72, pp. 29–30].

## 7.4 Assignment

**Syntax.** `assignment = variableReference, ':=', expression`. A destination MUST be mutable: scalar, whole word, list header, field, list element, or (when supported) mutable machine-command label [KR72, pp. 19–20, 37].

**Scope / binding.** The destination name resolves globally, and an otherwise unknown value name becomes a scalar. Assignment introduces no new local binding.

**Type rule.** The expression must produce a bit value representable by the destination under the profile's width rule. There is no implicit conversion between high-level types because the language has none.

**Evaluation.** Evaluate the right-hand side, then overwrite the destination's value. For a subfield, the unaffected fields of the containing machine word remain unchanged; for a list header, the stored base address changes.

**Errors.** Assignment to a constant or code is invalid. If a source value needs more bits than the target field, **the book explicitly leaves the result undefined**; do not specify truncation as an EPSILON rule [KR72, p. 20].

**Example.** `A[3]:=5;` modifies field 3; `A:=↑Б[1];` writes an address into A's whole-word value.

## 7.5 Unconditional transfer

**Syntax.** `transfer = 'на', programName` [KR72, p. 20].

**Scope / binding.** The target must identify a globally unique labeled operator.

**Type rule.** A target is a program name, not a first-class function value.

**Evaluation.** Transfer control to the labeled operator, overriding ordinary sequential execution.

**Errors.** Missing target labels are errors. The behavior of jumping across closed-procedure boundaries is not fully defined in the reference text.

**Example.** `на М1;` transfers to `М1:`. `на Выход;` can jump to an empty labeled operator.

## 7.6 Conditional transfer

**Syntax.** `conditional = relation, '?', 'да', programName` [KR72, pp. 20–21].

**Scope / binding.** The relation resolves its operands (§6.6); the label resolves globally.

**Type rule.** The condition must be one relation, **not** an arbitrarily composed Boolean expression with `and`, `or` or nested arithmetic.

**Evaluation.** If the relation is true, transfer to the label. Otherwise execute the next textual operator. This is the only documented core conditional control-flow construct.

**Errors.** A malformed relation, unknown code range, nonexistent label or wrong operator order is an error.

**Example.** `i<10? да М1;` branches while `i` is less than ten; `S∈'comment'? да P2;` tests a set of encodings.

## 7.7 Stop and empty operator

**Syntax.** `stop = 'стоп'`. An **empty operator** has no source text beyond an optional label and the surrounding separator [KR72, p. 22].

**Scope / binding.** Neither introduces a new value. A labeled empty operator introduces its label.

**Type rule.** No operands are required.

**Evaluation.** `стоп` terminates program execution. Empty execution is a no-op. An implementation MUST NOT infer a stop simply from reaching `конец*`.

**Errors.** No independent operand error exists. What happens if a program reaches physical end-of-code without an explicit stop is unspecified by the historical text.

**Example.** `Выход: ;` is an empty labeled operator followed by a separator. `стоп` is an explicit termination operator.

## 7.8 Closed-procedure declaration and call

**Syntax.** `замкнутая процедура НОД(a,b); начало ... конец` declares a closed procedure, optionally with a comma-separated parameter list in parentheses. A procedure **call operator** is its program name optionally followed by a parenthesized list of actual **primary expressions**, e.g. `НОД(x,y)` [KR72, pp. 26–28].

**Scope / binding.** A procedure name is a global program name. Its formals are global variables; in the reference language they may denote scalars, words, or list headers, but in M-220 a formal MUST be a **new scalar name not previously used**. There is no lexical local scope. The description MUST precede the call.

**Type rule.** The number of actuals MUST equal the number of formal parameters. An actual MUST be **one primary expression** (not a compound binary expression or a statement sequence), and the associated storage/width representation must be meaningful under the profile.

**Evaluation.** Each actual's value is assigned to its corresponding formal location. Then the procedure's one translated body executes; reaching `конец` of that body returns to the operator following the call. No value is copied back to actual arguments. A transfer outside the body overrides normal return behavior. The precise calling convention and recursion behavior are profile-dependent.

**Errors.** Arity mismatch, compound actual expression, illegal M-220 formal, or use before declaration is invalid. Recursion, nested calls with shared formal names, and aliasing side effects are **UNRESOLVED**; implementations MUST NOT promise reentrancy without a documented extension.

**Example.** `замкнутая процедура СУММА(n); начало ... конец; ...; СУММА(10);` operates on global `n` and any other global temporaries; it does not return a typed value. The book's GCD example uses an empty labeled `Выход:` to exit [KR72, pp. 28–31].

## 7.9 Open-procedure declaration and call (macro expansion)

**Syntax.** `открытая процедура выборка(P,Q); начало i:=P; Q; S:=A[i] конец;` declares an open procedure. A call `выборка(i−1, i<1? да Г)` provides **source forms** instead of values; actual parameters may be expressions or entire **semicolon-separated operator sequences** [KR72, pp. 32–34].

**Scope / binding.** Formals are placeholders substituted into the stored body; they are not runtime variables. Name lookup after substitution uses the **same global namespace** as every other piece of EPSILON source. Internal names and labels are **not hygienically renamed** by the core mechanism.

**Type rule.** Formal parameters may stand in place of a name, expression or complete operator. The source after **all recursive expansions** MUST be a valid EPSILON program. Expansion requires syntactic compatibility *at the substitution site*; no general typed macro-parameter annotation is documented.

**Evaluation.** Before runtime, repeatedly replace each open-procedure call with a copy of the procedure body and substitute actual source fragments for all formal occurrences. Remove the open-procedure description. Repeat until **no open-procedure calls remain**; only then check/translate the resulting program according to the normal language rules. This process can increase generated program length substantially.

**Errors.** A duplicate declaration generated by expansion, a collision of internal labels, an invalid expanded operator, unresolved open calls or nontermination of recursive expansion is invalid or unsupported. If an open procedure is expanded more than once, the programmer is responsible for passing unique labels as formal/actual arguments. An open procedure may contain another open-procedure **description**, but formal parameters of the outer procedure MUST NOT occur in the inner description [KR72, pp. 32–35].

**Example.** From the book's pattern: `открытая процедура выборка(P,Q); начало i:=P; Q; S:=A[i] конец;` used as `выборка(i−1, i<1? да Г)` expands to `i:=i−1; i<1? да Г; S:=A[i]`. The caller must ensure the names `i`, `S`, `A`, `Г` are appropriate and nonconflicting [KR72, p. 34].

## 7.10 Library procedure calls

**Syntax.** A standard-library procedure is called using the **same operator form** as a normal procedure, with no local declaration required in the source [KR72, pp. 35–36].

**Scope / binding.** Its name resolves through the **selected library catalog**, and its transitive dependencies may introduce additional procedures. Library-internal names starting `Ь`/`ь` are reserved; standard result scalars conventionally begin `Ъ`/`ъ`.

**Type rule.** Arity, actual-parameter shapes, and results are defined by the **specific library**, not by the core language. There is no universal standard signature table in the 1972 manual.

**Evaluation.** During translation the system inserts the needed descriptions from its archive/library, potentially with dependencies. Calls subsequently execute/expand as the corresponding closed/open procedures do.

**Errors.** A library procedure absent from the selected catalog is a missing dependency. Profile/library incompatibility must be diagnosed instead of silently changing the program.

**Example.** A user may write a standard procedure call without its source body; a self-contained translator must either provide that library or report an unresolved external symbol [KR72, pp. 35–36, 53–55].

## 7.11 Raw machine commands

**Syntax.** `machineCommand = '(', profileCommandFields, ')'`. For M-220, the example structure is `(octalOp, address1, address2, address3)`, such as `(50,2500,0,0)`; the operation code MUST be octal and each address may be an octal number, value name, program name, or simple code [KR72, pp. 36–37].

**Scope / binding.** Address operands resolve via the selected machine profile. A label on a command makes the instruction accessible by that label as a mutable word on some historical machines.

**Type rule.** The fields must fit the target machine instruction format. No machine-independent instruction algebra is defined.

**Evaluation.** Execute the actual hardware instruction or its emulator equivalent. The M-220 example explicitly modifies labeled output instructions by arithmetic on their encoded word values before executing them.

**Errors.** Unsupported operation codes, invalid addresses, memory protection violations and device errors are profile-specific. A portable translator can parse and preserve raw commands without pretending to execute them.

**Example.** `Мa:(50,2500,0,0);` is a labeled M-220 command. The text illustrates `Ма:=Ма+a;` to modify an embedded address field (assuming suitable machine encoding) [KR72, p. 37].

## 7.12 Small complete reference example (illustrative)

The following is a **new test case** assembled from documented core constructs. It is not copied from the original compiler and has not been tested against a surviving EPSILON translator.

```epsilon
начало
    i:=0;
    s:=0;
М1: i:=i+1;
    s:=s+i;
    i<10? да М1;
    стоп
конец*
```

After termination `s` SHOULD contain decimal **55** under a profile supporting ordinary nonnegative arithmetic. This exercises declaration-free scalars, assignment, conditional transfer, label matching, sequential execution and explicit stop. A **profile-specific** print procedure or host harness is required to observe `s`; there is no generic `print` in core EPSILON [KR72, pp. 9–10, 16, 19–22].

# 8. Built-ins and libraries

**The 1972 manual establishes no machine-independent `print`, `read`, `array.length`, file I/O, clock, string type, or allocator call.** The essential built-in *operators* are arithmetic/bitwise/shift/address operations, assignment, transfer, conditional transfer and stop. The list allocator is invoked **implicitly** by a list description, not by a standardized call API [KR72, pp. 13–17, 19–22, 35–37].

The library mechanism resolves standard procedure names from an archive at translation time (§7.10). [KR72, p. 36] explicitly delegates the **list of standard procedures** to the technical documentation of each implementation. Consequently a compiler supporting only the language **MUST NOT invent a universal standard library**.

**Historical `input` and `output` procedures (informative).** Pottosin and Rar explicitly call `input` and `output` **standard EPSILON procedures** [PR74, p. 425]. Their published EPSILON listings exhibit both calls with a vector identifier, such as `input(program)`, `input(record)`, `input(id list)`, `output(record)` and `output(id list)` [PR74, pp. 428–429, 432], and two-argument calls `input(x, y)` and `output(x, y)` [PR74, pp. 432–433]. For the latter calls, the authors explain that the **first argument is a pointer to the first memory cell to be transferred** and the **second is the length of the information to be transferred** [PR74, p. 432]. The paper does not adequately specify the one-argument form, whether distinct signatures or special library handling are intended, the unit of length, input/output stream selection and state, character encoding, EOF behavior, or errors. The listings are explicitly illustrative and **not debugged** [PR74, p. 423]; they do not independently establish that both calling forms worked in a historical translator.

Standard-library implementors seeking compatibility with these historical sources can provide `input` and `output` routines, documenting the treatment of each attested call form and all otherwise unspecified behavior. These names are *library procedures*, **not intrinsic EPSILON statements, language keywords, or a universal core I/O requirement**. The English names are attested; corresponding Russian library names are **not established by this evidence**.

**Катунь** is a *separate preprocessor/library system*, not reference-language syntax. The 1972 appendix discusses a procedure archive and procedures such as `ТЕКСТ`, `ЧИСЛО`, `СТРОКА`, `РАЗМЕТКА`, and `КАНАЛ`; it allowed some quoted character sequences as actual parameters and numeric print-format specifications that ordinary EPSILON does not allow. Катунь inserts library descriptions and transforms this enhanced source into ordinary EPSILON source before translation [KR72, pp. 53–56; TB70, p. 11]. A **Катунь-compatible** dialect MUST therefore define a *separate preprocessing grammar* and output semantics; it MUST NOT quietly add string literals to the EPSILON core.

The Epsilon debugger described in [KR72, pp. 45–52] is likewise an **external source-transforming debugger language**, not part of the ordinary executable language. It adds/replaces operators before compiling the program, and has distinct syntax and diagnostics. Its commands are **out of scope** for this core specification.

# 9. Program execution, errors, and limits

## 9.1 Translation and initialization

Translation resolves global names and descriptions, expands open procedures (possibly recursively), inserts referenced standard-library procedures, computes word/list layouts, and produces machine instructions or an equivalent intermediate representation. Exact **pass ordering** is implementation-defined except for the requirement that open expansions be eliminated before the final generated program is checked. [TB70, pp. 12–13] documents a BESM-6 translator organized into seven functional blocks and using four to seven passes, but this is **implementation information**, not a universal requirement [KR72, pp. 7, 32–36; TB70].

No general initial values for undeclared scalars, words or list headers are established in [KR72]. For a deterministic modern test harness, zero initialization may be offered as an **extension**, but a historical conformance claim MUST NOT depend on it. Programs SHOULD initialize every scalar before reading it.

## 9.2 Entry and termination

Execution begins at the first executable operator of the translated program. Procedure bodies do not execute merely because their descriptions appear in source; a closed-procedure description emits a branch around its body. An open-procedure description is removed after expansion. Explicit `стоп` ends execution; `конец*` does **not** guarantee a machine stop [KR72, pp. 7, 22, 28, 32–33].

## 9.3 Error classes and resolution obligations

| Situation | Status in this specification | Evidence / implementation obligation |
|:--|:--|:--|
| Duplicate name declaration or label | **ERROR** | [KR72, pp. 17, 19]; reject after macro expansion too |
| Reference to undeclared scalar | **Allowed** | [KR72, p. 10]; create implicit scalar |
| Reference to undefined procedure/code/list/word | **ERROR** | [KR72, pp. 9–15, 26, 32]; declaration before use |
| Mis-shaped code range | **ERROR** | [KR72, p. 11] |
| Sum of word-field widths > word width | **ERROR** | [KR72, p. 13] |
| Wrong closed-procedure arity or non-primary actual | **ERROR** | [KR72, pp. 26–27] |
| Invalid open expansion or repeated generated label | **ERROR** | [KR72, p. 33] |
| Assign oversized value into a smaller field | **UNDEFINED** | Explicitly so [KR72, p. 20]; never presume truncation |
| M-220 index with `+`/`−` | **PROFILE ERROR** | [KR72, p. 13] |
| M-220 formal not a fresh scalar | **PROFILE ERROR** | [KR72, p. 26] |
| Runtime list allocation exhaustion | **RUNTIME ERROR** | M-220/Minsk-22 halt, BESM-6 error-label path [KR72, pp. 15, 41–42] |
| Division by zero | **UNRESOLVED** | No common result defined |
| Arithmetic overflow/negative subtraction result | **UNRESOLVED** | Restricted to nonnegative and profile width [KR72, p. 16] |
| Index zero, past end, bad pointer | **UNRESOLVED** | Memory model does not promise checking |
| Reading uninitialized storage | **UNRESOLVED** | No general initialization promise |
| Recursive closed calls, nested reentrancy | **UNRESOLVED** | Global formals and missing call-stack specification |
| Nonterminating open-procedure expansion | **UNRESOLVED / unsupported** | No source-level recursion bound provided |
| Control reaches `конец*` without `стоп` | **UNSPECIFIED** | [KR72, p. 22] |
| Exact punctuation/character codes | **IMPLEMENTATION-DEFINED** | Original input encodings not in the book |
| I/O, machine commands, linker layout, debugger | **PROFILE / LIBRARY** | [KR72, pp. 36–37, 40–56] |

## 9.4 Resource limits

A reference implementation MUST publish its machine word size, arithmetic safe range, maximum source identifier length and significance policy, available memory, address space, maximum word/list widths, standard-library catalog and machine-command handling. A historical M-220 profile uses 45-bit cells and the documented 36-bit arithmetic constraint; a BESM-6 profile uses 48-bit cells with a 40-bit arithmetic constraint. **No portable minimum heap size or maximum list length is guaranteed** by the common-language text [KR72, pp. 8–9, 13–16, 40–44].

## 9.5 Conformance strategy for a modern translator

The recommended implementation stages are: (1) lexer with exact Unicode token preservation and significant-prefix name table; (2) descriptions/objects plus a syntax tree; (3) non-hygienic open-procedure expansion followed by **reparsing/validation**; (4) explicit global-storage intermediate representation; (5) a deterministic test-machine profile for lists, fields and arithmetic; (6) first M-220-specific instruction and I/O semantics only when documented. The **deterministic test-machine** can be useful for Advent of Code, but MUST be labeled an **extension** rather than proof of original hardware equivalence.

---

# Appendix A. Collected EBNF (normative within the documented subset)

This grammar is a **normalized parsing skeleton**. It intentionally leaves `profileMachineCommand`, exact whitespace folding, `annotationText`, and `openActual` to separate lexical/profile specifications. **It is not claimed to be the missing formal grammar of [SYS72].** A complete compiler MUST enforce the non-context-free restrictions stated in §§2–9 (significant-prefix identity, declaration-before-use, field widths, code-range constraints, procedure arity, etc.).

```ebnf
program          = "начало", statementList, "конец", "*" ;
statementList    = [ statement, { ";", [statement] } ] ;
statement        = [ programName, ":" ], statementBody ;
statementBody    = assignment | transfer | conditional | stop
                 | declaration | closedCall | openCall
                 | machineCommand | (* empty *) ;

assignment       = variableReference, ":=", expression ;
transfer         = "на", programName ;
conditional      = relation, "?", "да", programName ;
stop             = "стоп" ;
relation         = primary, comparisonOp, primary
                 | primary, membershipOp, codeName ;
comparisonOp     = "<" | "≤" | ">" | "≥" | "=" | "≠" ;
membershipOp     = "∈" | "∉" ;

expression       = primary
                 | primary, arithmeticOp, primary
                 | primary, bitwiseOp, primary
                 | primary, shiftOp, decimalNumber
                 | "↑", primary ;
arithmeticOp     = "+" | "−" | "×" | "/" ;
bitwiseOp        = "&" | "∨" | "⊕" ;
shiftOp          = "←" | "→" ;
primary          = decimalNumber | simpleCodeName
                 | variableReference ;
variableReference= valueName, [ "[", index, [ ",", index ], "]" ] ;
index            = indexAtom, [ ("+" | "−"), indexAtom ] ;
indexAtom        = decimalNumber | valueName ;

(* Context and declaration tables resolve a bare identifier:
   an implicit scalar, explicit constant, word, list header,
   or (in some contexts) a profile-specific instruction label. *)

declaration      = constantDeclaration | codeDeclaration
                 | wordDeclaration | listDeclaration
                 | wordListDeclaration
                 | closedProcedure | openProcedure
                 | groupedDeclaration ;
constantDeclaration = "константа", valueName, "=", constantBits ;
constantBits     = binaryBitString | quotedOctal ;
codeDeclaration  = "код", codeName, "=", codePattern,
                   [ ":", codePattern ] ;
wordDeclaration  = "слово", valueName, "[", positiveDecimal,
                   { ":", positiveDecimal }, "]" ;
listDeclaration  = "список", valueName, "[", listLength, "×",
                   positiveDecimal, "]" ;
listLength       = decimalNumber | valueName ;
wordListDeclaration = "список", "слов", valueName, "[",
                      listLength, "×", positiveDecimal,
                      { ":", positiveDecimal }, "]" ;
(* wordListDeclaration: optional core facility, PROFILE-DEFINED *)
groupedDeclaration= groupedDescriber, declarationTail,
                    { ",", declarationTail } ;
(* groupedDescriber / declarationTail abbreviate repeated
   full declarations of the same kind; morphology is unresolved *)

closedProcedure  = "замкнутая", "процедура", programName,
                   [ "(", formalList, ")" ], ";",
                   [ annotationText ], "начало", statementList, "конец" ;
openProcedure    = "открытая", "процедура", programName,
                   [ "(", formalList, ")" ], ";",
                   "начало", statementList, "конец" ;
formalList       = formalName, { ",", formalName } ;
formalName       = valueName | programName ;
closedCall       = programName, [ "(", [ primary,
                   { ",", primary } ], ")" ] ;
openCall         = programName, [ "(", [ openActual,
                   { ",", openActual } ], ")" ] ;
openActual       = (* balanced source fragment: expression, name,
                      operator, or semicolon-separated operators *) ;

machineCommand   = "(", profileMachineCommand, ")" ;
(* For M-220: op,addr1,addr2,addr3; the exact grammar belongs
   to the M-220 concrete-representation document. *)

valueName        = letter, { letter | digit } ;
programName      = (letter | digit), { letter | digit } ;
(* Context rule: >=1 letter in programName, including within
   the significant prefix for the chosen profile. *)
codeName         = "'", { profileAllowedCodeCharacter }, "'" ;
simpleCodeName   = codeName ;
(* Context rule: codeName must be declared with a single
   0/1-only codePattern, not a range or wildcard. *)
decimalNumber    = digit, { digit } ;
positiveDecimal  = decimalNumber ;  (* must be >0 semantically *)
quotedOctal      = "'", octDigit, { octDigit | permittedSpace }, "'" ;
binaryBitString  = bit, { bit | permittedSpace } ;
codePattern      = (bit | "*"), { bit | "*" | permittedSpace } ;
bit              = "0" | "1" ;
octDigit         = "0" | "1" | "2" | "3" | "4" | "5" | "6" | "7" ;
digit            = octDigit | "8" | "9" ;
letter           = (* profile-defined: e.g. Cyrillic, Latin,
                      Greek upper/lowercase on M-220/BESM-6 *) ;
```

**Ambiguities deliberately excluded from the grammar:**

1. Surface spelling of names can include physical line breaks, and the precise folding policy for book examples such as `ГОСТ 65` is not formalized in [KR72].
2. `openActual` must be parsed with nested parenthesis/bracket depth and syntactic context; naive comma splitting fails on machine-command fragments. Whether top-level operator sequences require surrounding delimiters is not completely established by the surviving informal account.
3. `closedCall` and `openCall` have overlapping surface grammar; the previously declared name decides which semantic path applies.
4. The book's plural abbreviated descriptions (e.g. `списки`) are recognized but do not have a complete inflectional grammar. A first implementation can expand recognized forms into their single-declaration equivalents.
5. General `if`, `while`, `for`, `return`, local blocks, operator precedence, signed numeric literals, strings, and arbitrary expressions in parentheses are **not** part of the reconstructed historical core.
6. The exact tokenization of `конец*` and some unusual separator glyphs may depend on the concrete input device. Here `конец`, `*` is a normalized two-token spelling.
7. The grammar makes a statement list permissive about an empty final operator for usability; a strict parser must check each such case against the book's empty-operator rules (§7.7) and avoid silently accepting arbitrary extra separators as a language extension.

# Appendix B. Optional operational semantics sketch (informative)

Let machine state be `⟨pc, M, H, A, C⟩`, where `pc` is the current operator/instruction location, `M` is mutable machine memory, `H` maps list headers to base addresses and layouts, `A` is the set of allocated list-cell regions, and `C` is an **implementation-defined** call/return mechanism. Let `eval(e,M,H)` compute an expression value using §6, and `next(pc)` denote the following operator.

- **Assignment:** `⟨pc,M,H,A,C⟩ → ⟨next(pc),store(M,lval,v),H',A,C⟩`, with `v=eval(rhs,M,H)`, where `H'` changes if the destination is a list header.
- **Goto:** `⟨pc,...,C⟩ → ⟨target(label),...,C⟩`.
- **Conditional:** `pc' = target(label)` if `truth(relation,M,H)`, else `next(pc)`.
- **Stop:** no successor state.
- **List declaration:** evaluate its length, allocate the required whole machine words, update the list header to the base address, and advance `pc`; on allocation failure invoke the chosen profile's failure handling.
- **Closed call:** assign evaluated actuals to global formals, enter the unique procedure body, then continue with the call's successor when the body ends normally. `C` is **not** a historical claim about stack layout.
- **Open call:** no runtime transition; replace the **source operator** with the body under formal-to-actual source substitution, and repeat until no open calls remain.

**Unresolved semantic obligations** include arithmetic overflow, machine-code execution, low-level address layouts, aliasing formals, recursion, input/output, pointer validity, field sign handling, evaluation order where visible, and all the cases in §9.3. A modern deterministic `EPSILON-AoC` profile can fill these gaps, but those rules would be **extensions, not rediscovered historical semantics**.

# Appendix C. Rationale and implementation notes (non-normative)

**Why a reconstruction?** [KR72] explicitly sends readers needing a formal language definition to [SYS72, p. 3]. Its own exposition is informal and regularly distinguishes the reference language from M-220/BESM-6/Minsk-22 implementations. A modern reconstructed grammar can be a productive implementation target without masquerading as the lost formal standard. This specification exposes its evidence and unknowns.

**Why globals?** The authors explicitly contrast EPSILON with ALGOL 60 and note the absence of lexical block structure and variable localization [KR72, p. 4]. Closed procedures therefore use global formals and value-only actuals. Default lexical scope or hygienic macro renaming would change the language, however desirable as extensions.

**Why a separate macro pass?** Open procedures can substitute complete operator sequences, including further open-procedure calls; the final code has to be a valid ordinary program [KR72, pp. 32–33]. A practical modern pipeline is **tokenize → collect/expand source macros → parse expanded core → bind/check → lower/execute**, retaining source maps back through expansions. Balanced token-tree substitution is safer than regex replacement; automatic alpha-renaming MUST remain off in historical mode.

**Why a minimal initial target?** A first deterministic test profile can support Advent of Code examples with scalar arithmetic, conditional transfers, lists and explicit stop; it should supply host-file input/output through an explicitly named extension or a small test-harness protocol. Packed words, pattern codes, open macros and low-level address aliasing should follow once a reliable test suite exists. A compiler must not accidentally accept convenient nested arithmetic or modern loops as historical syntax.

**Priority verification cases for a source-derived test suite:**

| Test | Expected rule | Printed page |
|:--|:--|:--|
| `012` as a primary | Decimal 12, not octal 10 | 7 |
| `константа a=10 011` | Binary-bit definition | 9 |
| `код 'set'=10**` | Set of four encodings; not a scalar value | 10–11 |
| `слово A[3:6:13:20]` | Four left-to-right fields, 42 of M-220's 45 bits | 12 |
| `список A[8×7]` | Eight 7-bit elements, packed by cell | 13–15 |
| `↑A` versus `↑A[1]` | Header location versus first data location | 17 |
| `A:=B+C×D` | Disallowed nested binary expression | 16 |
| `A[4]:=6` into two-bit field | Undefined, not required to truncate | 20 |
| `i<10? да М1` | Branch when relation is true | 21 |
| Execute same list declaration twice | Allocate fresh region | 41 |
| Closed procedure `Σ(10)` | Value passed to global formal | 26–29 |
| Closed formal is list header on M-220 | Invalid in strict M-220 profile | 30 |
| Open procedure expanded twice using same internal label | Duplicate-label error unless label passed as formal | 32–35 |
| Call standard procedure without pasted definition | Resolve from library catalog | 35–36 |
| `Ь...` / `Ъ...` name prefixes | Internal standard-library identifiers / conventional outputs | 36 |
| `конец*` reached without `стоп` | No automatic stop guaranteed | 7, 22 |

**Unresolved source-acquisition priorities:** (1) [SYS72] formal account and M-220 self-hosting translator fragment; (2) machine-specific EPSILON-M/BESM-6/Minsk-22 details; (3) original translator media; (4) standard-procedure sources including Катунь; (5) the 1965–66 SIGMA drafts for historical comparison **only**, not for redefining the 1972 language.

**Historical reading list:** [KR72] (primary language evidence), [TB70] (historical BESM-6 translator/Катунь information), [PR74] (author-written English description and Epsilon example listings); [SYS72] (**not examined**); Igor Pottosin, “Эпсилон-история,” <https://www.iis.nsk.su/memories/pottosin_eps>; A. F. Rar, “История ЭПСИЛОН,” <https://www.iis.nsk.su/memories/rar_eps> (retrospective context, not substitutes for formal specification).


**Full bibliographic source details:** [KR72] В. Л. Катков, А. Ф. Рар. *Программирование на языке ЭПСИЛОН*. Новосибирск: Наука, 1972, 62 printed pp. (user-provided complete scan, PDF also contains unnumbered pages); [TB70] *Тезисы докладов симпозиума по вопросам обработки символьной информации*, Тбилиси, 3–5 ноября 1970, papers on printed pp. 11–13 (user-provided scan); [SYS72] *ЭПСИЛОН — система автоматизации программирования задач символьной обработки*, ред. А. П. Ершов, Новосибирск: Наука, 1972 (not consulted).

# Appendix D. Russian–English EPSILON vocabulary (informative; added in v0.2)

## D.1 Authority and use

This appendix is a **cross-language concordance**, not a new set of language rules. The Russian names come from V. L. Katkov and A. F. Rar, *Программирование на языке ЭПСИЛОН* (1972), [KR72]. The English descriptions come from I. V. Pottosin and A. F. Rar, “Application of the Machine-Oriented Language EPSILON to Software Development” (Trondheim 1973; published 1974), [PR74]. The English paper was written by an Epsilon designer and a coauthor of [KR72]; accordingly, its terminology is unusually authoritative.

**Evidence labels:** **D** = direct conceptual match substantiated in both authors' discussions or parallel declarations; **C** = contextual equivalent, useful for reading but not a one-to-one technical definition; **P** = English phrase attested in [PR74] but corresponding Russian wording normalized editorially. **Do not** infer that a translated prose noun is an admissible source token. Actual source spellings are in Appendix E.

### D.2 Data, representation and memory

| Russian term in [KR72] | Author-used English in [PR74] | Evidence | Meaning and caution | References (printed pages) |
|---|---|:---:|---|---|
| `список` | **vector** | **D** | A one-dimensional indexed collection of *fixed-bit-width elements*, stored compactly in memory. This is **not** a linked list. | KR72 13–15; PR74 417–418 |
| `элемент списка` | **vector element** | **D** | An indexed component of a vector; a vector element has the bit width declared for its vector. | KR72 14–15; PR74 417–418 |
| `заголовок списка` | **vector head** | **D** | The scalar-like location holding the vector's base address; distinct from the dynamically allocated element area. | KR72 14–15, 40–42; PR74 419–420 |
| `список слов` | **vector of words** | **D** | A vector of records with a declared internal division into syllables. An index selects a word; two indices select a syllable. Documented as implementation-dependent. | KR72 15; PR74 418, 426, 429 |
| `слово` | **word** | **D** | A declared single-machine-cell object with a specified subdivision into bit fields. Not necessarily a text string or a hardware *instruction word*. | KR72 12–13; PR74 417 |
| `слог` | **syllable** | **D** | One fixed-width subfield of a declared word. **Syllable** is the authors' technical translation, not an ordinary linguistic syllable. | KR72 12–13; PR74 417–418 |
| `разрядность`, `длина элемента` | **number of bits**, **element length** | **D** | Bit width of a vector element or word syllable, not a count of characters. | KR72 12–15; PR74 417 |
| `ячейка (памяти)` | **machine cell**, **core-memory cell** | **D** | Machine storage cell, whose width depends on the concrete representation. Distinguish from the language's *declared word*. | KR72 12–15; PR74 417, 425 |
| `скаляр` | **scalar**, **scalar variable** | **D** | Unindexed variable; undeclared value identifiers default to scalars. | KR72 9–10; PR74 420–421 |
| `константа` | **constant** | **D** | Immutable denotation; decimal numerical constants and declared binary/octal constants are different source forms. | KR72 9–10; PR74 418–419 |
| `код` | **code** | **D** | User-defined name associated with one binary code or a *class of codes*; does not imply a built-in character type. | KR72 10–11; PR74 418–419 |
| `имя кода` | **code name** | **D** | Quoted mnemonic for an assigned binary representation or membership class. It is not a quoted string value. | KR72 8, 10–11; PR74 418–419 |
| `кодировка` | **binary representation**, **coding** | **C** | Explicit mapping of external symbols to bit patterns; not a fixed source/text encoding. | KR72 10–11; PR74 418–419 |
| `оперативная память` | **core memory** | **D** | The addressed machine memory in which program, static objects and dynamically allocated vector elements reside. | KR72 40–42; PR74 419–420 |
| `поле программы`, `поле статических величин`, `динамическое поле` | **program field**, **static field**, **dynamic field** | **C** | Three regions identified explicitly in PR74. Their particular addresses and allocation policies belong to machine-specific behavior. | KR72 40–42; PR74 419–420 |
| `управляющая система` / `система распределения памяти` | **control system** | **C** | Runtime component that allocates vectors on execution of declarations. The Russian phrase varies with context. | KR72 40–42; PR74 419–420 |

**The central false friend: `список` ≠ English “list” in this paper.** [PR74, pp. 417–418] contrasts *lists (trees)* as a linked-structure approach **not provided as a language primitive** with the available one-dimensional *vectors*. Thus its statement that Epsilon “has no lists” does **not** contradict [KR72]'s `список` declarations. In this specification, use **vector** as the English technical name for Epsilon `список`, reserving **list** for linked/recursive data structures or for ordinary English descriptions outside the language definition.

### D.3 Programs, names, procedures and translation

| Russian term in [KR72] | Author-used English in [PR74] | Evidence | Meaning and caution | References (printed pages) |
|---|---|:---:|---|---|
| `оператор` | **statement** | **D** | Executable or declaring unit in an Epsilon program. Do not translate automatically as an arithmetic **operator**. | KR72 19–22; PR74 420–421 |
| `знак операции`, `операция` | **operator**, **operation** | **D** | Arithmetic, bitwise, shifting, relation or membership operation. Contrast with `оператор` = *statement*. | KR72 5–6, 16–17; PR74 421 |
| `описание` | **declaration** | **D** | Source construct introducing a word, vector, code, constant or procedure, including vector declarations executed at runtime. | KR72 9–15, 26–33; PR74 417, 419–421 |
| `описатель` | **declaration introducer** / **declarator** | **C** | Russian manual's syntactic class containing `слово`, `список`, `константа`, `код`, `процедура`, and qualifying words. Not established as a fixed English technical noun in PR74. | KR72 5–6 |
| `имя величины` | **(value) identifier** | **C** | Names a scalar, constant, word, or vector. The two sources differ in how they classify and explain identifier names. | KR72 7–9; PR74 424–427 |
| `программное имя` | **procedure name** / **label name** | **C** | KR72's common syntactic class for names of procedures and labels; no exact single English noun is confirmed. | KR72 8, 19, 26 |
| `метка` | **label** | **D** | Names a statement position and can in low-level circumstances also expose the instruction contents. | KR72 19, 36–37; PR74 420, 426–429 |
| `оператор перехода` | **jump**, **branch**, **goto statement** | **C** | Transfer of control; conditional transfer tests a relation followed by `? да` / `? yes`. | KR72 20–21; PR74 418, 421 |
| `оператор присваивания` | **assignment (statement)** | **D** | Stores the result of evaluating an expression in a variable or subfield. | KR72 19–20; PR74 421 |
| `замкнутая процедура` | **closed procedure** | **D** | Single runtime procedure body, parameters passed by value and not block-local. | KR72 26–31; PR74 420–421, 427 |
| `открытая процедура` | **open procedure** | **D** | Source-level macro expanded before later compilation; actuals may be statement fragments. | KR72 32–35; PR74 421, 427 |
| `формальный параметр` | **formal parameter** | **D** | Declared placeholder/parameter of a procedure. Closed-procedure formals remain global; open-procedure formals are substitution positions. | KR72 26–35; PR74 420–421 |
| `фактический параметр` | **actual parameter** | **D** | Expression or source fragment supplied at a call, with different rules for closed and open procedures. | KR72 26–35; PR74 420–421 |
| `транслятор` | **compiler** | **D** | Translates an Epsilon source program to machine instructions. `Translator` remains a literal English translation, but the authors use **compiler**. | KR72 3, 26, 35–36; PR74 422, 426–429 |
| `входная программа` | **source program** | **D** | Program presented to the compiler; distinguish from its machine-code image. | KR72 7, 33; PR74 422, 426 |
| `рабочая программа` | **object program** | **D** | Program executed on the target machine after translation. Not an object-oriented “object”. | KR72 15, 39–42; PR74 417, 421–422 |
| `эталонный язык` | **canonical language (description)** | **C** | Reference-level constructs without a fully specified machine interpretation. The English paper calls this the *canonical language description*. | KR72 3; PR74 421 |
| `конкретное представление языка` | **concrete level** / **machine-dependent level** | **C** | Target-specific completion of the reference language. These are conceptual equivalents, not a verbatim pair of reserved terms. | KR72 3–4; PR74 421 |

## D.4 Translation discipline for future documents

1. Translate the Epsilon declaration `список` as **vector** consistently; translate `список слов` as **vector of words**. In discussions of dictionary/set libraries, explicitly say *hash table*, *linked list* or *vector* to prevent ambiguity.
2. Translate Epsilon `оператор` as **statement** and `операция` as **operation/operator** wherever the respective concepts are involved.
3. Keep source identifiers, code names and punctuation **verbatim** when transcribing a program. A translation of source code is a separate, documented operation; a prose translation must not silently alter syntax.
4. Distinguish **language concepts** (this appendix) from **reserved/source words** (Appendix E). For example, `слог` / *syllable* is a technical term, **not** a keyword.
5. When the sources do not provide a literal Russian–English match, use the evidence label **C** rather than asserting an official dictionary entry. Neither [KR72] nor [PR74] publishes a formal bilingual vocabulary table; this appendix derives one from the two author-written primary sources.

# Appendix E. Russian–English Epsilon source keyword correspondence (informative; added in v0.2)

## E.1 Scope of the English evidence

[KR72, pp. 5–6] prints Russian-language Epsilon delimiters, declarators, and qualifiers. [PR74, pp. 426–434] contains **English-language Epsilon source listings**, identified by the authors as illustrative programs written for the M-220. The listings are **author-authored evidence of an English rendering of Epsilon source syntax**. They do **not** establish that an original M-220 translator accepted English spellings on punched input. The authors explicitly say their illustrative listings were not debugged (PR74, p. 423). Nor do the English listings override the program-final `конец*` rule printed in [KR72].

**Status key:** **A** = Russian and English forms are attested in primary printed Epsilon source/lexical descriptions; **V** = attested source phrase or abbreviation, but whether it is an independent accepted lexer spelling is unknown. This is a **token-to-token or phrase-to-phrase crosswalk**, not a claim of interchangeable compiler input languages.

## E.2 Core source words and compound introducers

| Russian source form [KR72] | English source form [PR74] | Role | Status | Evidence |
|---|---|---|:---:|---|
| `начало` | `begin` | Opens program/procedure body | **A** | KR72 6–7, 26–27; PR74 426–427 |
| `конец` | `end` | Closes program/procedure body | **A** | KR72 6–7, 26–27; PR74 427–434 |
| `стоп` | `stop` | Halts program execution | **A** | KR72 6, 22; PR74 427–434 |
| `на` | `goto` | Unconditional control transfer | **A** | KR72 6, 20; PR74 426–434 |
| `да` | `yes` | Marks the target of a successful conditional transfer after `?` | **A** | KR72 6, 20–21; PR74 427–434 |
| `слово` | `word` | Declares a subdivided word | **A** | KR72 6, 12–13; PR74 427, 430 |
| `список` | `vector` | Declares a packed vector | **A** | KR72 6, 13–15; PR74 426, 429 |
| `список слов` | `vector of words` | Compound declaration for a vector of words; implementation-dependent | **A** | KR72 15; PR74 426, 429 |
| `константа` | `const` | Declares a named binary/octal constant | **A** | KR72 6, 9; PR74 418, 427, 430 |
| `код` | `code` | Declares a name for a bit pattern/class | **A** | KR72 6, 10–11; PR74 419, 426, 429 |
| `процедура` | `procedure` | Procedure declarator | **A** | KR72 6, 26–27, 32–33; PR74 427, 430–431 |
| `замкнутая процедура` | `closed procedure` | Runtime procedure | **A** | KR72 26–27; PR74 427, 430–431 |
| `открытая процедура` | `open procedure` | Macro-expanding procedure | **A** | KR72 32–33; PR74 427 |
| `замкнутая процедура` | `closed proc` | Abbreviated English spelling also printed in the source listing | **V** | PR74 427 |

**Variants and inflection.** [KR72, pp. 6, 17–18] allows Russian declarators to change grammatical number/gender in combined descriptions (for example `списки` or `слова`). These are morphological forms of the Russian declarators, **not new data types**. The English source in [PR74] contains `vector`, `word`, `code`, `const`, `closed procedure`, `open procedure`, and `closed proc`; it does not establish an analogous free pluralization rule or a general abbreviation rule. Preserve the spelling printed in each source.

## E.3 Shared syntax and non-keyword symbols

The following **are not translated keywords**; they are shared symbolic notation or typographic renderings. This table is a reading aid, not a new grammar.

| Concept | Notation in the two sources | Notes |
|---|---|---|
| Assignment | `:=` | Both books use an assignment symbol with these components; scan spacing is not part of its meaning. |
| Conditional transfer | `relation ? да label` / `relation ? yes label` | `?` is shared; only `да` ↔ `yes` is a word translation. |
| Procedure call | `name(actuals)` | Same structural form; actual parameter semantics depend on closed/open procedure. |
| Subscript | `name[index]`, sometimes `name[index, field]` | Same general notation; specific indexing restrictions are profile-dependent. |
| Set membership | `∈`, `∉` (also printed with epsilon-like glyphs) | Language operators, not prose words. The paper's OCR may show `ε`/barred `ε`; preserve a photographic witness for exact symbol identity. |
| Bit-field declaration | `[w1:w2:…]` | Component widths are bit counts; `:` is unchanged. |
| Vector declaration | `[length × bits]` / `[length x bits]` | The multiplication sign is subject to typography/transliteration; `vector` itself is the author-used English keyword. |

**Crucial terminator caveat:** [KR72] explicitly documents `конец*` at the end of the source program, while some English-language examples in [PR74] show `end;`. **Do not infer** that `end;` and `конец*` are interchangeable in any historical concrete implementation; the English examples were illustrative and untested.

## E.4 Proposed implementation strategy (non-normative)

A modern implementation can offer a **source-language adapter** that maps each attested Russian or English spelling to the **same internal token kind**. This is strictly a **proposed convenience**, not an assertion about original translators:

```text
RU/EN source spelling → tokenization and profile-controlled aliases
                      → canonical Epsilon token kinds
                      → unchanged Epsilon grammar and semantics
```

A proposed mode named `english-1973` could accept the English forms in §E.2 while a `russian-1972` mode accepts the Russian forms. Mixing forms, English `proc` abbreviation, plural inflection, source case/spacing normalization and final program terminators would each require explicit mode rules and tests; the table alone must not grant acceptance. In this specification the grammar in Appendix A remains Russian-only and unchanged from v0.1.

**Future checks before promoting this concordance to normative lexer rules:** examine the authors' exact printer copy and any archived input decks for English Epsilon; resolve any editorial English spellings/abbreviations; compare the formal companion system description [SYS72], if recovered; add aligned Russian/English examples to the parser corpus.

**Sources for Appendices D and E.** [KR72] V. L. Katkov, A. F. Rar, *Программирование на языке ЭПСИЛОН* (Novosibirsk, 1972), printed pp. 3–36, 40–42. [PR74] I. V. Pottosin, A. F. Rar, “Application of the Machine-Oriented Language EPSILON to Software Development,” in *Machine Oriented Higher Level Languages*, North-Holland, 1974, pp. 417–434 (paper delivered at the 1973 Trondheim meeting). Consult the corrected user-provided PDF and the scanned page images for ambiguous glyphs. Its separately added editorial errata page is **not** an authorial source and does not establish new language forms.

---

### Change log

- **0.3 (2026-11-21):** Defined `PROFILE-DEFINED` terminology (§0); an informative historical memory-layout note (§2.6); clarified the operation-dependent interpretation of untyped values (§§1, 2.2); treated lists of words as an optional core facility (§§4.5, 6.5, 7.3, Appendix A); clarified that code declarations do not set external encodings (§4.3); and recorded historical standard-library `input`/`output` evidence without making these intrinsic operations (§8). **No change** to procedure semantics or to the language's grammar beyond the availability annotation for lists of words.
- **0.2 (2026-11-20):** Added informative Appendices D (Russian–English Epsilon vocabulary) and E (source-keyword equivalences); added [PR74] as the source for these appendices and inserted cross-references. **No changes to the normative syntax, EBNF or execution semantics.**
- **0.1 (2026-11-10):** Initial reconstructed specification grounded primarily in [KR72], with [TB70] context.
