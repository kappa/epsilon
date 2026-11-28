# The EPSILON Programming Language
## Reference Specification — Version 0.4 (formal-source revision)

**Version:** 0.4 · **Date:** 2026-11-27 · **Status:** implementer-oriented edition of the historical reference language; not an official reissue.  
**Primary authority:** *ЭПСИЛОН — система автоматизации программирования задач символьной обработки* (1972) [SYS72], especially its formal canonical-language definition, printed pp. 7–34. [KR72] supplies explanation and examples; [PR74] supplies author-written English terminology and implementation experience; [TB70] supplies historical context. Page citations refer to **printed page numbers**, not PDF indices. Full references are in Appendix C.

---

# 0. Front matter: version, scope, conformance, notation

This specification describes the **1972 canonical EPSILON language** (*эталонный уровень*) using the newly recovered formal monograph [SYS72, §1, pp. 7–34]. It **revises v0.3 rather than replacing its organization**: [KR72] remains useful for examples and pedagogy, while the formal grammar and semantics in [SYS72] take precedence where the sources differ. EPSILON has two levels: the common canonical level and concrete, machine-dependent representations. The latter complete some semantics but their historical resource limitations do **not** restrict a modern superset profile. The 1965–66 SIGMA drafts and the later SIGMA macroassembler are not the target language.

**Normative** content is §§0–9 and Appendix A except material marked **informative**, **profile**, **extension**, **tentative** or **unresolved**. Appendices B–G are informative. Appendices F and G preserve the original printed grammar and the separate debugger command language, respectively; neither changes canonical EPSILON rules. Appendix D gives terminology cross-references; Appendix E documents author-attested bilingual source spellings but does not itself require historical compilers to accept both forms. A source is a canonical EPSILON program only if it satisfies the syntax, semantic restrictions, and the restrictions on its **reduced program** (*приведённая программа*, §7.9). Conforming implementations MUST implement the canonical semantics they claim, distinguish deliberately unsupported profile facilities from source errors, and document choices left to concrete representations. Core-language conformance alone does not imply historical binary or I/O compatibility [SYS72, §1.0, pp. 7–8].

**Terminology:** **MUST / MUST NOT** impose requirements on implementations of *this specification*. **ERROR** requires a diagnosis. **UNDEFINED** promises no result. **UNSPECIFIED** intentionally permits multiple outcomes without requiring a fixed choice. **IMPLEMENTATION-DEFINED** permits a documented implementation choice. **PROFILE-DEFINED** requires a named execution profile to specify the behavior; the reference language does not prescribe one universal choice. **UNRESOLVED** identifies insufficient historical evidence; it does not authorize inventing historical behavior.

**Notation:** Appendix A uses normalized EBNF: `,` concatenation; `|` alternation; `[ ]` option; `{ }` repetition; `( )` grouping; quoted terminals; `;` ends productions. [SYS72, §1] uses Backus-style productions; our EBNF is an implementation aid, not a typographic facsimile. Examples use Unicode `× ∨ ⊕ ∈ ∉ ← → ↑`; concrete source encodings are **profile-defined**.

# 1. Overview

**Kind of language.** EPSILON is an untyped, machine-oriented language for manipulating symbolic data represented as bit patterns in scalars, machine words, packed bit-fields, and lists (*vectors*). Canonical arithmetic is defined over representable nonnegative integers, subject to machine-dependent domains. It has elementary arithmetic and bitwise expressions; arbitrary symbolic encodings are described as *codes*, each with both a value and a set of admissible values. It has no block-scoped variables or built-in structured loops [SYS72, pp. 3–5, §§1.3–1.5].

**Program.** A source program is a sequence of semicolon-separated operators, beginning with `начало` and ending with `конец*`. Operators include declarations, assignments, transfers, conditional transfers, calls, machine commands, and termination. A procedure description has a header, optional explanatory legend, and `начало` / `конец` body. Before ordinary translation, the system performs **reduction**: expands open procedures, removes their declarations, and inserts required library closed procedures [SYS72, §§1.6–1.7, pp. 21–34].

**Execution model.** A translator replaces source operators with machine instructions. Execution normally proceeds to the next operator; jumps and procedures redirect control, and `стоп` terminates execution. List declarations may allocate memory *when executed*. A closed procedure executes a single generated body with global formal-parameter locations; an open procedure is substituted into source **during translation**, and is not a runtime call [KR72, pp. 7, 15, 20–22, 26–35].

# 2. Basic concepts

## 2.1 The two-level language and machines

The **canonical level** establishes syntax, object kinds, certain operations, and only **partial semantics**. A **concrete representation** supplies such parameters as machine-word width `η`, representable-number bounds `N` and `M`, significant name lengths, source alphabet, field placement, arithmetic applicability, instruction syntax, and library catalog. The monograph states that the *machine-instruction images* of operators ultimately complete the language's semantics [SYS72, Introduction and §§1.0–1.2, pp. 4, 7–11].

The following is **historical context**, not a feature cap imposed on modern canonical-plus-superset implementations:

| Property | EPSILON-M / M-220 | EPSILON-B / BESM-6 | EPSILON-Minsk / Minsk-22 |
|:--|:--|:--|:--|
| Full machine-word width `η` | 45 bits | 48 bits | **37 bits** (including sign) |
| Significant value/program/code-name characters | 5 | 6 | 6 |
| Documented source alphabet | Russian, Latin, Greek; upper/lower | Russian, Latin, Greek; upper/lower | Russian, upper/lower identified |
| Largest canonical nonnegative integer in concrete profile | `2^36−1` | `2^40−1` | `2^36−1` |
| Historical omission | No vectors of words; only simple indices | Open procedures omitted in described concrete level | Open procedures omitted in described concrete level |

[SYS72, §§2.0–2.3, pp. 35–39]. The formal source and [KR72, p. 5] disagree on the Minsk input alphabet; the table reports the formal source's description. These restrictions are useful for emulator compatibility, **not** reasons to omit vectors of words or open procedures from a modern comprehensive implementation. See also the separate *Profiles & Extensions* document for modern execution profiles.

## 2.2 Values, objects, and mutability

An EPSILON **value** is a finite bit sequence without an intrinsic type. Its interpretation depends on the operation applied to it. Historical arithmetic operations interpret operands as nonnegative integers. The language does not have distinct runtime integer, string, Boolean, record or pointer types. A **constant** has a fixed value; a declared **code** has a fixed bit-pattern value as well as a membership set; a **scalar** is a mutable machine-word-sized location; a **word** names a location whose constituent bit fields (*слоги*) are individually addressable; a **list** names a mutable header containing an address to separately stored elements; a **label** has the address of its first generated instruction and the value of the instruction word stored there [KR72, pp. 9–17, 36–37].

**Word, list and label are object kinds, not modern static types.** A whole word is usable like a scalar. A list header is usable like a scalar address. A list element or word field is a mutable location of a particular bit width. Literal codes are **not strings**. A named code, whether simple or a pattern/range, is an object with a declaration-defined value; pattern/range codes additionally define membership sets. Its value is the lower endpoint with wildcard positions zeroed, padded to the machine-word width [SYS72, §§1.3.7, 1.6.1.5.3, pp. 17, 25–26].

## 2.3 Names, binding and scope

Names are **global**. There are no nested lexical environments, local variables, or shadowing. All otherwise undescribed *value names* are treated as scalars. Every explicit declaration of a constant, code, word, list or procedure MUST precede the first use of the declared name. A name MUST NOT be declared twice. Labels require definition by labeling operators and MUST be unique in the completed program. The compiler determines identity using a profile-defined **significant prefix**, not necessarily the full spelling; the significant lengths for value/program names and code names are independently specified [SYS72, §1.2.1.3, p. 11].

Closed-procedure formal parameters are **global storage locations**, assigned from the actual arguments at each call. They are not local variables, and no copy-out occurs on return. In the reference language a formal can denote any **simple variable** (scalar, word, vector header, vector-of-words header, or label); for M-220 it MUST be a previously unused scalar [KR72, pp. 4, 26–31]. Open-procedure parameters, by contrast, are **source substitution placeholders**, not runtime bindings; they can stand for names, expressions or statements [KR72, pp. 32–35].

## 2.4 Identity, equality and membership

Object identity is not a distinct, built-in reference predicate. In canonical EPSILON, `=` and `≠` are **relations**, not value-producing expressions, and their numerical meaning is defined when both operand bit patterns represent admissible numbers; other cases are completed by the concrete representation [SYS72, §1.5.3, p. 20]. In the documented concrete representations, equality and inequality compare **all bits of the complete word**, unlike order relations, which require ordinary representable numbers for their standard meaning [SYS72, §2.3.2, p. 39].

For a list, an unindexed name reads its **header value** (an address in the documented concrete implementations); assigning that value to another compatible header aliases storage, not copies elements. Membership (`∈`, `∉`) tests the bit value against the **set of admissible values of a code** (§4.3), independent of the code's own fixed scalar-like value [SYS72, §§1.3.3, 1.5.3, 1.6.1.5.3].

## 2.5 Evaluation and observable ordering

The next operator normally executes after the current operator. An assignment evaluates its right-hand expression and assigns the result according to the destination width rule (§7.4); a conditional transfer evaluates a relation before deciding its target. A closed-procedure call assigns actual-argument values to the globally visible formal locations **in the order the parameters appear**, then enters the procedure body [SYS72, §1.6.5.3, pp. 30–31]. The original semantics do not require simultaneous assignment of all parameters; an implementation should not introduce that rule by accident. Return to the caller uses a machine-generated return location [SYS72, §§1.6.1.6.3, 1.6.5.3].

Open procedures are expanded through the formally specified **reduction** process before machine-code translation (§7.9). Other observable operand-evaluation details are not uniformly completed at the canonical level and are **PROFILE-DEFINED** where concrete instruction images matter [SYS72, §§1.0, 1.4, 1.7.3].

## 2.6 Storage and lifetime

Scalars, whole words, vector headers, constants, codes, labels, and indexed objects have **addresses and bit-pattern values**. The monograph's abstract compiled-memory description distinguishes an optional absolute-address field, a **program field**, **constants field**, **scalar field**, and **list field**. The first three are arranged during translation; vector elements are allocated during execution [SYS72, §§1.0, 1.3.0.3, pp. 7–8, 13]. [PR74, pp. 419–420] groups similar historical storage into three broader program/static/dynamic regions; these are descriptive organizations, **not** mandates for a modern implementation's physical layout.

A vector header occupies scalar storage; its elements occupy allocated memory. Executing a vector declaration calculates its length, reserves appropriate space according to the concrete representation, and assigns a new header value. A vector's **current element count starts at zero** before its first declaration executes; indexed access outside the current `1…n` range has **undefined effect** at the canonical level [SYS72, §§1.3.3, 1.6.1.1, pp. 15, 22]. Allocation failure also leaves subsequent execution **undefined at the canonical level**, although concrete runtimes can terminate or report it [SYS72, pp. 22–23].

The complete memory-cell address of an indexed object is observable through `↑`. Bit-field locations and packing within cells, address representations, and administrative allocation layout are **PROFILE-DEFINED**; the canonical language does not prescribe M-220-like leftmost packing for every implementation [SYS72, §§1.3.0.3, 1.3.6, 1.4; §2.3.1]. Assigning headers enables deliberate aliasing, including access to program-resident data when supported. No general-purpose free or garbage collector is specified [KR72, pp. 29–30, 40–42; PR74, pp. 419–420].

## 2.7 Errors and diagnostics

A source violating a syntactic or explicitly stated static restriction is an **ERROR** for a conforming translator. Violations include duplicate declarations, repeated labels, malformed code ranges, unsupported field widths, and incorrect closed-procedure argument counts. At the canonical level, out-of-range vector indexing, allocation failure, and assignments with nonzero bits discarded by the destination-width rule have **undefined execution**, not a universally prescribed runtime diagnostic. Concrete profiles may supply checks or other behavior. §9 distinguishes static violations from undefined execution [SYS72, §§1.0, 1.3.3, 1.6.1.1–1.6.2].

# 3. Lexical structure

## 3.1 Source representation

The 1972 canonical definition does **not** specify Unicode, UTF-8, byte encodings, newline representation, or a universal electronic spelling of mathematical operators. Every concrete implementation MUST define its source alphabet and transliteration/normalization policy. In this specification, all sample text is UTF-8 with Unicode symbols. This is an **editorial representation**, not an assertion that original 1960s punched input used these characters [KR72, pp. 5–6].

