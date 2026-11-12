# The «Катунь» (Katun) Processor — 1972 Manual Extract and Translation

**Source:** V. L. Katkov and A. F. Rar, *Программирование на языке ЭПСИЛОН* (*Programming in the EPSILON Language*), Novosibirsk: Nauka, 1972. Conclusion (*Заключение*), §2, «Процессор „Катунь“», **printed pages 53–56** (scanned PDF pages 54–57).

**Status:** Source-derived, non-normative historical documentation. This is **not** a complete Катунь API specification and does not claim to reproduce its library code.

**Editorial method:** The English section below is a paragraph-by-paragraph translation of the entire §2. A checked Russian transcription follows. The printed line breaks and end-of-line hyphenation have been removed; punctuation and technical names have been retained as far as legible. The layout illustration is redrawn schematically in plain text, not reproduced photographically. Page markers indicate where each printed page begins. No source-code examples or procedure declarations occur within this section.

---

## Part I. English translation

### §2. The «Katun» Processor

**[Printed p. 53]**

The **Katun** processor was developed on the basis of the EPSILON system. It is intended primarily for printing various documents on the output devices of M-220-type computers: tables, estimates, statements, balance-sheet reports, and the like. Katun's field of application is not, however, limited to these tasks: by adding the necessary standard procedures to its library, it is possible to print graphs of functions, drawings, reports containing problem statements, and so on.

In addition to the EPSILON system, the Katun processor comprises a library of special standard procedures, an archive, the processor proper (a program that processes the source texts of input EPSILON programs before translation), and auxiliary programs.

**[Printed p. 54]**

Any standard procedure may be included in the processor's library.

The archive is stored together with the library and consists of a **list of standard-procedure names**, a **library catalog**, and a **table of procedure calls**. The list of names enumerates all standard-procedure names; when adding a new procedure to the library, its name must be entered in this list. The library catalog stores service information about each procedure; it is automatically corrected or augmented whenever the library is extended. Some standard procedures may contain calls to other standard procedures. To simplify the processor's work, the archive therefore also contains a call table indicating, for each procedure, which other standard procedures are called from its body.

