# EPSILON Profiles, Extensions, and Libraries

**Companion design document — Draft 0.1**  
**Date:** 2026-11-11  
**Status:** Proposed modern architecture; not a historical language standard  
**Companion:** [*The EPSILON Programming Language — Reconstructed Reference Specification, Draft 0.1*](EPSILON-Language-Specification-v0.1.md)  
**Primary language authority:** V. L. Katkov and A. F. Rar, *Программирование на языке ЭПСИЛОН* (1972), referred to as **[KR72]** in the companion specification.

---

## 0. Purpose, status, and terminology

This document defines a **layering and compatibility model** for implementing historical EPSILON on a modern computer while allowing explicitly selected additions needed for practical programming, especially Advent of Code. It does **not** change the reconstructed historical core language. It establishes design rules for a future family of portable profiles, extensions, and libraries; the individual feature specifications are still to be written.

The distinction between the **reference language** (*эталонный язык*) and its machine-specific **concrete representations** (*конкретные представления*) comes from [KR72] and is reflected in §§0 and 2 of the companion specification. The terminology **portable profile**, **extension**, **feature set**, and **package manifest** is modern and proposed here, not attributed to the 1972 authors.

The normative/informative convention and the words **MUST**, **MUST NOT**, **ERROR**, **UNDEFINED**, **UNSPECIFIED**, **IMPLEMENTATION-DEFINED**, and **UNRESOLVED** retain their meanings from companion §0. In this document, **MUST** describes a proposed requirement for a conforming implementation of *this architecture*, not a historical assertion. Examples and the initial feature roadmap are **informative** unless explicitly stated otherwise.

**Design objective:** A programmer must be able to tell whether a source file uses (a) documented 1972 EPSILON, (b) a named machine/portable execution profile, (c) a language extension, or (d) an additional library. No modern feature may silently become “historical EPSILON.”

## 1. Layers and boundaries

The layers have separate responsibilities:

```text
          source program + explicit feature selection
                           │
          ┌────────────────▼─────────────────┐
          │ EPSILON 1972 reference language  │
          │ syntax, names, operations,       │
          │ procedures, macro expansion      │
          └────────────────┬─────────────────┘
                           │
          ┌────────────────▼─────────────────┐
          │ Concrete execution profile       │
          │ M-220 / BESM-6 / Minsk-22 /      │
          │ portable-45                      │
          │ word model, storage, machine     │
          │ behavior, specified ambiguities  │
          └────────────────┬─────────────────┘
                           │
          ┌────────────────▼─────────────────┐
          │ Opt-in language extensions       │
          │ signed arithmetic, floating      │
          │ point, future syntax changes     │
          └────────────────┬─────────────────┘
                           │
          ┌────────────────▼─────────────────┐
          │ Runtime services and libraries   │
          │ I/O, allocation APIs, hash maps, │
          │ open-procedure control macros    │
          └──────────────────────────────────┘
```

The diagram describes **responsibilities**, not an obligatory compilation order. A library can depend on an extension; an extension can depend on profile capabilities; and source preprocessing can occur before code generation. In particular, open procedures are expanded during translation, per the core language, not as a post-execution library step.

### 1.1 Core language

The companion specification defines the reconstructed 1972 reference language: its global namespace, declarations, words and packed fields, lists, scalar expressions, jumps, closed procedures, open procedures, and machine-oriented operations. The core has **nonnegative arithmetic** as documented, **no lexical local scope**, and **no generic built-in file I/O, signed numbers, floating-point numbers, dictionaries, or hash-table type**.

Core corrections arising from better historical evidence are **revisions of the historical specification**, not extensions. Such corrections must cite their source and record changed interpretations.

### 1.2 Execution profiles

A **profile** selects one concrete execution contract for a compiled program. It fixes the host-visible aspects the reference language leaves open or delegates to a machine: word and arithmetic widths, numeric overflow behavior where evidence is missing, list/address representation, memory and lifetime rules, source-character representation, machine-command handling, environmental entry/exit behavior, and resource limits. Profiles **MUST NOT** silently introduce new core grammar.

Historically grounded profiles (`m220`, `besm6`, `minsk22`) describe known concrete representations as far as sources support them. An implementation must disclose where its emulation is incomplete; selecting `m220` does not imply bit-identical historical execution unless verified.