The documented alphabet contains three groups: **principal symbols** (letters, digits, operators, separators, brackets, describers), **supplementary symbols** (profile-specific, usable only in code names and annotations), and **quotation marks**. Historical examples use **one pair of single quotation marks** for code names and octal constant bodies. A quoted code name is not a modern string literal [KR72, pp. 5–6, 8–11].

## 3.2 Whitespace and source layout

Line boundaries do not affect program execution and can occur inside tokens as printed in the manual. No exponent, superscript, subscript or other off-line typography is allowed in the source. The formal grammar explicitly includes the **space** as a separator [SYS72, §1.1.1, p. 9], while [KR72, pp. 6–7] says physical line breaks may divide printed sequences without changing the program. How those source-media conventions map onto an electronic lexer remains **PROFILE-DEFINED**. A compiler SHOULD expose a `strict-1972` token view alongside a practical Unicode source adapter. Within quotation marks or free-form annotations, the original characters are preserved except as the selected profile requires [KR72, pp. 6–7].

## 3.3 Tokens and reserved words

The reference-level literal words are: `начало`, `конец`, `стоп`, `на`, `да`, `слово`, `список`, `константа`, `код`, `процедура`, `замкнутая`, `открытая`. The book allows grammatical-number/gender variations of describers in compressed declarations (e.g., `списки`); they denote the same describer [KR72, pp. 6, 17–18]. Machine-dependent command names, library-procedure names and debug commands are **not** additional core keywords. **Bilingual cross-reference:** see Appendices D and E for terminology and the English-language forms printed by the authors in [PR74]; their appearance in that paper is not proof that an original Soviet translator accepted English input.

The principal punctuation includes `,`, `:`, `;`, `:=`, `=`, `?`, `(`, `)`, `[`, `]`, and the program-final `*` after `конец`. Operators include `+`, `−`, `×`, `/`, `&`, `∨`, `⊕`, `←`, `→`, `↑`, `<`, `≤`, `>`, `≥`, `=`, `≠`, `∈`, `∉`. The formal separator inventory includes the **space** alongside `,`, `:`, `;`, `:=`, `?`, `на`, `да`, and `стоп` [SYS72, §1.1.1, p. 9]. **Note:** `*` inside a code pattern denotes a bit wildcard; as part of `конец*` it terminates a source program. A source adapter MAY accept ASCII aliases but MUST document them [KR72, pp. 5–7, 10–11, 16–17, 21].

## 3.4 Decimal numbers and quoted octal bodies

An unquoted numeral is a **nonnegative decimal integer**, even when it begins with zero: `012` means decimal twelve. Quoted **octal** digit sequences are used on the right of a `константа` declaration and as octal machine-operation/address forms in some profiles. For example, `константа C='23'` denotes the bit value encoded by octal 23; bare `23` in an ordinary arithmetic expression is decimal. Binary bit sequences on the right of `константа ... =` are **not** ordinary decimal tokens [KR72, pp. 7, 9].

## 3.5 Identifiers and collisions

A **value name** is a nonempty sequence of letters/digits starting with a letter. A **program name** (label or procedure) is a nonempty sequence of letters/digits containing at least one letter, but it **may begin with a digit**. A **code name** is an arbitrary profile-allowed sequence enclosed in single quotes. Only the profile's first **N significant characters** participate in comparing value/program/code names; a program name's significant prefix must contain at least one letter. M-220 uses N=5; BESM-6 and Minsk-22 N=6 [KR72, pp. 7–9].

In the three historical concrete representations, ordinary input programs cannot use names beginning with Cyrillic soft sign `Ь` / `ь`; those names are permitted in library-procedure descriptions. Library result scalars conventionally begin with hard sign `Ъ` / `ъ` [SYS72, §2.2, pp. 36–37]. These **historical concrete-representation** restrictions need not constrain a new Unicode source profile.

## 3.6 Annotation text and comments

A procedure declaration, **closed or open**, has a header followed by `;`, an optional free-form explanatory **legend** (*легенда*), and a body beginning with `начало`. The formal grammar defines which symbols may appear in a legend; `начало` itself is the body delimiter. Legends do not change runtime behavior [SYS72, §§1.6.1.6–1.6.1.7, pp. 27–28].

No general line-comment or brace-delimited comment syntax is part of the canonical grammar. A modern translator MUST NOT treat `//`, `#`, or `/*...*/` as historical EPSILON comments without a named extension. Published explanatory comments enclosed in `{...}` are not thereby canonical Epsilon source syntax [KR72, p. 27; SYS72, pp. 27–28].

# 4. Types and values

There is **no static type system** comparable with ALGOL/Pascal. The kinds below are compile-time object classifications with machine-representation constraints, not runtime tagged types [KR72, pp. 4, 9–17].

## 4.1 Scalar, constant and machine word

A scalar holds a mutable machine-word value. A numerical constant is a **representable nonnegative decimal number** within the concrete profile's bound `N`; a named program constant has a binary or quoted-octal definition and a fixed bit-pattern value. For an octal definition the source representation must fit that profile's maximum octal value `M`; the value of a declared binary constant is padded on the left to a machine word [SYS72, §§1.0, 1.2.2, 1.3.1, 1.6.1.4, pp. 9, 12–14, 24–25].

A declared whole `слово` has the same machine-word-sized storage as a scalar, but supplies a named partition into fields. Canonical EPSILON does not provide signed numeric literals or floating-point expressions; concrete machine commands can still perform operations outside the canonical arithmetic model [SYS72, pp. 4–5, 33].

## 4.2 Words and fields (*слова* and *слоги*)

A declaration `слово A[3:6:13:20];` gives **four logically ordered syllables** (*слоги*) of those widths in one machine word; syllables are indexed `1, 2, …`. The sum of field widths MUST fit the word size `η`, and each width is a declared numeric bit count, not a runtime expression. A whole word is addressable as one object; its syllables are separately indexed objects sharing the same cell [SYS72, §§1.3.5–1.3.6, 1.6.1.3, pp. 16–17, 24].

**Physical bit placement is PROFILE-DEFINED**, not universally left-aligned: [SYS72, §2.3.1, pp. 37–38] explicitly gives different placements for M-220 and BESM-6. Reading a syllable right-justifies its bits and zero-fills the rest of the expression register [SYS72, §1.4.3, p. 19]. Writing one field leaves other fields intact **when** the assigned value fits under the canonical rule (§7.4); otherwise the canonical result is undefined.

## 4.3 Codes: individual values and sets

An EPSILON `код` declaration defines **two related things** for a quoted code name:

1. a **set of admissible bit-pattern values**, used by `∈` and `∉`;
2. a **declared value of that code object**, available wherever a primary expression is allowed.

For `код 'x'=1010;`, both are the single 1010 bit pattern. For `код 'set'=10**;`, the admissible values are the four patterns 1000–1011 and the **declared value of the code object** is `1000` (zero-padded to `η` bits). For `код 'range'=0010:1010;`, the admissible values form the specified interval and the value is its lower endpoint `0010`. A wildcard range masks the wildcard positions in both endpoints and the tested word when evaluating membership [SYS72, §§1.3.7, 1.6.1.5.3, pp. 17, 25–26].

For a range, the endpoint patterns MUST have the same length and identical wildcard positions; after replacing wildcards by zeros, the lower endpoint MUST not exceed the upper endpoint. A pattern without an explicit `:` is defined equivalently as the range `pattern:pattern`. This **does not** restrict expression use to simple codes: the canonical grammar calls every `код` an object [SYS72, §§1.3.0.1, 1.4.1, pp. 12, 18].

Code declarations describe data representations, **not** the source program's character encoding or an external I/O stream's encoding.

## 4.4 Lists and headers

`список A[100×9];` declares a vector header `A` and, when executed, allocates a vector of **100 nine-bit elements**, numbered from **1**. The length may depend on a scalar; element width is a fixed declared bit count. The header occupies an entire scalar-field cell, while the vector's elements occupy one or more cells in the list field [SYS72, §§1.3.3, 1.6.1.1, pp. 14–15, 22].

The canonical grammar guarantees each element's bits lie **within one containing memory cell**, with placement and header encoding governed by the concrete representation. M-220 and BESM-6 pack elements tightly from the left of each cell [SYS72, §2.3.1, pp. 37–39]; that precise ordering is **not a universal canonical requirement**. Before its first allocation, a vector's current number of elements is zero. Executing the declaration establishes the new length and header value. `A` refers to the header; `A[i]` to element `i` for `1 ≤ i ≤ current length`; out-of-range access has undefined effect [SYS72, §§1.3.3.3, 1.6.1.1.3].

A zero-length declaration may be used to establish a header for low-level aliasing, as illustrated in [KR72, pp. 29–30]; the precise behavior of manual header manipulation depends on the memory profile.

## 4.5 Lists of words (optional core facility)

A **list of words** (`список слов`, *vector of words*) is a vector of full machine words, each logically partitioned into syllables. Its syntax and semantics belong to the **formal canonical language** [SYS72, §§1.3.4, 1.3.6, 1.6.1.2, pp. 15–17, 23]. For example, `список слов L[10000×3:6:12:12];` supplies `L[i]` (entire word) and `L[i,j]` (the jth syllable in word i).

**Concrete availability is PROFILE-DEFINED:** some original systems omitted the facility, but [PR74, p. 418] attests use in other implementations. A profile offering a comprehensive historical-language superset **SHOULD support** it; a declared strict profile that omits it MUST diagnose its use. Field packing within each word remains profile-defined. No historical machine-specific absence limits the capabilities of a modern reference profile.

## 4.6 Addresses and labels

Every **object** has both an address and a value [SYS72, §1.3.0.3, p. 13]. `↑object` denotes the **address of the object's containing memory cell**, so the formal grammar permits `↑` on constants (including numeric constants), named codes, scalar variables, syllables, indexed vector elements, and labels [SYS72, §§1.3, 1.4.1–1.4.3, pp. 12–19]. The exact numeric address representation is profile-defined; a packed element's address identifies its containing **cell**, not its bit offset.

`↑A` for a vector names the location of its **header**; `↑A[i]` names the cell containing element `i`. In the described concrete layouts, `A` itself holds the first vector-cell address, so `A` and `↑A[1]` agree when the vector has an allocated first element [KR72, p. 17; SYS72, §§1.3.3, 2.3.1].

A **label** is a special variable: its **address** is that of the first machine instruction generated for its attached statement (or the next cell when the statement has an empty image), while its **value** is the *contents of that machine cell*, not the address [SYS72, §1.3.8.3, p. 18]. Thus `↑label` and `label` have different meanings. Machine-instruction modification through label values is concrete-profile-dependent [PR74, p. 420].

# 5. Syntax: program structure

## 5.1 Program and translation unit

**Syntax.** A complete program has the form `начало operator ; ... ; operator конец*`. There are **no modules, imports, namespaces, source-file declarations or separately specified compilation-unit syntax** in the 1972 reference grammar. Physical source-file concatenation and linking/complexation are tools and implementation facilities rather than core syntax [KR72, pp. 7, 43–44].

**Scope / binding.** One program creates one global namespace. Names of declared objects and procedures are visible only after their declaration; labels may be referred to by jumps and MUST be unique throughout the completed program.

**Type rule.** The source sequence must resolve to valid operators. There is no declaration of a program result type.

**Evaluation.** After translation, execution begins at the first executable operator and proceeds sequentially unless redirected. Declarations may have no generated instructions, or in the case of lists generate executable allocation operations.

**Errors.** Missing `начало`/`конец*`, malformed separators, duplicate names and unresolved targets are errors, as are violations of the relevant semantic restrictions in either the source or its reduced form [SYS72, §1.0, p. 7]. The fate of control falling through `конец` without `стоп` is not specified; **program termination is not automatic**.

**Example.** `начало A:=1; стоп конец*`. For contrast, `начало A:=1 конец*` may reach the physical end without stopping; do not assume an implicit return-to-OS operation. [KR72, pp. 7, 15, 22].

## 5.2 Declaration placement

Descriptions (declarations) are themselves operators in the program stream. An ordinary constant, word, list or procedure description MUST appear before the first use of the described name; code names likewise require a valid preceding description in the canonical name-binding rules. A repeated description of a name is invalid. Common describers may be written once for several comma-separated descriptions, e.g., `списки A[100×45], Б[200×45];`; that is shorthand for separate declarations [KR72, pp. 17–18]. A **runtime list declaration** differs from other definitions and is covered by §7.3.