Katun's language differs in certain respects from the reference EPSILON language. First, it permits the use of standard procedures **not included in the EPSILON system's library** (but included in Katun's library). Second, certain standard procedures may take **strings as actual parameters**: arbitrary sequences of characters of the language enclosed in quotation marks. These strings usually contain alphabetic text. Third, the standard procedure **`ЧИСЛО` (NUMBER)** allows the programmer to specify the format of numbers to be printed, the position of the number's sign, the insertion of spaces in printed output, and similar details.

The processor inserts descriptions of the necessary standard procedures into the program and transforms the program text so that it satisfies the syntax of the reference EPSILON language. When its work is finished, the processor passes the program to the ordinary EPSILON translator.

The auxiliary programs ensure the normal operation of the processor.

A few words about how procedures are recorded. To localize names in standard procedures, the following convention has been adopted: names used **only inside a procedure body** must consist of five characters; the first two are the Cyrillic letter **`й`**, and the remaining characters are digits. When a standard procedure is incorporated into the library, it is necessary to specify which names in its body should be replaced with standard names. This is performed by an auxiliary library-recording program, which also updates the library catalog.

To organize cooperative work, standard procedures are assigned scalars whose names begin with the letters **`СВ`** (*connection scalars*).

**[Printed p. 55]**

Some procedures, primarily **`СТРОКА` (LINE)**, **`ЧИСЛО` (NUMBER)**, and **`ТЕКСТ` (TEXT)**, prepare information for printing on the computer's output devices. For this purpose, a special list named **`КЛ`** (*клише*, approximately “printing template”) has been introduced. It accumulates the information intended for one line of the future printed document. Printing is controlled by the **`СТРОКА`** procedure.

Naturally, a Katun user must use the names **`СВ`** and **`КЛ`**, just like the names of standard procedures, **only in the sense indicated above**. A few words about the procedures themselves follow.

The **`ТЕКСТ` (TEXT)** procedure may take as its actual parameter either text expressed as a string (that is, enclosed in quotation marks), or a list element starting at which that text is stored in encoded form. The procedure prints text on the machine's output device—or, more precisely, **accumulates it in the `КЛ` list for subsequent printing**.

The **`ЧИСЛО` (NUMBER)** procedure prepares a number for printing on the machine's output device. It has **three parameters**: the first specifies the form in which the number is stored in machine memory; the second specifies the number's format on the output device; and the third contains the number itself.

The **`СТРОКА` (LINE)** procedure initiates printing control: the accumulated information is converted into the output device's character encoding, reproduced in the specified number of copies, placed according to the document's layout, and printed on the output device.

*The manual illustrates document layout with three horizontal dimensions (`A`, `B`, `C`) and three vertical dimensions (`D`, `E`, `F`). The shaded center region is the main printable area:*

```text
                    document width
        ┌──────────┬────────────────────┬─────────┐  ┐
        │          │                    │         │  │ D (top margin)
        │          ├────────────────────┤         │  ┘
        │          │////////////////////│         │  ┐
        │          │/ central content //│         │  │ E (central height)
        │          │////////////////////│         │  ┘
        │          ├────────────────────┤         │  ┐
        └──────────┴────────────────────┴─────────┘  ┘ F (bottom margin)
        <---- A ---><-------- B --------><--- C --->
         left width    central width     right width
```

*Diagram: schematic reconstruction of the figure on printed p. 55; not to scale.*

A document's layout can be specified using **`РАЗМЕТКА` (LAYOUT)**, which takes **six numbers** as parameters: the widths of the document's left margin, central part, and right margin, and the heights of its upper margin, central part, and lower margin. The document's contents are printed in the central field; the page number is placed in the lower field.

**[Printed p. 56]**

The **`КАНАЛ` (CHANNEL)** procedure selects the type of output device: **АЦПУ-1**, **АЦПУ-2**, or a **teletype**. If necessary, the range of supported output channels can be expanded.

The library contains other procedures besides those mentioned, but they will not be discussed here.

*End of §2. The next section (§3), «Пример: программа проверки совместимости пар символов», begins on the same printed page 56; it is not part of the Katun description and is not included in this extract.*

---

## Part II. Interface inventory (derived solely from the passage)

This table is an **informative index**, not a claim about complete signatures or calling conventions. The original passage prints procedure names but gives no call examples for these functions.

| EPSILON name | English gloss | Documented arguments | Documented behavior | Source |
|---|---|---|---|---|
| `ТЕКСТ` | TEXT | One actual parameter, either a quoted string or a list element pointing to encoded text | Adds text to the `КЛ` line buffer for later printing | p. 55 |
| `ЧИСЛО` | NUMBER | **Three**: storage representation; output format; number | Prepares a number for formatted output; can place signs/spaces | pp. 54–55 |
| `СТРОКА` | LINE | **Not stated**; number of copies is specified somehow | Converts buffered content to device encoding, arranges it on the page, and prints the selected number of copies | p. 55 |
| `РАЗМЕТКА` | LAYOUT | **Six numbers**: left/center/right widths, top/center/bottom heights | Defines printable area and margins; page number in bottom field | p. 55 |
| `КАНАЛ` | CHANNEL | **Not stated** | Chooses АЦПУ-1, АЦПУ-2, or teletype; extensible to more channels | p. 56 |
| `КЛ` | line cliché / buffer | **Not a procedure** | Special list accumulating one printable line | p. 55 |
| `СВ...` | connection scalars | **Not a procedure** | Names reserved for communication among standard procedures | pp. 54–55 |

### Boundaries of the evidence (important for an I/O design)

The source **does establish** (a) output staging in `КЛ`, (b) a separate operation for emitting a line, (c) a distinction between internal text and device encoding, (d) configurable document geometry and output channel, (e) literal strings as a Katun-specific source-language addition, and (f) automatic insertion of library dependencies at preprocessing time.

The source **does not specify** the formal signatures of `СТРОКА` or `КАНАЛ`; the grammar of `ЧИСЛО`'s format parameter; character encodings; line-buffer bounds; error or end-of-page handling; the meaning of the “specified number” of copies; whether the format parameters are measured in characters, columns, or other units; or the actual implementations of these procedures. These must not be silently inferred from this extract.

The archive described here is **Katun's library/index/call-dependency archive**, not necessarily the same thing as the BESM-6 magnetic-tape archive of EPSILON source programs mentioned in A. E. Khoperskov's 1970 paper.

---

## Part III. Russian original — transcribed §2

*Only line-end hyphenation and page layout were normalized. Technical names, the peculiar `й` naming convention, and the source's choice of terminology are preserved.*

### § 2. ПРОЦЕССОР «КАТУНЬ»

**[Стр. 53]**

На базе системы ЭПСИЛОН разработан процессор «Катунь», предназначенный в первую очередь для печати на выводных устройствах машин типа М-220 различной документации: таблиц, смет, ведомостей, балансовых отчетов и т. п. Однако сфера применения «Катуни» не ограничивается только этими задачами: пополнив ее библиотеку необходимыми стандартными процедурами, можно печатать графики функций, чертежи, отчеты с текстами задач и т. п.

Процессор «Катунь» включает в себя наряду с системой ЭПСИЛОН библиотеку специальных стандартных процедур, архив, собственно процессор (программу, обрабатывающую тексты входных ЭПСИЛОН-программ перед трансляцией) и вспомогательные программы.

**[Стр. 54]**

В библиотеку процессора можно включить любую стандартную процедуру.

Архив хранится вместе с библиотекой и состоит из списка имен стандартных процедур, каталога библиотеки и таблицы обращений к процедурам. В списке имен перечислены все имена стандартных процедур; пополняя библиотеку новой процедурой, следует занести в этот список имя новой процедуры. Каталог библиотеки хранит служебную информацию о каждой процедуре; его исправление или пополнение происходит автоматически при пополнении библиотеки. Некоторые стандартные процедуры могут иметь внутри себя обращение к другим стандартным процедурам. Для того чтобы упростить работу процессора, в архив введена еще таблица обращений, в которой для каждой процедуры указано, к каким стандартным процедурам имеется обращение из ее тела.

Язык «Катуни» имеет некоторые отличия от эталонного ЭПСИЛОН-языка. Во-первых, разрешено пользоваться стандартными процедурами, не включенными в библиотеку ЭПСИЛОН-системы (но включенными в библиотеку «Катуни»). Во-вторых, в качестве фактических параметров некоторых стандартных процедур могут использоваться строки — любые последовательности символов языка, заключенные в кавычки. Обычно в качестве строк фигурирует буквенный текст. И в-третьих, в стандартной процедуре ЧИСЛО можно указывать формат чисел, выводимых на печать; задавать положения знака числа, расставлять пробелы при печати и т. п.

Процессор вставляет в программу описания необходимых стандартных процедур и преобразует текст программы так, чтобы он удовлетворял синтаксису эталонного ЭПСИЛОН-языка. По окончании своей работы процессор передает программу обычному ЭПСИЛОН-транслятору.

Вспомогательные программы обеспечивают нормальное функционирование процессора.

Несколько слов о записи процедур. Для того чтобы локализовать имена стандартных процедур, принято следующее соглашение: имена, используемые только в теле процедуры, должны состоять из пяти символов: первые два — буква й, остальные — цифры. При включении стандартной процедуры в библиотеку необходимо указать, какие имена из ее тела следует заменить на стандартные. Это делает вспомогательная программа записи, одновременно происходит корректировка каталога библиотеки.

Для организации коллективной работы стандартным процедурам выделены скаляры, начинающиеся с букв СВ (скаляры связи).

**[Стр. 55]**

Часть процедур, в первую очередь СТРОКА, ЧИСЛО и ТЕКСТ, подготавливают информацию для печати на выводных устройствах машины. С этой целью введен специальный список КЛ (клише), в котором накапливается информация, предназначенная для одной строки будущего печатного документа. Управление печатью осуществляет процедура СТРОКА.

Конечно, пользователь «Катуни» должен употреблять имена СВ и КЛ так же, как имена стандартных процедур, только в указанном выше смысле. Несколько слов о самих процедурах.

Процедура ТЕКСТ в качестве фактического параметра может иметь либо текст, оформленный в виде строки (т. е. заключенный в кавычки), либо элемент списка, в котором, начиная с указанного элемента, этот текст хранится в закодированном виде. Процедура печатает текст на выводном устройстве машины (точнее, накапливает его для печати в списке КЛ).

Процедура ЧИСЛО служит для подготовки к печати числа на выводном устройстве машины. Процедура имеет три параметра: первый задает вид, в котором число хранится в памяти машины; второй указывает формат числа на выводном устройстве машины и третий параметр содержит само число.

Процедура СТРОКА включает управление печатью, накопленная информация переводится в кодировку выводного устройства, размножается в указанном числе экземпляров, размещается в соответствии с форматом документа и печатается на выводном устройстве.

*[На стр. 55 помещена схема формата документа с горизонтальными размерами A, B, C и вертикальными размерами D, E, F; центральная область заштрихована. Схематическая реконструкция — в английской части выше.]*

Формат документа можно задавать с помощью процедуры РАЗМЕТКА, имеющей своими параметрами 6 чисел: ширину левого поля документа, центральной части, правого поля, высоту верхнего поля, центральной части и нижнего поля. Содержимое документа печатается на центральном поле, номер страницы помещается в нижнем поле.

**[Стр. 56]**

Процедура КАНАЛ определяет вид выводного устройства: АЦПУ-1, АЦПУ-2 или телетайп. При необходимости набор обслуживаемых каналов вывода можно расширить.

Помимо указанных, библиотека имеет и другие процедуры, на которых мы не останавливаемся.

*Конец §2. Далее на стр. 56 начинается §3 («Пример: программа проверки совместимости пар символов»), не относящийся к описанию «Катуни».*
