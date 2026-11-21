# EPSILON Profiles, Extensions, and Libraries

**Companion architecture document — Version 0.2**  
**Date:** 2026-11-21  
**Status:** Proposed modern architecture; not a historical language standard  
**Companion:** [*The EPSILON Programming Language — Reconstructed Reference Specification, Version 0.3*](EPSILON-Language-Specification-v0.3.md)  
**Historical sources:** V. L. Katkov and A. F. Rar, *Программирование на языке ЭПСИЛОН* (1972) **[KR72]**; I. V. Pottosin and A. F. Rar, “Application of the Machine-Oriented Language EPSILON to Software Development” (presented 1973, published 1974) **[PR74]**.

---

## 0. Purpose, status, and terminology

This document defines a **layering and compatibility model** for implementing historical EPSILON on a modern computer while allowing explicitly selected additions for practical programming. It does **not** change the reconstructed historical core language. It establishes design rules for a future family of portable profiles, extensions, and libraries; individual feature specifications remain separate.

The distinction between the **reference language** (*эталонный язык*) and its machine-specific **concrete representations** (*конкретные представления*) comes from [KR72] and is reflected in §§0 and 2 of the companion specification. The terminology **portable profile**, **extension**, **feature set**, and **package manifest** is modern and proposed here, not attributed to the 1972 authors.

The normative/informative convention and the words **MUST**, **MUST NOT**, **ERROR**, **UNDEFINED**, **UNSPECIFIED**, **IMPLEMENTATION-DEFINED**, **PROFILE-DEFINED**, and **UNRESOLVED** retain their meanings from companion §0. In this document, **MUST** describes a proposed requirement for a conforming implementation of *this architecture*, not a historical assertion. Examples and candidate feature descriptions are **informative** unless explicitly stated otherwise.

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
          │ I/O, optional allocation, maps   │
          │ open-procedure control macros    │
          └──────────────────────────────────┘