The proposed **`portable-45`** profile is a deliberately modern, deterministic execution environment that retains a **45-bit machine-word abstraction**. It need not simulate the M-220 instruction set or devices. `portable-45` is **not** a claim that 45-bit storage implies that all 45 bits are available to historical arithmetic: companion §2.1 records a **36-bit arithmetic restriction** in the M-220 documentation. The portable profile must publish exact arithmetic domains and conversion behavior.

An execution profile also specifies behavior for previously **UNRESOLVED** machine-level cases *for that profile only*. It must not retroactively represent these choices as having been defined by the original authors.

### 1.3 Language extensions

A **language extension** changes accepted source syntax or the semantics of a source operation in a way not defined by the selected core/profile combination. Examples include signed arithmetic, native floating-point expressions, lexical local declarations, new comment syntax, and hygienic macro expansion. Each extension has a unique identifier, version, dependencies, and its own normative specification. Extensions are **disabled by default**.

Some extensions change meaning without introducing any token. For example, allowing subtraction to produce a negative result changes the valid numeric domain even if the operator remains `−`. Semantic changes require opt-in just as syntax changes do.

### 1.4 Runtime services and libraries

A **runtime service** supplies capabilities not otherwise expressible in the defined execution environment (such as reading host files or allocating and reclaiming virtual memory through an explicit API). Its interface and observable effects belong in a separately versioned service specification.

A **library** consists of ordinary EPSILON code and, where explicitly declared, calls to selected runtime services. A library is **not** a language extension merely because it offers convenient named procedures or open-procedure macros. Its dependencies can nevertheless require an extension. Examples: formatted I/O, structured-control open procedures, fixed-capacity and dynamically resized dictionaries.

The historical standard-procedure mechanism and Катунь are **historical library facilities**, not automatically identical to our proposed portable libraries. See companion §8 and [KR72, pp. 35–36, 53–56].

### 1.5 Tools are outside the language

Source-file organization, UTF-8 editing adapters, build manifests, optimizers, debuggers, and test runners are **tooling**. A syntax-preserving source adapter is not an extension; permitting new comments or new operators is. Tools must preserve enough information to diagnose a failure in the programmer's original source, including errors arising after open-procedure expansion.

## 2. Portable-45 execution profile: requirements and open decisions

A first release of `portable-45` should specify the following independently testable properties. **Items labeled TBD are requirements to decide, not values already fixed by this document.**

| Area | Proposed contract | Status |
|---|---|---|
| Storage unit | One virtual memory word of **45 bits** | Proposed baseline |
| Bit fields | Preserve historical left-to-right field numbering, packed-list layout, and word boundaries | Core + profile; test against [KR72] |
| Scalar arithmetic | Preserve the documented nonnegative domain and clarify the 36-bit M-220-derived limit | Exact range and overflow: **TBD** |
| Bitwise operations | Bit patterns operate at explicitly specified widths | Masking/shift edge cases: **TBD** |
| Addresses | Stable virtual addresses into word-addressed memory | Address size, null/invalid addresses: **TBD** |
| List declarations | Execute at runtime and allocate fresh elements; list header stores an address | Core behavior; allocation details: **TBD** |
| Initial contents | No reliance on uninitialized reads | Choose runtime initialization vs diagnostic: **TBD** |
| Failure | Deterministic, diagnosable execution failures | Exact error taxonomy: **TBD** |
| Raw machine commands | Reject unsupported historical instruction forms, rather than invent execution | Proposed |
| Source files | UTF-8 editor input mapped to documented EPSILON token classes | Canonical mappings/aliases: **TBD** |
| Resources | Published maximum memory, source-size and execution limits | Values: **TBD**, configurable where possible |
| Process termination | Defined mapping of `стоп` and failures to host-process behavior | Status and exit-code mapping: **TBD** |

`portable-45` **MUST** distinguish a *virtual word* from the host machine's `uint64`, native pointers, memory allocation, and character encoding. An implementation may use native words internally but must not expose padding bits, host address identity, or host-specific signed overflow through the EPSILON interface.

The baseline portable profile must be usable **without** enabling the signed-number or floating-point extensions. Conversely, selecting a language extension does not change profile word width unless that extension explicitly requires a new storage mechanism.

## 3. Extension specification format and compatibility rules

Each extension specification MUST provide:

1. **Identifier and version:** stable machine-readable name; own semantic version or revision number; lifecycle status (`experimental`, `stable`, or `deprecated`).
2. **Purpose and boundary:** what new behavior it enables, what remains historical, and whether it is lexical, syntactic, semantic, runtime, or a combination.
3. **Dependencies/conflicts:** compatible profiles, required services/libraries/extensions, and incompatible choices.
4. **Syntax:** exact added or modified productions, keywords/operators, and whether old source can be reinterpreted.
5. **Binding and representation:** names, lifetime, object storage, interoperability with core scalars/words/fields/lists, and conversion rules.
6. **Evaluation and errors:** ordering, edge cases, overflow, invalid inputs, and diagnostics.
7. **Compatibility and examples:** a minimal test corpus including expected output/state and surprising corner cases.
8. **Conformance tests:** how to verify the extension independently of unrelated features.

An implementation MUST reject an extension identifier it does not know. It MUST reject unsatisfied dependencies and reported conflicts, and MUST record every explicitly enabled extension in its build metadata. Experimental extensions may change under their own versioning; stable extensions must not silently change semantics within the same declared version.

**No implicit dependency activation:** no extension is ever enabled for a source file except by that file's own header (§6). Libraries needed by a selected library are loaded on its behalf, since they change no file's language; they must still appear in the resolved feature set. For reproducibility, resolving a dependency must be explicit in the resolved feature set. A build tool may propose or generate the expanded list, but it must show which dependencies were selected. Libraries must declare the profiles and features they require.

**Isolation guarantee:** if no extension is enabled, an implementation must not accept its new syntax or silently adopt its changed semantics. A source file that compiles under the reference language plus a profile must not be reinterpreted merely because optional extensions happen to be installed.

**Compatibility limit:** extensions that repurpose an existing lexical form may be intrinsically incompatible with the historical meaning. Such an extension must explain the ambiguity and may require a distinct syntax or a separate dialect flag. It must never be described as strictly backward-compatible without proof.

## 4. Proposed first extensions

These names are **proposals**, not finalized extension standards.

### 4.1 `signed-integers`

**Intent:** make negative arithmetic results and signed comparisons available, while keeping packed machine words and addresses distinct from signed numeric interpretation.

**Required decisions before implementation:**

- Whether `-n` is a unary operator or negative literals are a lexical form, and how that interacts with Epsilon's historical **one binary operation per expression** restriction.
- Signed magnitude range: historical arithmetic-width compatibility, full signed 45-bit word, or a distinct numeric domain. **Do not assume a 45-bit arithmetic range simply because words are 45 bits.**
- Encoding of negative results when assigned to a scalar, word field, or list element: two's complement is a plausible portable design, but **not yet chosen** and not a historical claim.
- Signed division and remainder conventions; overflow and underflow behavior; comparisons of signed values with raw packed-bit values.
- Literal parsing, sign extension, bitwise operations, and conversions at field widths smaller than a machine word.

**Design guardrail:** a nonnegative historical program should retain its historical behavior under `signed-integers` wherever the historical meaning is defined. If changing comparison or bitwise interpretation makes this impossible, the extension must specify the incompatibility rather than silently reinterpret existing data.

### 4.2 `floating-point`

**Intent:** support floating-point literals, arithmetic, and comparisons as an opt-in numeric facility. **IEEE 754 binary64** is a candidate for portable interoperability, not yet the approved representation.

Because **64 bits do not fit in one 45-bit EPSILON word**, native floats require an explicitly specified representation (for example, a two-word value or compiler-managed storage); they cannot silently masquerade as ordinary historical scalars. A library of two-word floating-point operations is an alternative that may be useful before native syntax exists.

The extension specification must settle: literal syntax; literal conversion and rounding; finite ranges, infinities and NaNs; arithmetic operations and evaluation order; signed zero; comparison; conversions to and from integers; data layout and procedure ABI; assignment to packed fields; and interactions with open procedures. It must also decide whether mixed integer/float arithmetic is permitted or requires explicit conversion.

**Dependency proposal:** `portable-45` plus a defined multiword numeric representation. No dependency on `signed-integers` should be assumed unless the exact API requires it.

### 4.3 `wide-integers` (candidate, later)

AoC puzzles may need more than historical arithmetic widths. Consider a **separate** extension for wider integers, not an automatic consequence of signed arithmetic. The specification must choose bounded widths, arbitrary precision, or an Epsilon library; define representation and conversion; and state whether values are intrinsic or multiword objects. This extension remains deferred.

### 4.4 `local-scope` and `hygienic-open-procedures` (deferred)

These are explicitly **not part of the initial AoC baseline**. Both affect source-language semantics, not only runtime services:

- `local-scope` would introduce lexical name binding, shadowing, and local lifetime; historical EPSILON has global names and closed-procedure formals with global storage.
- `hygienic-open-procedures` would generate collision-free local names or labels during macro expansion; historical open procedures do not provide general hygiene.