## 5.3 Procedure bodies and absence of blocks

`начало`/`конец` brackets form a procedure body and delimit a whole program, but **not a lexical block introducing new local names**. A procedure body is a sequence of operators. Open-procedure definitions may be nested inside other open procedures, subject to restrictions (§7.9); nested descriptions do not thereby create a local namespace [KR72, pp. 4, 26–27, 32–33].

## 5.4 Program examples and source fragment status

Some printed demonstrations contain ellipses for machine-specific input and output. Ellipses in those demonstrations are **placeholders**, not an EPSILON executable operator. An implementer test corpus MUST distinguish exact source programs from illustrative fragments; §7.12 provides a self-contained example using only documented arithmetic and branching [KR72, pp. 22–25].

# 6. Expressions

Each construct below follows the six-part form: **Syntax — Scope/binding — Type rule — Evaluation — Errors — Example**.

## 6.1 Primary expressions

**Syntax.** `primary = object | formalName`, with formal names meaningful only within an open-procedure definition. The formal object's alternatives are **constant, variable, or code** [SYS72, §§1.3.0.1, 1.4.1, pp. 12, 18]. A constant may be a decimal literal or a declared program constant; a variable can be a scalar, word, vector header, syllable, vector element, label, or vector-of-words element; a **code name may be used as a primary even when its declaration denotes a pattern or range**.

**Scope / binding.** Names resolve according to declaration and significant-prefix rules; otherwise an eligible value name defaults to a scalar. A formal name is a source placeholder during open-procedure reduction, not a runtime object (§7.9).

**Type rule.** Primary values are bit patterns. Scalars and unindexed words/headers are whole-cell values; indexed elements have their declared field widths, while a code object has the declared value specified in §4.3.

**Evaluation.** Reading an indexed element right-aligns its bits in a machine-word-sized expression register and zero-fills the higher positions [SYS72, §1.4.3, p. 19]. Code names yield their declared bit-pattern value. A label read as data yields the contents of the first image cell of its labeled statement.

**Errors.** An undeclared code name, invalid object binding, or out-of-bounds subscript is invalid or has undefined effect as separately specified. An uninitialized scalar reads the **then-existing contents of its machine memory cell**; the canonical language does not promise zero-initialization [SYS72, §1.3.0.3, p. 13].

**Example.** `Б[6]` reads element 6; `Б` reads the header; `↑Б` retrieves the header's cell address. If `код 'set'=10**;` has been declared, `'set'` is a primary with declared value `1000` as well as a membership-set name.

## 6.2 Binary arithmetic

**Syntax.** `arithmeticExpression = primary, arithmeticOp, primary`; `arithmeticOp = '+' | '−' | '×' | '/'`. There is **at most one binary operation** per expression; general precedence and parenthesized expression trees are not canonical EPSILON syntax [SYS72, §§1.4.1, 1.4.3, pp. 18–19].

**Scope / binding.** Ordinary object/identifier resolution applies; arithmetic introduces no binding.

**Type rule.** The canonical language defines nonnegative **representable integers**, bounded by the named concrete profile's `N`; data remain untyped bit patterns. Concrete systems determine which operand pairs are applicable for each operation [SYS72, §§1.0, 1.4.3, pp. 9, 19].

**Evaluation.** Ordinary arithmetic meanings apply to applicable pairs: subtraction is nonnegative in the canonical numerical domain, division yields the integer quotient, and the low-level machine image completes other cases. **No universal modular wraparound rule** follows from the canonical level. The M-220 and Minsk implementations limit ordinary arithmetic to 36 significant bits; BESM-6 to 40 [SYS72, §2.3.1, pp. 37–39].

**Errors.** If the profile's arithmetic operation is not applicable to the bit patterns, further execution is **undefined at the canonical level**; division by zero and results outside the representable numerical domain require profile semantics [SYS72, §1.4.3, p. 19].

**Example.** `S:=S+A[i];` is valid. `S:=S+A[i]×2;` is not one canonical expression and requires intermediate assignments.

## 6.3 Bitwise operations and shifts

**Syntax.** `bitwiseExpression = primary, ('&' | '∨' | '⊕'), primary`; `shiftExpression = primary, ('←' | '→'), shiftAmount`, where `shiftAmount` is an **object**, or a formal name awaiting open-procedure substitution [SYS72, §1.4.1, p. 18]. It is **not limited to a numeric literal**: `A←K` is a valid canonical syntactic form when `K` is a scalar or another permitted object.

**Scope / binding.** Operands use ordinary global binding; no bindings are introduced.

**Type rule.** Bitwise operations act on complete `η`-bit register values; shift amounts are interpreted numerically and must not exceed a profile-defined representable limit `R` [SYS72, §1.4.3, pp. 19–20].

**Evaluation.** `&` combines bits by AND, `∨` by OR, and `⊕` by XOR. For `x←n`, output bit `i` (numbered from the **right**, starting at 1) is input bit `i−n` when `i−n≥1`, otherwise zero. For `x→n`, output bit `i` is input bit `i+n` when `i+n≤η`, otherwise zero. Thus shifts are zero-filling logical shifts on `η`-bit patterns, not automatically arithmetic operations [SYS72, §§1.0, 1.4.3, pp. 9, 19–20].

**Errors.** The permitted shift count upper bound `R` and behavior outside the applicable domain are profile-defined. The canonical source does not require a particular diagnostic, and a translator MUST NOT silently substitute signed/right-arithmetic shift behavior.

**Example.** Both `A:=A←2;` and `A:=A←K;` are syntactically valid. The latter uses the current numeric value of `K`.

## 6.4 Address extraction (`↑`)

**Syntax.** `addressExpression = '↑', object`. The formal grammar does **not** limit `↑` to mutable variables; an **object** includes decimal/named constants and named codes as well as variables and labels [SYS72, §§1.3.0.1, 1.4.1, pp. 12, 18].

**Scope / binding.** Resolve the object to its canonical storage address. No new binding is introduced.

**Type rule.** The result is a numeric **machine-cell address** in the representation defined by the concrete profile, not a tagged pointer or bit pointer.

**Evaluation.** Return the object's cell address. Packed elements in the same cell have the same `↑` result. `↑A` refers to the vector header's cell; `↑A[1]` refers to the containing cell of its first element, when that element exists [SYS72, §§1.3.0.3, 1.4.3, pp. 13, 19].

**Errors.** A nonexistent object or an invalid indexed object is erroneous or undefined according to its own rules. Address extraction of a **valid constant or code object is not prohibited** by the canonical grammar; the address-space details depend on the profile.

**Example.** `P:=↑A[i];` stores a cell address; `Q:=↑'letters';` is syntactically meaningful when the code name is declared, even if it denotes a range.

## 6.5 Index expressions and subscripts

**Syntax.** `index = simpleIndex | simpleIndex, ('+' | '−'), simpleIndex`, where `simpleIndex` is a **constant**, **scalar**, or an open-procedure formal name [SYS72, §1.3.3.1, p. 14]. This is more precise than permitting an arbitrary object or general expression. A word syllable or vector element uses one index; a vector-of-words syllable uses two comma-separated indices. The historical M-220 concrete representation restricted indices to the simple form [SYS72, §2.1(M), p. 36].

**Scope / binding.** Indices resolve in the global environment except that formals are substituted during source reduction.

**Type rule.** Elements and syllables are **1-based**. An index's value must denote a valid positive element/field number; vector length is determined by the last executed allocation of its declaration.

**Evaluation.** Compute the indicated index and select the corresponding indexed object. The physical position of packed bits is profile-defined, and reads right-align the selected bits as specified in §6.1.

**Errors.** Index zero, an index larger than the current vector length, or a syllable index beyond the number declared has **undefined effect** under the canonical description [SYS72, §§1.3.3–1.3.6, pp. 15–17]. Profiles may additionally diagnose such accesses. Index arithmetic outside the representable domain is also profile-dependent.

**Example.** `A[K+1]` is canonical; a strict M-220 implementation requires computing the index separately.

## 6.6 Relations: comparison and set membership

**Syntax.** `relation = primary, comparisonOp, primary | primary, membershipOp, codeName`, where `comparisonOp = '<'|'≤'|'>'|'≥'|'='|'≠'` and `membershipOp = '∈'|'∉'`. In an open-procedure body a formal name can also stand in place of a code name [SYS72, §1.5.1, p. 20]. Relations occur in conditional operators, not as ordinary value-producing expressions.

**Scope / binding.** Operand and code names use the standard global binding rules; formal names are substituted before ordinary execution.

**Type rule.** For the canonical numerical relations, bit patterns must represent numbers in the selected profile's domain. A membership test uses the named code's **set of admissible values**, not merely the code object's own value.

**Evaluation.** When both operands are representable numbers, the canonical comparison has the ordinary mathematical truth value; in other cases canonical execution is **undefined** unless a concrete representation supplies semantics [SYS72, §1.5.3, p. 20]. Documented historical concrete implementations compare all bits for `=` and `≠` even in cases where ordinary number comparison is not applicable [SYS72, §2.3.2, p. 39]. For membership, wildcard positions are ignored as required by the code-declaration semantics (§4.3).

**Errors.** Unknown code names and malformed relations are source errors. Numeric comparison of bit patterns that do not denote representable numbers has **no universally defined canonical result**; consult the profile.

**Example.** `A[i]∈'буква'? да L;` tests code membership; `A[i]≠0? да L;` tests inequality using profile-completed comparison semantics.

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

**Type rule.** A constant is an immutable bit value. Every named code has a declaration-defined expression value and a set of admissible bit values; patterns and ranges are **not** excluded from primary expressions [SYS72, §§1.3.7, 1.4.1, 1.6.1.5.3].

**Evaluation.** Definitions normally generate no runtime instructions; their values and code sets are resolved at translation time.

**Errors.** Invalid binary/octal digits, mismatched wildcard range lengths/positions, descending ranges, unrepresentable declared literals, use before definition or name collisions are errors.

**Example.** `код 'плюсы и минусы'=10**;` admits four encodings, has declared value `1000`, and may be used both in `x∈'плюсы и минусы'? да L;` and as a primary expression [SYS72, §§1.4.1, 1.6.1.5.3, pp. 18, 25–26].

## 7.3 Words and lists

**Syntax.** `слово A[3:6:13:20];`; `список T[100×9];`; `список T[N×9];`. Where the optional list-of-words facility is supported: `список слов L[100×3:6:12:12];`. The colon separates field widths; `×` separates list length from element width or word field layout [KR72, pp. 12–15].

**Scope / binding.** Each declaration introduces one global name. A word declaration establishes an ordered partition of one storage word. A vector declaration establishes the header name and the element structure; actual placement of syllables is completed by the profile.

**Type rule.** Field widths and ordinary list element widths MUST be positive numeric literals. Their sum for one word MUST be no greater than machine-word width. List length may be a constant or a scalar evaluated at execution.

**Evaluation.** Word structure is fixed by translation. A list description **executes**, computes required cells, allocates them and assigns the base address to the header. If execution returns to the description, it allocates a new region [KR72, pp. 15, 41].

**Errors.** An oversized word layout or illegal field width is a declaration error; a profile that intentionally omits vectors of words must report their unsupported use. **List-memory exhaustion makes subsequent execution undefined at the canonical level**, rather than requiring a particular runtime error mechanism [SYS72, §§1.6.1.1–1.6.1.2, pp. 22–23]. A zero-length ordinary vector can be used as a fictitious header [KR72, pp. 29–30].

**Example.** `список Ф[0×7];` introduces a header that can later be assigned `Ф:=А;` to access A's data through `Ф[i]`. This is a documented technique, not an ordinary deep copy [KR72, pp. 29–30].

## 7.4 Assignment

**Syntax.** `assignment = variableReference, ':=', expression`. A destination MUST be a **mutable variable**, including a scalar, whole word, vector header, syllable, vector element, vector-of-words element, or (in suitable concrete contexts) a label as a machine-instruction value [SYS72, §§1.3.0.1, 1.6.2.1, pp. 12, 28–29].

**Scope / binding.** Ordinary global name rules apply; eligible undeclared value names denote scalars. Assignment introduces no local binding.