```

The diagram describes **responsibilities**, not an obligatory compilation order. A library can depend on an extension; an extension can depend on profile capabilities; and source preprocessing can occur before code generation. In particular, open procedures are expanded during translation, per the core language, not as a post-execution library step.

### 1.1 Core language

The companion specification defines the reconstructed 1972 reference language: its global namespace, declarations, words and packed fields, vectors (`список`), scalar expressions, jumps, closed procedures, open procedures, and machine-oriented operations. The core has **nonnegative arithmetic** as documented, **no lexical local scope**, and **no generic built-in file I/O, signed numbers, floating-point numbers, dictionaries, or hash-table type**.

Core corrections arising from better historical evidence are **revisions of the historical specification**, not extensions. Such corrections must cite their source and record changed interpretations.

### 1.2 Execution profiles

A **profile** selects one concrete execution contract for a compiled program. It fixes the host-visible aspects the reference language leaves open or delegates to a machine: word and arithmetic widths, numeric overflow behavior where evidence is missing, vector/address representation, **availability of optional core features** such as vectors of words, memory and lifetime rules, source-character representation, machine-command handling, environmental entry/exit behavior, and resource limits. Profiles **MUST NOT** silently introduce new core grammar.

Historically grounded profiles (`m220`, `besm6`, `minsk22`) describe known concrete representations as far as sources support them. An implementation must disclose where its emulation is incomplete; selecting `m220` does not imply bit-identical historical execution unless verified.

The proposed **`portable-45`** profile is a deliberately modern, deterministic execution environment that retains a **45-bit machine-word abstraction**. It need not simulate the M-220 instruction set or devices. `portable-45` is **not** a claim that 45-bit storage implies that all 45 bits are available to historical arithmetic: companion §2.1 records a **36-bit arithmetic restriction** in the M-220 documentation. The portable profile must publish exact arithmetic domains and conversion behavior.

An execution profile also specifies behavior for previously **UNRESOLVED** machine-level cases *for that profile only*. It must not retroactively represent these choices as having been defined by the original authors.

### 1.3 Language extensions

A **language extension** changes accepted source syntax or the semantics of a source operation in a way not defined by the selected core/profile combination. Examples include signed arithmetic, native floating-point expressions, lexical local declarations, new comment syntax, and hygienic macro expansion. Each extension has a unique identifier, version, dependencies, and its own normative specification. Extensions are **disabled by default**.

Some extensions change meaning without introducing any token. For example, allowing subtraction to produce a negative result changes the valid numeric domain even if the operator remains `−`. Semantic changes require opt-in just as syntax changes do.

### 1.4 Runtime services and libraries

A **runtime service** supplies capabilities not otherwise expressible in the defined execution environment (such as reading host files or allocating and reclaiming virtual memory through an explicit API). Its interface and observable effects belong in a separately versioned service specification.

A **library** consists of ordinary EPSILON code and, where explicitly declared, calls to selected runtime services. A library is **not** a language extension merely because it offers convenient named procedures or open-procedure macros. Its dependencies can nevertheless require an extension. Examples: formatted I/O, structured-control open procedures, fixed-capacity and dynamically resized dictionaries.

The historically documented standard procedures, including the English-named `input` and `output` in [PR74], and the distinct Катунь system are **historical library facilities**, not automatically identical to modern portable libraries. See companion §8, [KR72, pp. 35–36, 53–56], and [PR74, pp. 425, 432].

### 1.5 Tools are outside the language

Source-file organization, UTF-8 editing adapters, build manifests, optimizers, debuggers, and test runners are **tooling**. A syntax-preserving source adapter is not an extension; permitting new comments or new operators is. Tools must preserve enough information to diagnose a failure in the programmer's original source, including errors arising after open-procedure expansion.

## 2. Portable-45 execution profile: requirements and open decisions

`portable-45` is a proposed **reference portable profile**, not an M-220 emulator. Its specification should define the following independently testable properties. **TBD indicates an open design choice, not a historical fact or a default already adopted.**

| Area | Proposed contract | Status |
|---|---|---|
| Storage unit | One virtual memory word of **45 bits** | Proposed baseline |
| Bit fields | Preserve historical left-to-right field numbering, packed-vector layout, and word boundaries | Core + profile; test against [KR72] |
| Scalar arithmetic | Preserve the documented nonnegative domain and clarify the 36-bit M-220-derived limit | Exact range and overflow: **TBD** |
| Bitwise operations | Bit patterns operate at explicitly specified widths | Masking/shift edge cases: **TBD** |
| Word-addressed memory | Expose one coherent **virtual word-addressed space** for program-resident data, static objects, and dynamically allocated vector storage; physical host layout need not match | Address ranges, validity, and protection: **TBD** |
| Addresses | Define how `↑` maps addressable objects to virtual words, including addresses of statically stored objects and vector elements | Address size, null/invalid addresses: **TBD** |
| Vector headers and aliasing | Preserve direct reading/writing of vector headers and observable aliasing when headers refer to the same storage | Header encoding, conflicting layouts, and invalid pointers: **TBD** |
| Vector allocation | Execute declarations at runtime; specify interaction between automatically allocated storage and programmer-assigned header addresses | Allocation order, exhaustion, and lifetime: **TBD** |
| Program-resident data | Define when labeled program storage is addressable and readable as data, independently of whether historical machine instructions can execute | Writability and encoded instruction-data behavior: **TBD** |
| Vectors of words (`список слов`) | **Support by default** as a recommended part of the portable reference profile | Proposed choice of optional core facility [PR74, p. 418]; companion §4.5 |
| Initial contents | No reliance on uninitialized reads | Choose runtime initialization vs diagnostic: **TBD** |
| Failure | Deterministic, diagnosable execution failures | Exact error taxonomy: **TBD** |
| Raw machine commands | Reject unsupported historical instruction forms, rather than invent execution | Proposed; does not require an M-220 instruction emulator |
| Source files | UTF-8 editor input mapped to documented EPSILON token classes | Canonical mappings/aliases: **TBD** |
| Resources | Published maximum memory, source-size and execution limits | Values: **TBD**, configurable where possible |
| Process termination | Defined mapping of `стоп` and failures to host-process behavior | Status and exit-code mapping: **TBD** |

The **observable memory contract**, not a three-region host allocation strategy, is what matters. Historical implementations commonly separated **program**, **static**, and **dynamic** storage [PR74, pp. 419–420]; `portable-45` should make historical address, header, allocation and aliasing operations work consistently in its virtual space without requiring three physically separate host regions. In particular, the same virtual word accessed through two aliased vectors must denote the same stored bits, subject to their respective element-access rules. A profile must document which labeled program data can be accessed through an address; this does not imply execution of arbitrary machine instructions or mandatory writable executable code.

`portable-45` **MUST** distinguish a *virtual word* from the host machine's `uint64`, native pointers, memory allocation, and character encoding. An implementation may use native words internally but must not expose padding bits, host address identity, or host-specific signed overflow through the EPSILON interface.

The baseline portable profile must be usable **without** enabling the signed-number or floating-point extensions. Conversely, selecting a language extension does not change profile word width unless that extension explicitly requires a new storage mechanism.

## 3. Extension specification format and compatibility rules

Each extension specification MUST provide:

1. **Identifier and version:** stable machine-readable name; own semantic version or revision number; lifecycle status (`experimental`, `stable`, or `deprecated`).
2. **Purpose and boundary:** what new behavior it enables, what remains historical, and whether it is lexical, syntactic, semantic, runtime, or a combination.
3. **Dependencies/conflicts:** compatible profiles, required services/libraries/extensions, and incompatible choices.
4. **Syntax:** exact added or modified productions, keywords/operators, and whether old source can be reinterpreted.
5. **Binding and representation:** names, lifetime, object storage, interoperability with core scalars/words/fields/vectors, and conversion rules.
6. **Evaluation and errors:** ordering, edge cases, overflow, invalid inputs, and diagnostics.
7. **Compatibility and examples:** a minimal test corpus including expected output/state and surprising corner cases.
8. **Conformance tests:** how to verify the extension independently of unrelated features.

An implementation MUST reject an extension identifier it does not know. It MUST reject unsatisfied dependencies and reported conflicts, and MUST record every explicitly enabled extension in its build metadata. Experimental extensions may change under their own versioning; stable extensions must not silently change semantics within the same declared version.

**No implicit dependency activation:** for reproducibility, resolving a dependency must be explicit in the resolved feature set. A build tool may propose or generate the expanded list, but it must show which dependencies were selected. Libraries must declare the profiles and features they require.

**Isolation guarantee:** if no extension is enabled, an implementation must not accept its new syntax or silently adopt its changed semantics. A source file that compiles under the reference language plus a profile must not be reinterpreted merely because optional extensions happen to be installed.

**Compatibility limit:** extensions that repurpose an existing lexical form may be intrinsically incompatible with the historical meaning. Such an extension must explain the ambiguity and may require a distinct syntax or a separate dialect flag. It must never be described as strictly backward-compatible without proof.

## 4. Proposed first extensions

These names are **proposals**, not finalized extension standards.

### 4.1 `signed-integers`

**Intent:** make negative arithmetic results and signed comparisons available, while keeping packed machine words and addresses distinct from signed numeric interpretation. Signed arithmetic is an **additional interpretation of existing untyped bit patterns**, not a new runtime value type.

**Required decisions before implementation:**

- Whether `-n` is a unary operator or negative literals are a lexical form, and how that interacts with Epsilon's historical **one binary operation per expression** restriction.
- Signed magnitude range: historical arithmetic-width compatibility, full signed 45-bit word, or a distinct numeric domain. **Do not assume a 45-bit arithmetic range simply because words are 45 bits.**
- Encoding of negative results when assigned to a scalar, word field, or vector element: two's complement is a plausible portable design, but **not yet chosen** and not a historical claim.
- Signed division and remainder conventions; overflow and underflow behavior; comparisons of signed values with raw packed-bit values.
- Literal parsing, sign extension, bitwise operations, and conversions at field widths smaller than a machine word.

**Design guardrail:** a nonnegative historical program should retain its historical behavior under `signed-integers` wherever the historical meaning is defined. If changing comparison or bitwise interpretation makes this impossible, the extension must specify the incompatibility rather than silently reinterpret existing data.

### 4.2 `floating-point`

**Intent:** support floating-point literals, arithmetic, and comparisons as an opt-in numeric facility. **IEEE 754 binary64** is a candidate for portable interoperability, not yet the approved representation.

Because **64 bits do not fit in one 45-bit EPSILON word**, native floats require an explicitly specified representation (for example, a two-word value or compiler-managed storage); they cannot silently masquerade as ordinary historical scalars. A library of two-word floating-point operations is an alternative that may be useful before native syntax exists.

The extension specification must settle: literal syntax; literal conversion and rounding; finite ranges, infinities and NaNs; arithmetic operations and evaluation order; signed zero; comparison; conversions to and from integers; data layout and procedure ABI; assignment to packed fields; and interactions with open procedures. It must also decide whether mixed integer/float arithmetic is permitted or requires explicit conversion.

**Dependency proposal:** `portable-45` plus a defined multiword numeric representation. No dependency on `signed-integers` should be assumed unless the exact API requires it.

### 4.3 `wide-integers` (candidate, later)

Some applications may need more than historical arithmetic widths. Consider a **separate** extension for wider integers, not an automatic consequence of signed arithmetic. The specification must choose bounded widths, arbitrary precision, or an Epsilon library; define representation and conversion; and state whether values are intrinsic or multiword objects. This extension remains deferred.

### 4.4 `local-scope` and `hygienic-open-procedures` (deferred)

These are **deferred candidates**. Both affect source-language semantics, not only runtime services:

- `local-scope` would introduce lexical name binding, shadowing, and local lifetime; historical EPSILON has global names and closed-procedure formals with global storage.
- `hygienic-open-procedures` would generate collision-free local names or labels during macro expansion; historical open procedures do not provide general hygiene.

They must be independently selectable and must not alter expansion under `strict-1972` mode. Compiler-generated unique names used purely as an implementation detail for existing valid expansions are not, by themselves, authorization to change the historical macro rules.

## 5. Runtime facilities and proposed libraries

### 5.1 Historical `input`/`output` and optional host I/O

Pottosin and Rar describe `input` and `output` as **standard EPSILON procedures** in the English Trondheim paper [PR74, p. 425]. The published EPSILON listings contain both **one-argument vector calls** (for example `input(record)` and `output(record)`) and **two-argument calls** (`input(x, y)` and `output(x, y)`) [PR74, pp. 428–429, 432–433]. For the two-argument form, the authors specify a **pointer to the first memory cell** and a **length of information** [PR74, p. 432]. The corresponding **Russian names are unknown**. The one-argument convention, units of length, encoding, stream selection, EOF, error behavior and availability across historical implementations are not established; the illustrative programs were explicitly not debugged [PR74, p. 423]. These are library procedures, not new EPSILON keywords or built-in operators; implementors seeking historical compatibility may provide them with documented behavior.

Modern I/O convenience libraries might additionally offer byte streams, line-oriented input, and formatted output through ordinary EPSILON procedures and, where necessary, separately specified host services.

### 5.2 Dynamic memory — existing core feature versus optional services

**Historical fact:** executing an EPSILON vector (`список`) declaration allocates vector storage at runtime; the programmer can read and reassign a vector header and can access addresses [KR72, pp. 29–30, 40–42; PR74, pp. 419–420]. The historical facilities already permit some programmer-controlled allocation and storage aliasing. Accordingly, a separate allocation service **must not be presumed necessary** for resizing or other dynamic data structures.

An implementor may use these mechanisms directly, build allocators or arenas as ordinary EPSILON code, or introduce an **optional, separately specified runtime service** if the selected execution environment cannot otherwise provide the required operation (for example, explicit reclamation). If such a service is provided, its contract must define address-versus-handle representation, allocation units and failures, ownership and aliasing, reclamation/lifetime, and interaction with historical vector declarations and headers. None of these optional facilities changes the historical language syntax by itself.

### 5.3 Dictionaries and sets — pure EPSILON libraries

Dictionaries should **not** be compiler intrinsics at first. Begin with a fixed-capacity open-addressing hash table written in core EPSILON. Resizing can be added where the chosen profile, existing Epsilon memory mechanisms, or an explicitly declared optional service makes it feasible.

A first library should use **one-word integer keys and values**, with a separate occupancy indicator so that *every key bit pattern* remains representable; reserved sentinel keys would be an unnecessary limitation. Coordinates can be packed into words when their ranges permit, or represented by a documented composite-key encoding.

Minimum library operations are conceptually `init`, `get`, `put`, `contains`, and optionally `delete`. The specific exported names, collisions, capacity rules, hash function, and performance guarantees belong in the library specification. The implementation should retain per-table state in an explicit descriptor so multiple instances do not accidentally share global variables. Scratch temporaries and closed-procedure formal parameters must respect historical global-scoping rules and reentrancy limitations.

**Milestones:**

1. Fixed-capacity integer-key map, no dynamic allocator.
2. Tests for collisions, empty slots, duplicate keys, full table, and multiple instances.
3. Optional dynamic backing array and rehashing.
4. Optional arbitrary byte-string keys with an explicit storage and hashing contract.

This is a **library-level feature** even if an implementation selects an optional memory service. Source programs can import or include the library through the toolchain; the historical core still has no `dict` literal or `map` type.

### 5.4 Structured-control macros — library first

A library of open procedures may implement named `repeat`, `while`, `for`, assertions, and other control constructs using existing EPSILON branches. It must not add arbitrary grammar: callers still use historical procedure-call syntax, and each expansion must be valid under the selected profile.

Macros must account for the historical absence of scope/hygiene. In particular, reusable constructs may require caller-supplied distinct labels and temporaries. If a future hygienic macro extension is enabled, it should have its own separately tested semantics.

### 5.5 Historical standard libraries and Катунь

Preserved or reconstructed machine-specific standard procedures should live in clearly named **historical compatibility packages**. In particular, implementations of the `input` and `output` procedures described in §5.1 must identify which documented calling conventions they support and which behaviors are modern choices. **Катунь** is a separate historical preprocessing and output-formatting system, described in [KR72, pp. 53–56]; it must not be conflated with these standard procedures or with generic modern host I/O.

## 6. Feature selection, metadata, and reproducibility

The recommended mechanism is an **out-of-band manifest or compiler flags**. Historical EPSILON source does not gain a new in-language `import` or feature directive merely because a build manifest exists.

Illustrative manifest (proposed schema, **not yet a supported toolchain interface**):

```toml
[language]
specification = "epsilon-reference@0.3"
profile = "portable-45@0.1"