They must be independently selectable and must not alter expansion under `strict-1972` mode. Compiler-generated unique names used purely as an implementation detail for existing valid expansions are not, by themselves, authorization to change the historical macro rules.

## 5. Runtime facilities and proposed libraries

### 5.1 `aoc-io` — host I/O service and bindings

A portable I/O **service** can expose byte streams, input files, output and diagnostics through EPSILON-compatible procedure bindings, without new grammar. The contract must define EOF/error results, permitted byte values, newline handling, buffer lengths, output encoding, and observable ordering. UTF-8 **source-code encoding** must not be conflated with a **runtime string type**: a byte-oriented API can be implemented entirely over EPSILON lists.

Names such as `READ_BYTE`, `READ_LINE`, and `WRITE_NUMBER` are **illustrative API intentions only**; they are not claimed as historical or yet valid under the profile's significant-prefix naming policy. Real exported names and argument/result conventions must avoid collisions and be specified in an ABI document.

### 5.2 Dynamic memory — existing core feature versus new service

**Historical fact:** executing an EPSILON list declaration allocates list storage at runtime, and a list header contains an address (companion §§2.6, 4.4). Therefore “dynamic memory” is **not** wholly new to EPSILON.

**Proposed portable capability:** an explicit allocation/reallocation/release or arena API, useful for building resizable data structures. This is initially a **runtime service and library API**, not necessarily a syntax extension. A library may allocate fixed-width words through existing list declarations where those suffice. The dedicated memory-service specification must decide:

- Whether its references are raw EPSILON word addresses or opaque handles.
- Allocation sizes, alignment, zero-size requests, and out-of-memory behavior.
- Ownership, aliasing, invalid/dangling references, and whether `free` is supported.
- Whether the allocator supports growth/copy, or only arenas with lifetime until program termination/reset.
- How allocated memory is accessed through **documented** list-header/address mechanisms without introducing unapproved pointer syntax.
- Interaction with reference-language list allocation, list packing, and procedure calls.

**Initial preference:** word-addressed arena allocation with deterministic failure. Reclamation may be deferred. This is a design proposal, not settled semantics. A fixed-capacity dictionary can precede this service entirely.

### 5.3 Dictionaries and sets — pure EPSILON libraries

Dictionaries should **not** be compiler intrinsics at first. Begin with a fixed-capacity open-addressing hash table written in core EPSILON (plus whatever portable I/O test harness is needed). Add resizing only after the memory service exists.

A first library should use **one-word integer keys and values**, with a separate occupancy indicator so that *every key bit pattern* remains representable; reserved sentinel keys would be an unnecessary limitation. Coordinates can be packed into words when their ranges permit, or represented by a documented composite-key encoding.

Minimum library operations are conceptually `init`, `get`, `put`, `contains`, and optionally `delete`. The specific exported names, collisions, capacity rules, hash function, and performance guarantees belong in the library specification. The implementation should retain per-table state in an explicit descriptor so multiple instances do not accidentally share global variables. Scratch temporaries and closed-procedure formal parameters must respect historical global-scoping rules and reentrancy limitations.

**Milestones:**

1. Fixed-capacity integer-key map, no dynamic allocator.
2. Tests for collisions, empty slots, duplicate keys, full table, and multiple instances.
3. Optional dynamic backing array and rehashing.
4. Optional arbitrary byte-string keys with an explicit storage and hashing contract.

This is a **library-level feature** even when it depends on the portable memory service. Source programs can import or include the library through the toolchain; the historical core still has no `dict` literal or `map` type.

### 5.4 Structured-control macros — library first

A library of open procedures may implement named `repeat`, `while`, `for`, assertions, and other control constructs using existing EPSILON branches. It must not add arbitrary grammar: callers still use historical procedure-call syntax, and each expansion must be valid under the selected profile.

Macros must account for the historical absence of scope/hygiene. In particular, reusable constructs may require caller-supplied distinct labels and temporaries. If a future hygienic macro extension is enabled, it should have its own separately tested semantics.

### 5.5 Historical standard libraries and Катунь

Preserved or reconstructed machine-specific standard procedures should live in clearly named **historical compatibility packages**. A modern `aoc-io` implementation must not use a historical library name while changing its meaning. Катунь, where reconstructed, should be documented as a distinct historical-inspired formatting/library system, not silently identified with modern host I/O.