**Type rule.** Let the destination contain **m bits** within a machine cell. The expression is evaluated as an `η`-bit register value; the canonical assignment rule examines its rightmost `m` bits [SYS72, §1.6.2.3, p. 29].

**Evaluation.** If **every bit above the rightmost `m` bits is zero**, store those `m` bits as the destination's value. This preserves unrelated fields in the same containing machine cell. Assigning an address-valued expression to a vector header changes the header value and can create aliasing.

**Errors.** If **any discarded higher bit is 1**, the assignment's behavior is **undefined at the canonical level**, not necessarily a parser error and not a guarantee of truncation. Concrete systems may exhibit side effects outside the destination field [SYS72, §2.3.1, p. 38]. Assignment to an immutable constant or code is invalid.

**Example.** With `слово A[4:2]`, assigning binary `11` to `A[2]` is defined; assigning binary `1101` to `A[1]` (a four-bit field) is defined, but copying that value into two-bit `A[2]` is canonically undefined because a discarded higher bit is 1 [SYS72, §1.6.2.3, p. 29].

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

**Evaluation.** `стоп` terminates execution. The image of an empty operator is empty. `конец*` closes the source, but does not itself specify an implicit runtime halt [SYS72, §§1.6.7–1.7, pp. 32–33].

**Errors.** No independent operand error exists. What happens if a program reaches physical end-of-code without an explicit stop is unspecified by the historical text.

**Example.** `Выход: ;` is an empty labeled operator followed by a separator. `стоп` is an explicit termination operator.

## 7.8 Closed-procedure declaration and call

**Syntax.** `замкнутая процедура НОД(a,b); начало ... конец` declares a closed procedure, with optional **legend** between the header's `;` and `начало`. The formal grammar has two distinct call/header forms: **both without parentheses**, or **both with parentheses containing the same nonzero number of actual/formal parameters** [SYS72, §§1.6.1.6, 1.6.5, pp. 27, 30–31]. Actuals are **primary expressions**, not general binary expressions.

**Scope / binding.** The procedure and its formal variables are globally named. Canonical formals are **simple variables**: scalars, whole words, ordinary or word-vector headers, and labels [SYS72, §§1.3.0.1, 1.6.1.6.1]. Historical M-220 imposed a stricter scalar-only/new-name rule. No local block scope is introduced.

**Type rule.** Arity and the *presence/absence of parentheses* must match. Every actual must be one primary expression; the storage representation of the corresponding formal must be meaningful in the selected profile.

**Evaluation.** The generated procedure description first **skips its body** in ordinary sequential flow; its machine image contains the body and a *return place* following it [SYS72, §1.6.1.6.3, p. 28]. At a call, actual-parameter values are **assigned to formals in textual parameter order**, after which control enters the translated body. In the canonical **machine-image description**, the call installs a return-transfer instruction in the procedure's return location [SYS72, §1.6.5.3, p. 31]. A modern translator may implement an equivalent control-flow mechanism where the difference is not observable; it must not thereby claim that historical EPSILON guaranteed recursion-safe activation records.

**Errors.** Mismatched arity or parenthesis form, non-primary actual, invalid formal, or use before declaration is invalid. Canonical semantics do not promise recursion-safe activation records.

**Example.** `замкнутая процедура СУММА(n); начало ... конец; ...; СУММА(10);` uses globally visible formal `n`. [KR72, pp. 26–31].

## 7.9 Open-procedure declaration and call (macro expansion)

**Syntax.** `открытая процедура выборка(P,Q); начало ... конец` declares an open procedure; a legend may appear after its header `;`. Every actual argument is either an **expression** or a **semicolon-separated sequence of operators**. Formal parameters are **formal names** that can occupy the appropriate grammatical positions during source substitution [SYS72, §§1.2.1, 1.6.1.7, 1.6.6, pp. 11, 28, 31–32].

**Scope / binding.** Formal names have their special placeholder role **only** in an open-procedure definition when matching that definition's formal-parameter names; they are not runtime bindings. Reduction substitutes the actual source fragments; ordinary global rules apply to the final reduced program. The canonical process specifies no automatic hygienic renaming of generated labels.

**Type rule.** The input **and reduced** programs must meet their relevant syntactic/semantic requirements. An actual argument is not an arbitrary free-form string: it must derive as an expression or operator sequence in the formal grammar. The matching open-call and open-header forms must both have parentheses with matching arity or both omit parentheses [SYS72, §§1.0, 1.6.6, pp. 7, 31–32].

**Evaluation / reduction.** The algorithm in [SYS72, §1.7.3.1, pp. 33–34] is normative historical evidence:

1. Find an open-procedure call **outside an open-procedure declaration**; replace it with the corresponding body (or an open-library procedure body), substitute formal names with actual fragments, and **exclude any nested open-procedure declarations from the inserted operator sequence**. Repeat until no such calls remain.
2. Delete all remaining open-procedure declarations from the program.
3. Determine unresolved **closed** library procedure names, insert their stored closed-procedure declarations before the first call that needs each, and repeat as required.

The result is the *reduced program* (*приведённая программа*) submitted to ordinary translation. This formal staging supersedes the less precise v0.3 description of an undifferentiated 'macro prepass'.

**Errors.** Failed source substitution, collisions from repeated generated names/labels, unbound open calls, or failure to terminate expansion cannot produce a conforming reduced program. As [PR74, p. 421] notes, programmers often pass internal labels as formal parameters to avoid collisions.

**Example.** `открытая процедура выборка(P,Q); начало i:=P; Q; S:=A[i] конец;` called as `выборка(i−1, i<1? да Г)` inserts `i:=i−1; i<1? да Г; S:=A[i]` into the reduced source (assuming the names resolve).

## 7.10 Library procedure calls

**Syntax.** Library procedures use the ordinary closed/open procedure-call operator syntax; they are **not extra language keywords** [SYS72, §§1.6.5–1.6.6, pp. 30–32].

**Scope / binding.** A concrete EPSILON system defines the names of available closed and open library procedures. A library name applies only where it has not been defined as an ordinary name by a program description or label. The generated/reduced program may include library-internal names disallowed in ordinary input source [SYS72, §§1.6.5.3, 1.6.6.3, 2.2].

**Type rule.** Formal/actual counts, parenthesis shape and expression-vs-operator-sequence requirements follow the procedure category. No machine-independent library signature catalog is fixed by the canonical language.

**Evaluation.** Open-library calls participate in the open-procedure reduction; closed-library declarations are inserted in the subsequent closed-library pass before the corresponding calls [SYS72, §1.7.3.1, pp. 33–34]. Runtime execution of the resulting closed procedures follows §7.8.

**Errors.** An unresolved library name or missing dependency prevents construction of a valid reduced program. Library-specific I/O failures and calling conventions are governed by the selected library.

**Example.** A program can use a known library-procedure name without a source-level declaration; the reduction stage incorporates the appropriate library body [KR72, pp. 35–36; SYS72, pp. 30–34].

## 7.11 Raw machine commands

**Syntax.** At the canonical level, a machine command is `(`, a **profile-defined command body**, `)`. Its inner grammar is deliberately **not specified** by the reference language [SYS72, §1.6.9.1, pp. 32–33]. M-220's four-field example `(50,2500,0,0)` belongs to its concrete representation [KR72, pp. 36–37].

**Scope / binding.** Address operands resolve via the selected machine profile. A label on a command makes the instruction accessible by that label as a mutable word on some historical machines.

**Type rule.** The fields must fit the target machine instruction format. No machine-independent instruction algebra is defined.

**Evaluation.** A command has **no canonical semantics**: its translated instruction image can perform machine operations outside the ordinary reference-language facilities [SYS72, §1.6.9.3, p. 33]. The M-220 example modifies labeled machine instructions by operating on their word values.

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

**The canonical grammar establishes no intrinsic machine-independent `print`, `read`, `array.length`, file I/O, clock, string type, or allocator call.** The essential built-in *operators* are arithmetic/bitwise/shift/address operations, assignment, transfer, conditional transfer and stop. The list allocator is invoked **implicitly** by a list description, not by a standardized call API [KR72, pp. 13–17, 19–22, 35–37].

The library mechanism resolves standard procedure names from an archive at translation time (§7.10). [SYS72, §2.10, p. 54] says the growing set of library procedures is **not exhaustively fixed**, but describes an expected minimum repertoire: scalar and vector input, octal/decimal printed output for scalar and vector values, punched output, exchange with external memory, decimal↔binary conversion, and text printing. **These are documented service categories, not mandated procedure identifiers or new source operators.** A conforming core compiler must not invent a universal historical library naming scheme.

**Historical `input` and `output` procedures (informative).** Pottosin and Rar explicitly call `input` and `output` **standard EPSILON procedures** [PR74, p. 425]. Their published EPSILON listings exhibit both calls with a vector identifier, such as `input(program)`, `input(record)`, `input(id list)`, `output(record)` and `output(id list)` [PR74, pp. 428–429, 432], and two-argument calls `input(x, y)` and `output(x, y)` [PR74, pp. 432–433]. For the latter calls, the authors explain that the **first argument is a pointer to the first memory cell to be transferred** and the **second is the length of the information to be transferred** [PR74, p. 432]. The paper does not adequately specify the one-argument form, whether distinct signatures or special library handling are intended, the unit of length, input/output stream selection and state, character encoding, EOF behavior, or errors. The listings are explicitly illustrative and **not debugged** [PR74, p. 423]; they do not independently establish that both calling forms worked in a historical translator.

Standard-library implementors seeking compatibility with these historical sources can provide `input` and `output` routines, documenting the treatment of each attested call form and all otherwise unspecified behavior. These names are *library procedures*, **not intrinsic EPSILON statements, language keywords, or a universal core I/O requirement**. The English names are attested; corresponding Russian library names are **not established by this evidence**.

**Катунь** is a *separate preprocessor/library system*, not reference-language syntax. The 1972 appendix discusses a procedure archive and procedures such as `ТЕКСТ`, `ЧИСЛО`, `СТРОКА`, `РАЗМЕТКА`, and `КАНАЛ`; it allowed some quoted character sequences as actual parameters and numeric print-format specifications that ordinary EPSILON does not allow. Катунь inserts library descriptions and transforms this enhanced source into ordinary EPSILON source before translation [KR72, pp. 53–56; TB70, p. 11]. A **Катунь-compatible** dialect MUST therefore define a *separate preprocessing grammar* and output semantics; it MUST NOT quietly add string literals to the EPSILON core.

The Epsilon debugger described in [KR72, pp. 45–52] is likewise an **external source-transforming debugger language**, not part of the ordinary executable language. It adds/replaces operators before compiling the program, and has distinct syntax and diagnostics. Its commands are **out of scope** for this core specification.

# 9. Program execution, errors, and limits

## 9.1 Translation and initialization

The canonical language defines an observable **reduction order**: replace open-procedure calls outside open declarations, remove open declarations, and insert needed closed-library declarations (§7.9). The implementation may organize its actual compiler passes however it wishes, provided that the resulting reduced program and object behavior conform to this order [SYS72, §1.7.3.1, pp. 33–34]. [TB70, pp. 12–13] describes the BESM-6 implementation as a multi-pass compiler, but that concrete staging is not canonical syntax or semantics.