[extensions]
# Explicitly opt in to each syntax/semantic change.
enabled = ["signed-integers@0.1"]

[services]
enabled = []  # Add separately specified host services only if needed

[libraries]
packages = ["epsilon-hash-fixed@0.1"]
```

`floating-point` and any optional memory service are intentionally absent in this example. Services and libraries have separate namespaces from language extensions; a runtime service must not be incorrectly labeled a language feature. The manifest is illustrative, not an implemented schema or a claim that the listed packages already exist.

A compiler **MUST** report a resolved configuration containing the exact core-spec revision, profile revision, enabled extensions, services and linked libraries. It **MUST** diagnose unknown features or incompatible combinations. Reproducible builds should additionally record a source digest, compiler version, and library identifiers/content hashes.

For a source distributed without a manifest, the compiler must apply a **documented explicit default**; the recommended default is the 1972 core with no extensions, requiring an explicit profile choice or a clearly reported default profile. Merely installing a plugin or library must not affect the semantics of an existing program.

An optional *language-features report* can flag whether a program depends on any extension and identify the exact source constructs that require it. This allows users to distinguish historical EPSILON programs from programs requiring named extensions.

## 7. Conformance and test organization

Use three distinct assertions:

- **Core-conforming source:** accepted by the reconstructed 1972 grammar and semantic restrictions, irrespective of whether a selected runtime can execute every machine-dependent operation.
- **Profile-conforming execution:** produces the result and diagnostics required by one named concrete/portable profile, for the subset it supports.
- **Extension/service/library-conforming build:** additionally satisfies the precise contracts for the explicitly selected feature versions.

A translator need not implement every historical machine profile. It must report **unsupported machine command** rather than silently reinterpret it as a portable operation. A failed profile restriction is not necessarily a core syntax error (e.g., the M-220's tighter indexing rules).

Maintain separate regression groups:

| Group | Main purpose |
|---|---|
| `core-1972` | Book-derived syntax, global names, vectors, procedures, macros, jumps |
| `profile-portable-45` | Word widths, fields, memory, deterministic failures |
| `profile-m220` | Historical machine-specific restrictions and any verified emulation |
| `ext-signed-integers` | Negative arithmetic, conversions, limits |
| `ext-floating-point` | Rounding, exceptional values, representation |
| `library-input-output` | Historical procedure calling forms; documented compatibility behavior |
| `lib-hash-fixed` / `lib-hash-dynamic` | Collisions, resizing, persistent table state |
| `negative-feature-tests` | Syntax/semantics rejected when an extension is disabled |

Tests should preserve **printed-page references** to [KR72] where historical evidence exists. Proposed behavior should cite its extension/profile specification instead, so a test never appears to prove a historical claim it cannot support.

## 8. Decision register

| Decision | Current position | Needed for |
|---|---|---|
| Immutable historical core separate from modern facilities | **Adopt as architectural policy** | All work |
| `portable-45` with virtual 45-bit words | **Recommended** | Portable reference profile |
| One coherent virtual word-addressed memory with aliasable vector headers | **Recommended**, exact address/protection details TBD | `portable-45` |
| Vectors of words in `portable-45` | **Recommended by default** | `portable-45` |
| Historical 36-bit arithmetic restriction in portable-45 | Preserve as a design constraint; **exact edge semantics TBD** | Numeric implementation |
| Signed representation and ranges | **TBD**; avoid silent two's-complement assumption | `signed-integers` |
| Float storage/ABI | **TBD**; binary64 is a candidate | `floating-point` |
| Numeric cross-domain conversions | **TBD** | Signed + floating point |
| Separate runtime allocator API | **Optional**, not presumed necessary; define only if needed | Particular profiles/libraries |
| Hash-map implementation in EPSILON | **Preferred**, fixed-capacity first | General libraries |
| Global names and non-hygienic macros | **Keep historical behavior by default** | Compiler and macro tests |
| Historical `input` / `output` compatibility | **Documented historical library procedures**, precise support/semantics to be specified by a library | Historical program compatibility |
| Extension versioning / manifest schema | **Proposed** | Reproducible builds |

A design decision becomes normative only when it is moved from **TBD/proposed** into the relevant versioned profile, extension, service, or library specification and accompanied by tests.

---

## References and relation to other documents

- **[KR72]** В. Л. Катков, А. Ф. Рар, *Программирование на языке ЭПСИЛОН* (Новосибирск: Наука, 1972). In particular: reference versus concrete representation (pp. 3–4); machine-specific data and arithmetic (pp. 5–17); global and procedure semantics (pp. 26–35); standard libraries (pp. 35–36); memory allocation (pp. 40–42); Катунь (pp. 53–56).
- **[TB70]** В. Л. Катков, И. В. Поттосин, А. Ф. Рар, «Опыт эксплуатации системы ЭПСИЛОН»; А. Е. Хоперсков, «Система ЭПСИЛОН для БЭСМ-6», in *Тезисы докладов симпозиума по вопросам обработки символьной информации* (Тбилиси, 1970). Implementation context, not normative authority for the portable profile.
- **[PR74]** И. В. Поттосин (I. V. Pottosin), А. Ф. Рар (A. F. Rar), “Application of the Machine-Oriented Language EPSILON to Software Development,” presented Trondheim (1973), published in *Machine Oriented Higher Level Languages* (North-Holland, 1974), pp. 417–434. Untyped values, memory control, optional vectors of words, and standard `input`/`output` procedures (especially pp. 418–420, 425, 432).
- **Companion core specification:** [*The EPSILON Programming Language — Reconstructed Reference Specification, Version 0.3*](EPSILON-Language-Specification-v0.3.md). This document supplements that specification; it does not supersede it.

**Versioning note:** this document is version `0.2`. All example feature/profile identifiers are provisional; proposed modern behavior must not be described as historically documented.

### Changelog

- **0.2 (2026-11-21):** Updated companion reference to Language Specification v0.3; strengthened the `portable-45` observable virtual-memory contract; recommended vectors of words; clarified signed arithmetic's interpretation of untyped bits; recorded historical `input`/`output` calling evidence and unknown Russian procedure names; made any additional allocator service optional; separated Катунь from standard I/O; normalized the English terminology for `список` to *vector*; removed application-specific references and the implementation roadmap.
- **0.1 (2026-11-11):** Initial architecture proposal for profiles, extensions, services, and libraries.