**Status in the `epsilon` translator:** Катунь exists as such a reconstruction, `Катунь-1` ([`docs/katun.md`](katun.md)): an output library written in EPSILON (`lib/Катунь.eps`) over the printer command of the machine `ФЭСМ-2`, offering `ТЕКСТ`, `ЧИСЛО`, `СТРОКА` and the reserved `РАЗМЕТКА` and `КАНАЛ`. It prints only; it is not `aoc-io`. A library is any EPSILON source file that another file needs, and names beginning `ь` are private to their file ([`docs/program-header.md`](program-header.md)).

## 6. Feature selection, metadata, and reproducibility

The mechanism is the **program header**, specified in [`docs/program-header.md`](program-header.md), together with compiler flags. The header stands before the program's `начало`. The program text itself, from `начало` to `конец*`, gains no `import` or feature directive and remains 1972 EPSILON.

```text
язык Эпсилон-1972;
машина ФЭСМ-2;
описание "сумма чисел из входного файла";
нужно Катунь-1, строки;
начало
    …
конец*
```

Every entry is optional and has a default; a typical header is only `описание` and `нужно`. Names are written bare, in Russian, with an optional whole-number version after a hyphen. `ФЭСМ` is the machine this document elsewhere calls `portable-45`.

The header states what the program **is** (`язык`, `машина`, `описание`) and what it **needs** (`нужно`). A `нужно` entry does not say whether a feature is an extension, a service or a library: the kind is a property of the feature, known to the translator. Extensions, services and libraries therefore share **one namespace**; no two features have the same name. The distinction of §1 still holds and must be visible in the resolved configuration: a runtime service must not be reported as a language feature.

Every header entry is **must-understand**: an entry word, feature name or version the translator does not know is an error, never skipped. Versions may be omitted, in which case the translator's version is selected and reported.

**A header governs its own file.** A library is itself an EPSILON source file with a header. An extension applies only to the file whose header names it and never travels from a library to the program or back; libraries that a library needs are loaded for it and reported.

Compiler flags may add features, but they never override the header; a disagreement is an error.

A compiler **MUST** report a resolved configuration containing the exact core-spec revision, profile revision, enabled extensions, services and linked libraries. It **MUST** diagnose unknown features or incompatible combinations. Reproducible builds should additionally record a source digest, compiler version, and library identifiers/content hashes.

For a source with no header, the compiler must apply a **documented explicit default**; the recommended default is the 1972 core with no extensions, requiring an explicit profile choice or a clearly reported default profile. Merely installing a plugin or library must not affect the semantics of an existing program.

An optional *language-features report* can flag whether a program depends on any extension and identify the exact source constructs that require it. This is especially useful when submitting an AoC solution as “historical EPSILON plus signed arithmetic.”

## 7. Conformance and test organization

Use three distinct assertions:

- **Core-conforming source:** accepted by the reconstructed 1972 grammar and semantic restrictions, irrespective of whether a selected runtime can execute every machine-dependent operation.
- **Profile-conforming execution:** produces the result and diagnostics required by one named concrete/portable profile, for the subset it supports.
- **Extension/service/library-conforming build:** additionally satisfies the precise contracts for the explicitly selected feature versions.