The canonical initial value of a scalar, word or header is whatever bit pattern occupies its storage cell when execution begins; the language does **not** mandate zero-initialization [SYS72, §1.3.0.3, p. 13]. A deterministic modern profile may choose initial values, but that is a profile choice. Programs SHOULD initialize storage before depending on its value.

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
| Assign with any nonzero discarded high bit | **UNDEFINED** | [SYS72, §1.6.2.3, p. 29]; fitting low-bit assignment is defined |
| M-220 index with `+`/`−` | **PROFILE ERROR** | [KR72, p. 13] |
| M-220 formal not a fresh scalar | **PROFILE ERROR** | [KR72, p. 26] |
| Runtime list allocation exhaustion | **UNDEFINED in canonical level** | [SYS72, §§1.6.1.1–1.6.1.2]; historical profiles may halt or branch |
| Division by zero | **PROFILE-DEFINED / UNDEFINED** | No canonical numerical result is guaranteed when division is inapplicable [SYS72, §1.4.3] |
| Arithmetic outside profile domain / negative subtraction | **PROFILE-DEFINED or UNDEFINED** | Operation applicability and result are supplied by concrete images [SYS72, §1.4.3] |
| Index zero or past current length / out-of-range syllable | **UNDEFINED** | [SYS72, §§1.3.3–1.3.6]; profiles may add checks |
| Reading an uninitialized scalar | **Machine-state dependent** | Its initial bits come from the machine memory state [SYS72, §1.3.0.3] |
| Recursive closed calls, nested reentrancy | **UNRESOLVED** | Global formals and missing call-stack specification |
| Nonterminating open-procedure expansion | **UNRESOLVED / unsupported** | No source-level recursion bound provided |
| Control reaches `конец*` without `стоп` | **UNSPECIFIED** | [KR72, p. 22] |
| Source alphabet / encoding / name significance | **PROFILE-DEFINED** | [SYS72, §§1.1–1.2] defines the requirement for concrete representations |
| I/O, machine commands, linker layout, debugger | **PROFILE / LIBRARY** | [SYS72, §§1.6.9, 2.10]; concrete technical facilities |
| Shift amount is an object, e.g. `A←K` | **ALLOWED** | [SYS72, §1.4.1]; count must be within profile-defined `R` |
| Named pattern/range code as primary | **ALLOWED** | [SYS72, §§1.3.7, 1.4.1, 1.6.1.5.3]; its value is the lower endpoint |
| Closed-procedure parameter assignments | **LEFT-TO-RIGHT** | [SYS72, §1.6.5.3]; formal order specified |

## 9.4 Resource limits

A reference implementation MUST publish its machine word size, arithmetic safe range, maximum source identifier length and significance policy, available memory, address space, maximum word/list widths, standard-library catalog and machine-command handling. A historical M-220 profile uses 45-bit cells and the documented 36-bit arithmetic constraint; a BESM-6 profile uses 48-bit cells with a 40-bit arithmetic constraint. **No portable minimum heap size or maximum list length is guaranteed** by the common-language text [KR72, pp. 8–9, 13–16, 40–44].

## 9.5 Conformance strategy for a modern translator

The recommended implementation stages are: (1) tokenize source using the selected alphabet and significant-prefix rules; (2) recognize objects, declarations, names, and the original grammar; (3) perform **the reduction process of [SYS72, §1.7.3]** (open-procedure substitution, declaration removal, library closed-procedure insertion) and validate the reduced program; (4) lower to an explicit untyped, addressable memory model; (5) complete profile-defined numerical, packing, and machine-command semantics; and (6) test against historical programs. A modern generous-resource superset profile can support canonical facilities without inheriting any particular historical machine's resource limitations.

---

# Appendix A. Collected EBNF (normative within the documented subset)

This is a **normalized, implementer-oriented transcription** of the canonical syntax from [SYS72, §1, pp. 9–34], not a replacement for the original Backus-style productions. It retains the v0.3 Appendix A structure while correcting what the formal monograph settles. The grammar is **context-sensitive** at the name-resolution, formal-placeholder, code-range, declaration-order and reduction stages (§§2–7); `profileCommandBody` is deliberately not defined by the canonical language.

```ebnf
program           = "начало", statementList, "конец", "*" ;
statementList     = statement, { ";", statement } ;
statement         = [ (programName | formalName), ":" ],
                    [ statementBody ] ;
statementBody     = declaration | assignment | transfer | conditional
                  | stop | closedCall | openCall | machineCommand
                  | formalName ;

assignment        = (variableReference | formalName), ":=", expression ;
transfer          = "на", (programName | formalName) ;
conditional       = relation, "?", "да", (programName | formalName) ;
stop              = "стоп" ;
relation          = primary, comparisonOp, primary
                  | primary, membershipOp, (codeName | formalName) ;
comparisonOp      = "<" | "≤" | ">" | "≥" | "=" | "≠" ;
membershipOp      = "∈" | "∉" ;

expression        = primary
                  | "↑", object
                  | primary, arithmeticOp, primary
                  | primary, bitwiseOp, primary
                  | primary, shiftOp, shiftAmount ;
primary           = object | formalName ;
object            = decimalNumber | valueName, [ subscripts ]
                  | codeName | programName ;
(* Name classification determines which forms are constants,
   variables or labels. programName alone is an object only
   when it names a label, not an arbitrary procedure. *)
subscripts        = "[", index, [ ",", index ], "]" ;
index             = simpleIndex, [ ("+" | "−"), simpleIndex ] ;
simpleIndex       = decimalNumber | valueName | formalName ;
shiftAmount       = object | formalName ;
arithmeticOp      = "+" | "−" | "×" | "/" ;
bitwiseOp         = "&" | "∨" | "⊕" ;
shiftOp           = "←" | "→" ;
variableReference = valueName, [ subscripts ] | programName ;
(* A programName in variableReference must denote a label. *)

declaration       = constantDeclaration | codeDeclaration
                  | wordDeclaration | listDeclaration
                  | wordListDeclaration | closedProcedure
                  | openProcedure | groupedDeclaration ;
constantDeclaration = "константа", describedName, "=", constantBits ;
constantBits      = binaryBitString | quotedOctal ;
codeDeclaration   = "код", (codeName | formalName), "=", codePattern,
                    [ ":", codePattern ] ;
wordDeclaration   = "слово", describedName, "[", fieldWidth,
                    { ":", fieldWidth }, "]" ;
listDeclaration   = "список", describedName, "[", listLength, "×",
                    fieldWidth, "]" ;
wordListDeclaration = "список", "слов", describedName, "[",
                    listLength, "×", fieldWidth,
                    { ":", fieldWidth }, "]" ;
(* Vectors of words occur in the canonical grammar, though
   particular historical concrete systems omitted them. *)
listLength        = decimalNumber | valueName | formalName ;
fieldWidth        = positiveDecimal | formalName ;
describedName     = valueName | formalName ;
groupedDeclaration = groupedDescriber, declarationTail,
                    { ",", declarationTail } ;
(* The canon defines comma-separated repeated declarations.
   Russian grammatical variants are covered by §3.3. *)

closedProcedure   = "замкнутая", "процедура", (programName | formalName),
                    [ "(", formalList, ")" ], ";",
                    [ legend ], "начало", statementList, "конец" ;
openProcedure     = "открытая", "процедура", (programName | formalName),
                    [ "(", formalList, ")" ], ";",
                    [ legend ], "начало", statementList, "конец" ;
formalList        = formalName, { ",", formalName } ;
formalName        = valueName ;
closedCall        = programName, [ "(", primary,
                    { ",", primary }, ")" ] ;
openCall          = programName, [ "(", openActual,
                    { ",", openActual }, ")" ] ;
openActual        = expression | statementList ;
legend            = (* allowed legend symbols, excluding the body-opening
                         'начало' token; SYS72 §1.6.1.6 *) ;

machineCommand    = "(", profileCommandBody, ")" ;
(* Neither syntax nor semantics of command bodies are canonical. *)

valueName         = letter, { letter | digit } ;
programName       = (letter | digit), { letter | digit } ;
(* Context: a program name contains a letter within its
   significant prefix; labels and procedures share this class. *)
codeName          = "'", profileAllowedCodeCharacter,
                    { profileAllowedCodeCharacter }, "'" ;
decimalNumber     = digit, { digit } ;
positiveDecimal   = decimalNumber ; (* positive in a field-width context *)
quotedOctal       = "'", octDigit, { octDigit | permittedSpace }, "'" ;
binaryBitString   = bit, { bit | permittedSpace } ;
codePattern       = (bit | "*"), { bit | "*" | permittedSpace } ;
bit               = "0" | "1" ;
octDigit          = "0" | "1" | "2" | "3" | "4" | "5" | "6" | "7" ;
digit             = octDigit | "8" | "9" ;
letter            = (* profile-defined source alphabet *) ;
```

**Parsing and semantic constraints not expressed fully in this EBNF:**

1. `object` is the canonical union of constants, variables, and codes. A range/pattern code has **a value** and can be used as a primary, while membership uses its admissible-value set.
2. The significant prefixes of value/program names and code names are profile-defined; a bare identifier's category is resolved from declarations and the implicit-scalar rule.
3. `formalName` is recognized **only within the defining open procedure** when its spelling matches a formal parameter; replacing such placeholders is part of reduction. A closed procedure's formals denote global **simple variables** (including labels and vector headers where permitted), not source placeholders.
4. A closed/open call and its declaration must **both include parentheses with the same number of arguments**, or both omit them. Empty `()` is not a third zero-parameter form in the formal grammar.
5. The open actual is an *expression* or a *sequence of operators*; literal free-form fragments not derivable from those categories are not guaranteed accepted.
6. Declared names, bit widths, list lengths, and other grammatically permitted positions may use formal placeholders inside an open-procedure description; these resolve before validation of the reduced program. The EBNF models the common cases, not every contextual substitution production of [SYS72].
7. The canonical language includes an **empty operator**. A `statementList` contains at least one `statement`, but that statement can be empty. A semicolon can therefore separate an explicit empty statement from another statement.
8. Letter shapes, physical line-break handling, field placement, raw machine-command bodies and encoded spelling variants are profile or source-medium matters; neither the modern Unicode rendering nor the English keyword table defines a historical punched-card input alphabet.
9. Open procedures are not executed as statements: the entire input undergoes the **reduction** algorithm before instruction-image translation [SYS72, §1.7.3.1].

# Appendix B. Optional operational semantics sketch (informative)

Let machine state be `⟨pc, M, H, A, C⟩`, where `pc` is the current operator/instruction location, `M` is mutable machine memory, `H` maps list headers to base addresses and layouts, `A` is the set of allocated list-cell regions, and `C` is an **implementation-defined** call/return mechanism. Let `eval(e,M,H)` compute an expression value using §6, and `next(pc)` denote the following operator.

- **Assignment:** `⟨pc,M,H,A,C⟩ → ⟨next(pc),store(M,lval,v),H',A,C⟩`, with `v=eval(rhs,M,H)`, where `H'` changes if the destination is a list header.
- **Goto:** `⟨pc,...,C⟩ → ⟨target(label),...,C⟩`.
- **Conditional:** `pc' = target(label)` if `truth(relation,M,H)`, else `next(pc)`.
- **Stop:** no successor state.
- **List declaration:** evaluate its length, allocate the required whole machine words, update the list header to the base address, and advance `pc`; on allocation failure invoke the chosen profile's failure handling.
- **Closed call:** evaluate and assign actuals to their corresponding global formals **in textual order**, enter the unique procedure body, and return through its designated return location. `C` is **not** a promise of an activation-record stack [SYS72, §1.6.5.3].
- **Open call:** no runtime transition; perform **reduction**: expand the body with formal-to-actual source substitution, remove open declarations, and insert needed library closed-procedure declarations before machine translation [SYS72, §1.7.3.1].

**Profile-completion obligations** include arithmetic outside the representable domain, machine commands, raw address layouts, recursion, input/output, and other cases in §9.3. A modern virtual execution profile may fill these gaps without imposing its choices on the historical canonical language.

# Appendix C. Rationale and implementation notes (non-normative)

**Why a modern edition?** [SYS72] is now available in a corrected user-supplied 1972 scan. We retain the structure of the earlier reconstruction (v0.3) but use its **formal canonical grammar and semantics** as primary authority. [KR72] remains valuable for explanatory examples, and [PR74] for bilingual terminology and experience. This document is an implementer-oriented restatement, **not** a verbatim official historical standard.

**Why globals?** The authors explicitly contrast EPSILON with ALGOL 60 and note the absence of lexical block structure and variable localization [KR72, p. 4; PR74, pp. 420–421]. Closed procedures therefore use global formals and value-only actuals. Default lexical scope or hygienic macro renaming would change the language, however desirable as extensions.

**Why a separate macro pass?** Open procedures can substitute complete operator sequences, including further open-procedure calls; the final code has to be a valid ordinary program [KR72, pp. 32–33]. A practical modern pipeline is **tokenize/parse → apply the staged reduction in [SYS72, §1.7.3.1] → validate the reduced program → lower/execute**, retaining source maps back through substitutions. Balanced token-tree substitution is safer than regex replacement; automatic alpha-renaming MUST remain off in historical mode.

**Why preserve a generous canonical superset?** A modern virtual implementation can support all canonical facilities—including open procedures and vectors of words—without copying historical translator omissions. It should still distinguish these facilities from **new** signed, floating-point, or dynamic-memory extensions. A compiler must not accidentally accept nested arithmetic or modern loops as historical syntax.

**Priority verification cases for a source-derived test suite:**

| Test | Expected rule | Printed page |
|:--|:--|:--|
| `012` as a primary | Decimal 12, not octal 10 | 7 |
| `константа a=10 011` | Binary-bit definition | 9 |
| `код 'set'=10**` | Set of four encodings **and** scalar-like value `1000` | SYS72 25–26 |
| `слово A[3:6:13:20]` | Four fields; physical packing defined by profile | KR72 12; SYS72 37–38 |
| `список A[8×7]` | Eight 7-bit elements, profile-defined packing | SYS72 14–15, 37–39 |
| `↑A` versus `↑A[1]` | Header location versus first data-cell location | KR72 17; SYS72 18–19 |
| `A:=B+C×D` | Disallowed nested binary expression | KR72 16; SYS72 18 |
| `A[4]:=6` into a two-bit field | High discarded bit is 1; undefined canonically | KR72 20; SYS72 29 |
| `i<10? да М1` | Branch when relation is true | 21 |
| Execute same list declaration twice | Allocate fresh region | 41 |
| Closed procedure `Σ(10)` | Value assigned to global formal in parameter order | KR72 26–29; SYS72 31 |
| Closed formal is list header on M-220 | Invalid in strict M-220 profile | 30 |
| Open procedure expanded twice using same internal label | Duplicate-label error unless label passed as formal | 32–35 |
| Call standard procedure without pasted definition | Resolve from library catalog | 35–36 |
| `Ь...` / `Ъ...` name prefixes | Internal standard-library identifiers / conventional outputs | 36 |
| `конец*` reached without `стоп` | No automatic stop guaranteed | KR72 7, 22; SYS72 33 |
| `A←K` | Variable shift amount is canonical syntax | SYS72 18–20 |
| `↑'range'` | Address of a named code object | SYS72 12–13, 18–19 |

**Remaining archival priorities:** (1) original translator media and source for missing standard procedures; (2) historically published compiler listings preserved as a separate source corpus; (3) concrete-machine instruction images where needed for emulator compatibility; (4) the 1965–66 SIGMA drafts as historical background **only**.

**Historical reading list:** [SYS72] (**primary canonical language definition**); [KR72] (tutorial, source examples); [TB70] (historical BESM-6 translator/Катунь information); [PR74] (author-written English description and Epsilon example listings); Igor Pottosin, “Эпсилон-история,” <https://www.iis.nsk.su/memories/pottosin_eps>; A. F. Rar, “История ЭПСИЛОН,” <https://www.iis.nsk.su/memories/rar_eps> (retrospective context, not substitutes for formal specification).


**Full bibliographic source details:** [KR72] В. Л. Катков, А. Ф. Рар. *Программирование на языке ЭПСИЛОН*. Новосибирск: Наука, 1972, 62 printed pp. (user-provided complete scan, PDF also contains unnumbered pages); [TB70] *Тезисы докладов симпозиума по вопросам обработки символьной информации*, Тбилиси, 3–5 ноября 1970, papers on printed pp. 11–13 (user-provided scan); [SYS72] *ЭПСИЛОН — система автоматизации программирования задач символьной обработки*, отв. ред. А. П. Ершов, Новосибирск: Наука, 1972, corrected user-provided searchable scan, **140 PDF pages** (canonical formal description on printed pp. 7–34; modern editorial errata supplied separately at the end of the PDF are not primary evidence).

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
2. Translate Epsilon `оператор` as **statement** and `операция` as **operation/operator** wherever the respective concepts are involved. [SYS72, p. 4] explicitly explains that `список` is a packed vector rather than a linked-list structure.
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
| Set membership | `∈`, `∉` (historical typeset shapes vary) | Language operators, not prose words; the normalized symbols used here do not assert an electronic encoding for 1972 input. |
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

A proposed mode named `english-1973` could accept the English forms in §E.2 while a `russian-1972` mode accepts the Russian forms. Mixing forms, English `proc` abbreviation, plural inflection, source case/spacing normalization and final program terminators would each require explicit mode rules and tests; the table alone must not grant acceptance. Appendix A uses Russian canonical keywords and is now corrected against [SYS72]; English forms remain an informative crosswalk rather than an independent grammar.

**Future checks before promoting this concordance to normative lexer rules:** examine surviving input decks for English Epsilon; resolve any editorial English spellings or abbreviations; compare precise Russian token classes with the formal canonical grammar now available in [SYS72, §§1.1–1.2]; add aligned examples to the parser corpus.

**Sources for Appendices D and E.** [KR72] V. L. Katkov, A. F. Rar, *Программирование на языке ЭПСИЛОН* (Novosibirsk, 1972), printed pp. 3–36, 40–42. [PR74] I. V. Pottosin, A. F. Rar, “Application of the Machine-Oriented Language EPSILON to Software Development,” in *Machine Oriented Higher Level Languages*, North-Holland, 1974, pp. 417–434 (paper delivered at the 1973 Trondheim meeting). Consult the corrected user-provided PDF and the scanned page images for ambiguous glyphs. Its separately added editorial errata page is **not** an authorial source and does not establish new language forms.

---

### Change log

- **0.4 archival addenda (2026-11-27):** Added informative Appendix F (original Backus grammar and original metalinguistic-variable index, from [SYS72]) and Appendix G (separate historical debugger language). No canonical core rule changed; version remains 0.4.

- **0.4 (2026-11-27):** Rebased the *authority* (not the document structure) on the recovered formal monograph [SYS72, canonical §1, pp. 7–34]. Corrected variable shift counts, `↑` over all objects, **expression values of range/pattern codes**, ordered closed-procedure parameter assignments, width-safe subfield assignment, profile-defined word packing, formal reduction of open/library procedures, legend placement, abstract storage fields, index/undefined-behavior rules, and compiler library service evidence. Updated normalized EBNF, source references and machine-context table; retained informative Russian–English appendices. No unrelated example-language material or modern extensions have been inserted into the historical core.

- **0.3 (2026-11-21):** Defined `PROFILE-DEFINED` terminology (§0); an informative historical memory-layout note (§2.6); clarified the operation-dependent interpretation of untyped values (§§1, 2.2); treated lists of words as an optional core facility (§§4.5, 6.5, 7.3, Appendix A); clarified that code declarations do not set external encodings (§4.3); and recorded historical standard-library `input`/`output` evidence without making these intrinsic operations (§8). **No change** to procedure semantics or to the language's grammar beyond the availability annotation for lists of words.
- **0.2 (2026-11-20):** Added informative Appendices D (Russian–English Epsilon vocabulary) and E (source-keyword equivalences); added [PR74] as the source for these appendices and inserted cross-references. **No changes to the normative syntax, EBNF or execution semantics.**
- **0.1 (2026-11-10):** Initial reconstructed specification grounded primarily in [KR72], with [TB70] context.


---

# Appendix F. Original 1972 canonical grammar (informative source transcription)

This appendix reproduces the **original Backus-form syntax productions** from [SYS72, Chapter 1, printed pp. 9–33], organized by the authors' section numbers. It is a **historical transcription**, not a replacement for the normalized implementer grammar in Appendix A. The original canonical definition is in Russian; the authors' own semantics remain in §§1.0–1.7 of [SYS72].

**Transcription policy:** the wording, mathematical glyphs, apparent typos, and source-line wraps are retained from the user-verified searchable text layer. This is *not* a fresh exhaustive visual proofread of 32 subsections. Hyphens at line ends generally represent original book line-wraps, not new Epsilon operators; do not feed these fenced blocks directly to a parser. Read the corresponding scanned printed page before resolving an ambiguous glyph. We deliberately do not silently repair oddities such as the printed `::=`/`:=` in §1.6.2.1 or `=` in §1.6.1.5.1. The authoritative artifact remains the page image. The digital copy's final editorial errata pages are **not** silently incorporated here.

The authors' complete alphabetical index of metalinguistic variables, printed pp. 125–127, follows the productions. The canonical grammar deliberately leaves some terminals (e.g., source letters, additional symbols, machine command bodies) to concrete language representations.

## F.1 Syntax sections in original printed order

### F.1.1 — [SYS72] §1.1.1, printed p. 9

```text
⟨символ⟩::=⟨основной символ⟩|‘|’|⟨дополнительный символ⟩
⟨основной символ⟩::=⟨буква⟩|⟨цифра⟩|⟨ограничитель⟩
⟨цифра⟩::=⟨восьмеричная цифра⟩|8|9
⟨восьмеричная цифра⟩::=0|1|2|3|4|5|6|7
⟨ограничитель⟩::=⟨операция⟩|⟨разделитель⟩|⟨скобка⟩|⟨опи-
сатель⟩
    ⟨операция⟩::=⟨арифметическая операция⟩|⟨поразрядная
     операция⟩|⟨операция принадлежности⟩|⟨операция сравне-
     ния⟩|⟨операция сдвига⟩|⟨операция извлечения адреса⟩
⟨арифметическая операция⟩::=+|—|×|/
⟨поразрядная операция⟩::=&|∨|⊕
⟨операция принадлежности⟩::=ε|ε̄
⟨операция сравнения⟩::=<|≤|>|≥|≠|=
⟨операция сдвига⟩::=→|←
⟨операция извлечения адреса⟩::=↑
⟨разделитель⟩::=,|:|;|:=|␣|?|на|да|стоп
⟨скобка⟩::=(|)|[|]|начало|конец
⟨описатель⟩::=слово|список|константа|код|
      процедура  | открытая | замкнутая
```

### F.1.2 — [SYS72] §1.2.1.1, printed p. 10

```text
⟨имя⟩::=⟨имя величины⟩|⟨программное имя⟩|⟨имя кода⟩|⟨фор-
мальное имя⟩
⟨имя величины⟩::=⟨последовательность символов имени величи-
ны⟩
⟨программное имя⟩::=⟨последовательность символов программ-
ного имени⟩
⟨имя кода⟩::=‘⟨последовательность символов имени кода⟩’
⟨последовательность символов имени величины⟩::=⟨буква⟩|⟨по-
     следовательность символов имени величины⟩⟨буква или
цифра⟩
     ⟨буква или цифра⟩::=⟨буква⟩|⟨цифра⟩
⟨последовательность символов программного имени⟩::=⟨после-
    довательность символов имени величины⟩|⟨цифра⟩|⟨по-
     следовательность символов программного имени⟩
⟨последовательность символов имени кода⟩::=⟨основной сим-
    вол⟩|⟨дополнительный символ⟩|⟨последовательность сим-
    волов имени кода⟩⟨основной символ⟩|⟨последователь-
     ность имени кода⟩⟨дополнительный символ⟩
⟨формальное имя⟩::=⟨последовательность символов имени вели-
     чины⟩
```

### F.1.3 — [SYS72] §1.2.2.1, printed p. 12

```text
⟨число⟩::=⟨последовательность цифр⟩
⟨последовательность цифр⟩::=⟨цифра⟩|⟨последовательность
     цифр⟩⟨цифра⟩
⟨восьмеричное число⟩::=⟨последовательность восьмеричных
     цифр⟩
⟨последовательность восьмеричных цифр⟩::=⟨восьмеричная циф-
     ра⟩|⟨последовательность восьмеричных цифр⟩⟨восьмерич-
    ная цифра⟩
```

### F.1.4 — [SYS72] §1.3.0.1, printed p. 12

```text
⟨объект⟩::=⟨константа⟩|⟨переменная⟩|⟨код⟩
⟨переменная⟩::=⟨простая переменная⟩|⟨переменная с индексом⟩
⟨простая переменная⟩::=⟨скаляр⟩|⟨заголовок списка⟩|⟨заголо-
     вок списка слов⟩|⟨слово⟩|⟨метка⟩
⟨переменная с индексом⟩::=⟨элемент списка⟩|⟨элемент списка
     слов⟩|⟨слог⟩
```

### F.1.5 — [SYS72] §1.3.1.1, printed p. 13

```text
⟨константа⟩::=⟨числовая константа⟩|⟨программная константа⟩
⟨числовая константа⟩::=⟨число⟩
⟨программная константа⟩::=⟨имя программной константы⟩
⟨имя программной константы⟩::=⟨имя величины⟩
```

### F.1.6 — [SYS72] §1.3.2.1, printed p. 14

```text
⟨скаляр⟩::=⟨имя скаляра⟩
⟨имя скаляра⟩::=⟨имя величины⟩
```