A translator need not implement every historical machine profile. It must report **unsupported machine command** rather than silently reinterpret it as a portable operation. A failed profile restriction is not necessarily a core syntax error (e.g., the M-220's tighter indexing rules).

Maintain separate regression groups:

| Group | Main purpose |
|---|---|
| `core-1972` | Book-derived syntax, global names, lists, procedures, macros, jumps |
| `profile-portable-45` | Word widths, fields, memory, deterministic failures |
| `profile-m220` | Historical machine-specific restrictions and any verified emulation |
| `ext-signed-integers` | Negative arithmetic, conversions, limits |
| `ext-floating-point` | Rounding, exceptional values, representation |
| `ext-strings` | Double-quoted strings and stored texts (`строки`) |
| `service-aoc-io` | Bytes, EOF, files, failures |
| `lib-katun` | The Катунь output library: texts, numbers, the line, status values, clashes |
| `lib-hash-fixed` / `lib-hash-dynamic` | Collisions, resizing, persistent table state |
| `negative-feature-tests` | Syntax/semantics rejected when an extension is disabled |

Tests should preserve **printed-page references** to [KR72] where historical evidence exists. Proposed behavior should cite its extension/profile specification instead, so a test never appears to prove a historical claim it cannot support.

## 8. Initial Advent of Code configuration and order of work

**Recommended first usable environment:** `epsilon-1972-draft-0.1` + `portable-45` + a portable byte-oriented `aoc-io` service. Add `signed-integers` early, because even straightforward coordinate and difference calculations require negative results. The fixed-capacity dictionary library can be written before general explicit allocation is available. Native floating point and dictionary resizing can follow when demanded by problems.

Suggested build sequence:

1. Historical lexer/parser, macro expansion, source-level diagnostics, executable core subset.
2. Deterministic portable-45 virtual-word memory, scalar/field/list semantics, and conformance tests.
3. `aoc-io` byte/line input and integer-output procedures. *Output is done in the `epsilon` translator, through the printer command of `ФЭСМ-2` and the library Катунь (§5.5); input is the remaining part.*
4. `signed-integers` with explicit arithmetic/representation decisions.
5. A pure-EPSILON fixed-capacity hash map with collision tests.
6. Optional portable memory service and a resizable hash-map library.
7. Native or library floating-point support; wider integers if a puzzle requires them.

**What we deliberately postpone:** automatic local scoping, hygienic macros, native dictionaries, arbitrary string objects, new loops, and substantial syntax redesign. Where possible, let open procedures and libraries demonstrate what historical EPSILON can express before adding compiler features.

## 9. Decision register

| Decision | Current position | Needed for |
|---|---|---|
| Immutable historical core separate from modern facilities | **Adopt as architectural policy** | All work |
| `portable-45` with virtual 45-bit words | **Recommended** | Initial runtime |
| Historical 36-bit arithmetic restriction in portable-45 | Preserve as a design constraint; **exact edge semantics TBD** | Numeric implementation |
| Signed representation and ranges | **TBD**; avoid silent two's-complement assumption | `signed-integers` |
| Float storage/ABI | **TBD**; binary64 is a candidate | `floating-point` |
| Numeric cross-domain conversions | **TBD** | Signed + floating point |
| Runtime allocator API; pointers vs handles | **TBD**; word-addressed arena preferred | Resizable libraries |
| Hash-map implementation in EPSILON | **Preferred**, fixed-capacity first | AoC library |
| Global names and non-hygienic macros | **Keep historical behavior by default** | Compiler and macro tests |
| Input/output external bindings | Output: **adopted** in the `epsilon` translator as the printer command of `ФЭСМ-2` (UTF-8) and the library Катунь (§5.5). Input: **TBD** | AoC usability |
| Memory representation as a property of the machine | **Open.** Addressing (cell numbers) and list packing (from the high end of the word) are fixed in the translator today. A machine whose commands exchange memory with a host, such as a hypothetical `linux` machine taking system calls, would need to define its own | A second runnable machine |
| Feature selection | **Program header** before `начало` (`docs/program-header.md`); one namespace for extensions, services and libraries; a header governs its own file | Reproducible builds |
| Libraries | **Adopted** in the `epsilon` translator: a library is an EPSILON source file another file needs, found by name in the library directories and placed before the file that needs it; names beginning `ь` are private to their file; a clash between files is a duplicate name (`docs/program-header.md`) | All libraries |

A design decision becomes normative only when it is moved from **TBD/proposed** into the relevant versioned profile, extension, service, or library specification and accompanied by tests.

---

## References and relation to other documents

- **[KR72]** В. Л. Катков, А. Ф. Рар, *Программирование на языке ЭПСИЛОН* (Новосибирск: Наука, 1972). In particular: reference versus concrete representation (pp. 3–4); machine-specific data and arithmetic (pp. 5–17); global and procedure semantics (pp. 26–35); standard libraries (pp. 35–36); memory allocation (pp. 40–42); Катунь (pp. 53–56).
- **[TB70]** В. Л. Катков, И. В. Поттосин, А. Ф. Рар, «Опыт эксплуатации системы ЭПСИЛОН»; А. Е. Хоперсков, «Система ЭПСИЛОН для БЭСМ-6», in *Тезисы докладов симпозиума по вопросам обработки символьной информации* (Тбилиси, 1970). Implementation context, not normative authority for the portable profile.
- **Companion core specification:** [*The EPSILON Programming Language — Reconstructed Reference Specification, Draft 0.1*](EPSILON-Language-Specification-v0.1.md). This document supplements that specification; it does not supersede it.

**Versioning note:** this document is version `0.1`. All example feature/profile identifiers are provisional. Future revisions should include a short changelog and must not retroactively claim that a proposed modern behavior was historically documented.