### F.1.7 — [SYS72] §1.3.3.1, printed p. 14

```text
⟨заголовок списка⟩::=⟨имя списка⟩
⟨имя списка⟩::=⟨имя величины⟩
⟨элемент списка⟩::=⟨имя списка⟩[⟨индекс⟩]|⟨формальное имя⟩
      [⟨индекс⟩]
⟨индекс⟩::=⟨простой индекс⟩|⟨простой индекс⟩+⟨простой ин-
     декс⟩|⟨простой индекс⟩—⟨простой индекс⟩
⟨простой индекс⟩::=⟨константа⟩|⟨скаляр⟩|⟨формальное имя⟩
```

### F.1.8 — [SYS72] §1.3.4.1, printed p. 15

```text
⟨заголовок списка слов⟩::=⟨имя списка слов⟩
⟨имя списка слов⟩::=⟨имя величины⟩
⟨элемент списка слов⟩::=⟨имя списка слов⟩[⟨индекс⟩]|⟨формаль-
     ное имя⟩[⟨индекс⟩]
```

### F.1.9 — [SYS72] §1.3.5.1, printed p. 16

```text
⟨слово⟩::=⟨имя слова⟩
⟨имя слова⟩::=⟨имя величины⟩
```

### F.1.10 — [SYS72] §1.3.6.1, printed p. 16

```text
⟨слог⟩:=⟨имя слова⟩[⟨индекс⟩]|⟨имя списка слов⟩
[⟨индекс⟩, ⟨индекс⟩]|⟨формальное имя⟩[⟨индекс⟩]|⟨формаль-
ное имя⟩[⟨индекс⟩, ⟨индекс⟩]
[⟨индекс⟩, ⟨индекс⟩]
```

### F.1.11 — [SYS72] §1.3.7.1, printed p. 17

```text
⟨код⟩::=⟨имя кода⟩
```

### F.1.12 — [SYS72] §1.3.8.1, printed p. 18

```text
⟨метка⟩::=⟨программное имя⟩
```

### F.1.13 — [SYS72] §1.4.1, printed p. 18

```text
⟨выражение⟩::=⟨первичное выражение⟩|⟨операция извлечения
    адреса⟩⟨объект⟩|⟨первичное выражение⟩⟨арифметическая
     операция⟩⟨первичное выражение⟩|⟨первичное выражение⟩
    ⟨поразрядная операция⟩⟨первичное выражение⟩|⟨первич-
    ное выражение⟩⟨операция сдвига⟩⟨величина сдвига⟩
⟨первичное выражение⟩::=⟨объект⟩|⟨формальное имя⟩
⟨величина сдвига⟩::=⟨объект⟩|⟨формальное имя⟩
```

### F.1.14 — [SYS72] §1.5.1, printed p. 20

```text
⟨отношение⟩::=⟨первичное выражение⟩⟨операция сравнения⟩
     ⟨первичное выражение⟩|⟨первичное выражение⟩⟨операция
    принадлежности⟩⟨код⟩|⟨первичное выражение⟩⟨операция
    принадлежности⟩⟨формальное имя⟩
```

### F.1.15 — [SYS72] §1.6.0.1, printed p. 20–21

```text
⟨оператор⟩::=⟨непомеченный оператор⟩|⟨помеченный оператор⟩


⟨помеченный оператор⟩::=⟨метящая часть⟩⟨непомеченный опе-
     ратор⟩
⟨метящая часть⟩::=⟨программное имя⟩:|⟨формальное имя⟩:
⟨непомеченный оператор⟩::=⟨описание⟩|⟨оператор присваива-
    ния⟩|⟨оператор перехода⟩|⟨условный оператор⟩|⟨опера-
    тор замкнутой процедуры⟩|⟨оператор открытой процеду-
    ры⟩|⟨пустой оператор⟩|⟨оператор останова⟩|⟨команда⟩|
    ⟨формальное имя⟩
```

### F.1.16 — [SYS72] §1.6.1.0.1, printed p. 21

```text
⟨описание⟩::=⟨описание списков⟩|⟨описание списков слов⟩|⟨опи-
    сание слов⟩|⟨описание программных констант⟩|⟨описа-
    ние кодов⟩|⟨описание замкнутой процедуры⟩|⟨описание
     открытой процедуры⟩
```

### F.1.17 — [SYS72] §1.6.1.1.1, printed p. 22

```text
⟨описание списков⟩::=список ⟨описываемые списки⟩
⟨описываемые списки⟩::=⟨описываемый список⟩|⟨описываемые
      списки⟩, ⟨описываемый список⟩
⟨описываемый список⟩::=⟨имя величины⟩ [⟨длина⟩×⟨разряд-
     ность⟩]|⟨формальное имя⟩[⟨длина⟩×⟨разрядность⟩]
 ⟨длина⟩::=⟨константа⟩|⟨скаляр⟩|⟨формальное имя⟩
⟨разрядность⟩::=⟨число⟩|⟨формальное имя⟩
```

### F.1.18 — [SYS72] §1.6.1.2.1, printed p. 23

```text
⟨описание списков слов⟩::= список слов ⟨описываемые списки
     слов⟩
⟨описываемые списки слов⟩::=⟨описываемый список слов⟩|⟨опи-
    сываемые списки слов⟩, ⟨описываемый список слов⟩
⟨описываемый список слов⟩::=⟨имя величины⟩[⟨длина⟩×⟨спи-
   сок разрядности⟩]|⟨формальное имя⟩[⟨длина⟩×⟨список
     разрядности⟩]
⟨список разрядности⟩::=⟨разрядность⟩|⟨список разрядности⟩:
     ⟨разрядность⟩
```

### F.1.19 — [SYS72] §1.6.1.3.1, printed p. 24

```text
⟨описание слов⟩::=слово ⟨описываемые слова⟩
⟨описываемые слова⟩::=⟨описываемое слово⟩|⟨описываемые
      слова⟩, ⟨описываемое слово⟩
⟨описываемое слово⟩::=⟨имя величины⟩[⟨список разрядности⟩]|
     ⟨формальное имя⟩[⟨список разрядности⟩]
```

### F.1.20 — [SYS72] §1.6.1.4.1, printed p. 24

```text
⟨описание программных констант⟩::=константа ⟨описываемые
     константы⟩
⟨описываемые константы⟩::=⟨описываемая константа⟩|⟨опи-
    сываемые константы⟩, ⟨описываемая константа⟩
⟨описываемая константа⟩::=⟨имя величины⟩=⟨определение кон-
     станты⟩|⟨формальное имя⟩=⟨определение константы⟩
⟨определение константы⟩::=⟨последовательность двоичных
     цифр⟩|‘⟨восьмеричное число⟩’
⟨последовательность двоичных цифр⟩::=⟨двоичная цифра⟩|⟨по-
     следовательность двоичных цифр⟩⟨двоичная цифра⟩
⟨двоичная цифра⟩::=0|1
```

### F.1.21 — [SYS72] §1.6.1.5.1, printed p. 25

```text
⟨описание кодов⟩::=код⟨описываемые коды⟩
⟨описываемые коды⟩=⟨описываемый код⟩|⟨описываемые коды⟩,
     ⟨описываемый код⟩
⟨описываемый код⟩::=⟨имя кода⟩=⟨определение кода⟩|⟨фор-
     мальное имя⟩=⟨определение кода⟩
⟨определение кода⟩::=⟨кодировка⟩|⟨диапазон⟩
⟨кодировка⟩::=⟨элемент кодировки⟩|⟨кодировка⟩⟨элемент ко-
  дировки⟩
⟨элемент кодировки⟩::=⟨двоичная цифра⟩|*
⟨диапазон⟩::=⟨кодировка⟩:⟨кодировка⟩
```

### F.1.22 — [SYS72] §1.6.1.6.1, printed p. 27

```text
⟨описание замкнутой процедуры⟩::=⟨заголовок замкнутой
     процедуры⟩; ⟨легенда⟩⟨тело замкнутой процедуры⟩
⟨заголовок замкнутой процедуры⟩::=замкнутая процедура
    ⟨программное имя⟩|замкнутая процедура ⟨программное
    имя⟩ (⟨формальные параметры замкнутой процедуры⟩)|
    замкнутая процедура ⟨формальное имя⟩|замкнутая про-
     цедура ⟨формальное имя⟩ (⟨формальные параметры замк-
     нутой процедуры⟩)
⟨формальные параметры замкнутой процедуры⟩::=⟨формаль-
    ный параметр замкнутой процедуры⟩|⟨формальные пара-
    метры замкнутой процедуры⟩, ⟨формальный параметр замк-
     нутой процедуры⟩
⟨формальный параметр замкнутой процедуры⟩::=⟨простая
     переменная⟩|⟨формальное имя⟩
⟨тело замкнутой процедуры⟩::=начало ⟨последовательность
     операторов⟩ конец
⟨последовательность операторов⟩::=⟨оператор⟩|⟨последователь-
     ность операторов⟩; ⟨оператор⟩
⟨легенда⟩::=⟨пусто⟩|⟨последовательность символов легенды⟩
⟨пусто⟩::=
⟨последовательность символов легенды⟩::=⟨символ легенды⟩|
     ⟨последовательность символов легенды⟩⟨символ легенды⟩
⟨символ легенды⟩::=⟨буква⟩|⟨цифра⟩|⟨операция⟩|⟨описатель⟩|
     ⟨разделитель⟩|(|)|[|]|конец|⟨дополнительный символ⟩|‘|’
```

### F.1.23 — [SYS72] §1.6.1.7.1, printed p. 28

```text
⟨описание открытой процедуры⟩::=⟨заголовок открытой проце-
дуры⟩; ⟨легенда⟩ ⟨тело процедуры⟩
⟨заголовок открытой процедуры⟩::=открытая процедура ⟨про-
    граммное имя⟩|открытая процедура ⟨программное имя⟩
     (⟨формальные параметры открытой процедуры⟩)|открытая
    процедура ⟨формальное имя⟩|открытая процедура ⟨фор-
     мальное имя⟩ (⟨формальные параметры открытой процеду-
     ры⟩)
⟨формальные параметры открытой процедуры⟩::=⟨формальный
    параметр открытой процедуры⟩|⟨формальные параметры
    открытой процедуры⟩, ⟨формальный параметр открытой
     процедуры⟩
⟨формальный параметр открытой процедуры⟩::=⟨формальное
     имя⟩
```

### F.1.24 — [SYS72] §1.6.2.1, printed p. 28–29

```text
⟨оператор присваивания⟩::=⟨левая часть оператора присваи-
    вания⟩::=⟨правая часть оператора присваивания⟩



⟨левая часть оператора присваивания⟩::=⟨переменная⟩|⟨фор-
     мальное имя⟩
⟨правая часть оператора присваивания⟩::=⟨выражение⟩
```

### F.1.25 — [SYS72] §1.6.3.1, printed p. 29

```text
⟨оператор перехода⟩::=на ⟨метка⟩|на ⟨формальное имя⟩
```

### F.1.26 — [SYS72] §1.6.4.1, printed p. 30

```text
⟨условный оператор⟩::=⟨отношение⟩? да ⟨метка⟩|⟨отноше-
     ние⟩? да ⟨формальное имя⟩
```

### F.1.27 — [SYS72] §1.6.5.1, printed p. 30

```text
⟨оператор замкнутой процедуры⟩::=⟨имя замкнутой процеду-
    ры⟩|⟨имя замкнутой процедуры⟩ (⟨фактические параметры
    замкнутой процедуры⟩)|⟨формальное имя⟩|⟨формальное
    имя⟩ (⟨фактические параметры замкнутой процедуры⟩)
⟨имя замкнутой процедуры⟩::=⟨программное имя⟩
⟨фактические параметры замкнутой процедуры⟩::=⟨фактиче-
    ский параметр замкнутой процедуры⟩|⟨фактические пара-
    метры замкнутой процедуры⟩, ⟨фактический параметр
    замкнутой процедуры⟩
⟨фактический параметр замкнутой процедуры⟩::=⟨первичное
     выражение⟩
```

### F.1.28 — [SYS72] §1.6.6.1, printed p. 31

```text
⟨оператор открытой процедуры⟩::=⟨имя открытой процеду-
    ры⟩|⟨имя открытой процедуры⟩ (⟨фактические параметры
    открытой процедуры⟩)|⟨формальное имя⟩|⟨формальное
    имя⟩ (⟨фактические параметры открытой процедуры⟩)
⟨фактические параметры открытой процедуры⟩::=⟨фактический
    параметр открытой процедуры⟩|⟨фактические параметры
    открытой процедуры⟩, ⟨фактический параметр открытой
     процедуры⟩
⟨фактический параметр открытой процедуры⟩::=⟨выражение⟩|
     ⟨последовательность операторов⟩
⟨имя открытой процедуры⟩::=⟨программное имя⟩
```

### F.1.29 — [SYS72] §1.6.7.1, printed p. 32

```text
⟨пустой оператор⟩::=⟨пусто⟩
```

### F.1.30 — [SYS72] §1.6.8.1, printed p. 32

```text
⟨оператор останова⟩::=стоп
```

### F.1.31 — [SYS72] §1.6.9.1, printed p. 32

```text
⟨команда⟩::=(⟨тело команды⟩)*


    * Дальнейший синтаксис команды на эталонном уровне не определяется.
```

### F.1.32 — [SYS72] §1.7.1, printed p. 33

```text
⟨программа⟩::=начало ⟨последовательность операторов⟩
       конец*
```

## F.2 Original index of metalinguistic variables

[SYS72, §6.5, printed pp. 125–127] gives an alphabetical index of all nonterminal names and the defining production section. The text below retains the source's ordering and references (and may retain OCR line-wrap or orthographic anomalies). It should be used to audit completeness, not to substitute for the original book's layout.

```text
    6. 5. СПИСОК МЕТАЛИНГВИСТИЧЕСКИХ ПЕРЕМЕННЫХ

   Ниже приводится алфавитный список всех тех металингвистических пе-
ременных (синтаксических понятий) языка ЭПСИЛОН, для которых даются
определения в правилах главы 1. Угловые скобки, в которых заключены ме-
талингвистические переменные, при этом опущены.

Арифметическая операция                               1.1.1.
 Буква или цифра                                      1.2.1.1.
Величина сдвига                                       1.4.1.
Восьмеричная цифра                                      1.1.1.
Восьмеричное число                                    1.2.2.1.
Выражение                                             1.4.1.
Двоичная цифра                                        1.6.1.4.1.
Диапазон                                              1.6.1.5.1.
Длина                                                 1.6.1.1.1.
Заголовок замкнутой процедуры 1.6.1.6.1.
Заголовок открытой процедуры 1.6.1.7.1.
Заголовок списка                                      1.3.3.1.
Заголовок списка слов                                 1.3.4.1.
Имя                                                   1.2.1.1.
Имя величины                                          1.2.1.1.
Имя замкнутой процедуры 1.6.5.1.
Имя кода                 1.2.1.1.
Имя открытой процедуры 1.6.6.1.
Имя программной константы 1.3.1.1.
Имя скаляра              1.3.2.1.
Имя слова                                             1.3.5.1.
Имя списка                                            1.3.3.1.
Имя списка слов                                       1.3.4.1.
Индекс                                                1.3.3.1.
Код                                                   1.3.7.1.
Кодировка                                             1.6.1.5.1.
Команда                                               1.6.9.1.
Константа                                             1.3.1.1.
Левая часть оператора присваивания 1.6.2.1.
Легенда                                               1.6.1.6.1.
Метка                                                 1.3.8.1.
Метящая часть                                         1.6.0.1.
Непомеченный оператор                                 1.6.0.1.
Объект                                                1.3.0.1.
Ограничитель                                          1.1.1.
Оператор                                              1.6.0.1.
Оператор замкнутой процедуры                          1.6.5.1.
Оператор останова                                     1.6.8.1.



                                  125

Оператор открытой процедуры                      1.6.6.1.
Оператор перехода                                1.6.3.1.
Оператор присваивания                            1.6.2.1.
Операция                                         1.1.1.
Операция извлечения адреса                       1.1.1.
Операция принадлежности 1.1.1.
Операция сдвига         1.1.1.
Операция сравнения 1.1.1.
Описание                                          1.6.1.0.1.
Описание замкнутой процедуры 1.6.1.6.1.
Описание кодов                                    1.6.1.5.1.
Описание открытой процедуры                       1.6.1.7.1.
Описание программных констант                     1.6.1.4.1.
Описание слов                                    1.6.1.3.1.
Описание списков                                 1.6.1.1.1.
Описание списков слов                            1.6.1.2.1.
Описатель                                        1.1.1.
Описываемая константа                            1.6.1.4.1.
Описываемое слово                                1.6.1.3.1.
Описываемые коды                                 1.6.1.5.1.
Описываемые константы                            1.6.1.4.1.
Описываемые слова                                 1.6.1.3.1.
Описываемые списки                                1.6.1.1.1.
Описываемые списки слов                           1.6.1.2.1.
Описываемый код                                   1.6.1.5.1.
Описываемый список                                1.6.1.1.1.
Описываемый список слов                           1.6.1.2.1.
Определение кода                                  1.6.1.5.1.
Определение константы                             1.6.1.4.1.
Основной символ                                   1.1.1.
Отношение                                         1.5.1.
Первичное выражение                               1.4.1.
Переменная                                        1.3.0.1.
Переменная с индексом                             1.3.0.1.
Помеченный оператор                               1.6.0.1.
Поразрядная операция                              1.1.1.
Последовательность восьмиричных цифр 1.2.2.1.
Последовательность двоичных цифр 1.6.1.4.1.
Последовательность операторов 1.6.1.6.1.
Последовательность символов имени величины 1.2.1.1
Последовательность символов имени кода            1.2.1.1.
Последовательность символов легенды               1.6.1.6.1.
Последовательность символов программного имени 1.2.1.1.
Последовательность цифр                        1.2.2.1.


                               126

Правая часть оператора присваивания 1.6.2.1.
Программа                           1.7.1.
Программная константа                       1.3.1.1.
Программное имя                             1.2.1.1.
Простая переменная                          1.3.0.1.
Простой индекс                              1.3.3.1.
Пусто                                       1.6.1.6.1.
Пустой оператор                             1.6.7.1.
Разделитель                                 1.1.1.
Разрядность                                 1.6.1.1.1.
Символ                                         1.1.1.
Символ легенды                              1.6.1.6.1.
Скаляр                                      1.3.2.1.
Скобка                                      1.1.1.
Слово                                       1.3.5.1.
Слог                                        1.3.6.1.
Список разрядности                          1.6.1.2.1.
Тело замкнутой процедуры                    1.6.1.6.1.
Условный оператор                           1.6.4.1.
Фактические параметры замкнутой процедуры   1.6.5.1.
Фактические параметры открытой процедуры    1.6.6.1.
Фактический параметр замкнутой процедуры    1.6.5.1.
Фактический параметр открытой процедуры     1.6.6.1.
Формальное имя                              1.2.1.1.
Формальные параметры замкнутой процедуры    1.6.1.6.1.
Формальные параметры открытой процедуры     1.6.1.7.1.
Формальный параметр замкнутой процедуры     1.6.1.6.1.
Формальный параметр открытой процедуры      1.6.1.7.1.
Цифра                                       1.1.1.
Число                                       1.2.2.1.
Числовая константа                          1.3.1.1.
Элемент кодировки                           1.6.1.5.1.
Элемент списка                              1.3.3.1.
Элемент списка слов                         1.3.4.1.
```

## F.3 Relationship to Appendix A

Appendix A remains the specification's **normalized implementation grammar**; Appendix F records the historical printed forms and section provenance. Differences must be reviewed against the original facsimile and the semantic text of [SYS72], not resolved by automatically preferring one notation. This appendix introduces no new language constructs or conformance obligations.

---

# Appendix G. The historical EPSILON debugger language (informative tooling appendix)

**Source:** [SYS72, Chapter 3, printed pp. 55–57]. This is the **separate command language of the historical source-level debugger**, *not* an extension of canonical EPSILON's program grammar. The source explicitly describes the debugger of **EPSILON-M and EPSILON-B**; it states that EPSILON-Minsk used a somewhat different debugger language (p. 55). Its constructs should not be accepted as ordinary EPSILON statements merely because they are documented in this appendix.

## G.1 Purpose and notation

The debugger operates in terms of the EPSILON source program. It provides four operations: source-text substitution, printing labels before the corresponding statements run, printing values in decimal after assignment, and printing contents in octal after assignment. The four categories are enumerated on printed p. 55. The grammar below preserves the original Russian keywords, Backus-style nonterminals and source-page references; line breaks in the scan are typographical.

## G.2 Replacement — `заменить` (printed pp. 55–56)

```text
⟨оператор замены⟩::=заменить ⟨заменяемый список⟩ на ⟨список
    заместителей⟩ в ⟨интервал⟩|заменить ⟨заменяемый список⟩
    на ⟨список заместителей⟩
⟨заменяемый список⟩::=⟨элемент заменяемого списка⟩|⟨заме-
    няемый список⟩, ⟨элемент заменяемого списка⟩
⟨элемент заменяемого списка⟩::=⟨имя⟩|⟨число⟩
⟨список заместителей⟩::=⟨элемент списка заместителей⟩|⟨спи-
    сок заместителей⟩, ⟨элемент списка заместителей⟩,
⟨элемент списка заместителей⟩::=⟨имя⟩|⟨число⟩
⟨интервал⟩::=начало, ⟨метка⟩|⟨метка⟩, конец|
    ⟨метка⟩, ⟨метка⟩
```

Examples as printed:

```text
заменить P, 12, k на 218, П2, k1 в M4, выход
заменить N на 24 000
```

**Semantics:** replace corresponding names/numbers positionally throughout the specified interval; lists must have equal length. Without an interval, replacement applies to the entire program text. [SYS72, p. 56]. The source's trailing comma in one BNF alternative is preserved rather than silently corrected.

## G.3 Label tracing — `печатать метки` (printed p. 56)

```text
⟨оператор печати меток⟩::=печатать метки ⟨список меток⟩
⟨список меток⟩::=⟨метка⟩|⟨список меток⟩, ⟨метка⟩
```

Printed example: `печатать метки m15, выход,`

**Semantics:** print the named labels **immediately before** executing their labeled statements. The source example appears to have a trailing comma; it is retained here rather than converted into a new grammar rule.

## G.4 Decimal value tracing — `печатать значения` (printed pp. 56–57)

```text
⟨оператор печати значений⟩::=печатать значения ⟨список вели-
    чин⟩ в ⟨интервал⟩|печатать значения ⟨список величин⟩
⟨список величин⟩::=⟨элемент списка величин⟩|⟨список величин⟩,
    ⟨элемент списка величин⟩
⟨элемент списка величин⟩::=⟨переменная⟩
```

Printed examples:

```text
печатать значения b, c [k], m [6] в M6, z1
печатать значения k, m [3].
```

**Semantics:** print in decimal after an EPSILON **assignment** when its exact left-hand-side variable matches one of the listed variables, within the specified source interval; omission of the interval means the full program. The source explicitly warns that writing a whole word/vector header does **not** trigger a request to print its particular syllable/element, and conversely writing a particular syllable/element does not trigger printing the whole word/header [SYS72, pp. 56–57].

## G.5 Octal content tracing — `печатать содержимое` (printed p. 57)

```text
⟨оператор печати содержимого⟩::=печатать содержимое ⟨список
    переменных⟩ в ⟨интервал⟩|печатать содержимое ⟨список
    переменных⟩
```

Printed examples:

```text
печатать содержимое c [k], k в z10, y4
печатать содержимое N
```

**Semantics:** as for decimal value tracing, except that values are printed in **octal**. The printed grammar uses `⟨список переменных⟩`, while the earlier clause defines `⟨список величин⟩`; the source does not supply a separate formal production for the former term in this chapter. This difference is **retained as published**, not silently unified.

## G.6 Debugger command-unit structure and precedence (printed p. 57)

A debugger command set is prepared as a **separate program** enclosed in the delimiters `начало` and `конец отладки`. Its commands are separated by semicolons and may appear in arbitrary order.

The authors define **replacement before printing**: the printing commands refer to names *after* replacement. When a label identifying a source interval is itself replaced, the replacement instruction's interval uses the **original** label, while the printing instruction uses the **replacement** label. [SYS72, §3.5, p. 57].

This appendix records the historical tooling interface only. It does not require EPSILON compilers to implement a historical debugger, and it changes neither canonical language syntax nor semantics. No debugger executable/source was supplied in the monograph.

