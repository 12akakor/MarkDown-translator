# MarkdownTranslator

A native Haiku Translation Kit add-on that turns Markdown documents into:

- **Be styled text (`STXT`)** for StyledEdit: headings, bold, italic,
  strikethrough, underlined links, colours, monospace code and tables.
- **Plain text (`TEXT`)** with the same rendered text and no styles.
- **HTML (`HTML`)** as a standalone UTF-8 document.

It is built for Haiku R1/beta6 and RenkuOS (a BeOS-like OS based on Linux).
The Markdown parser is [md4c](https://github.com/mity/md4c) v0.6.0 (MIT),
vendored in `third_party/md4c/`.

## Supported Markdown

CommonMark plus GitHub-style tables, strikethrough (`~~text~~`), task lists
and permissive autolinks. Raw HTML is ignored in text/styled output and
passed through in HTML output. Footnotes and admonitions are not enabled.

| Markdown | Text / STXT output |
| --- | --- |
| `# Heading` | Text on its own line, bold, larger size |
| `**bold**`, `*italic*` | Bold, italic |
| `~~gone~~` | Strikeout |
| `` `code` ``, fenced/indented blocks | Monospace |
| `> quote` | `> ` prefix, italic |
| `- item`, `1. item`, `- [x] done` | `• item`, `1. item`, `• [x] done` |
| `[text](url)` | `text (url)` with underlined link colour |
| `![alt](src)` | `[alt]` (or `[src]` when alt is empty) |
| Tables | Cells joined with a vertical bar, header bold |
| `---` | 40 dashes |

## Building and testing

On Haiku R1/beta6 (or RenkuOS):

```sh
pkgman install -y gcc make haiku_devel
make          # builds ./MarkdownTranslator and the test binaries
make test     # portable core/document tests + translator add-on test
```

On any other OS only the portable tests can be built and run:

```sh
make test     # builds and runs tests/core_test.cpp and tests/document_test.cpp
```

The document fixtures in `tests/documents/` hold Markdown inputs with golden
`.txt` and `.html` outputs. `document_test` verifies the portable renderer
against them before and after; on Haiku, `translator_test` also translates each
fixture through the add-on and checks TEXT, HTML and STXT/StyledEdit output
against the same golden files.

`make` without `test` refuses to build the add-on on non-Haiku systems.

## Installing

```sh
make install  # copies the add-on to ~/config/non-packaged/add-ons/translators
```

System-wide installs use `/boot/system/add-ons/translators/MarkdownTranslator`.
Restart applications that query the Translation Kit (StyledEdit, DataTranslations)
after installing. No reboot is needed.

## Usage

StyledEdit (or `BTranslationUtils::GetStyledText`) picks the translator
automatically when opening Markdown-like text. From a terminal:

```sh
translate README.md out.txt TEXT    # plain text
translate README.md out.stxt STXT   # styled text
translate README.md out.html HTML   # standalone HTML
translate --list                    # list translators and formats
```

The translator also appears in the DataTranslations preferences app under
**Markdown documents**.

## Packaging

On Haiku R1/beta6:

```sh
sh packaging/build-hpkg.sh
```

This produces `markdown_translator-0.1.0-1-<arch>.hpkg`, containing the
add-on, README, LICENSE and the md4c license.

## Layout

- `src/MarkdownCore.{h,cpp}` — portable Markdown to text/runs/HTML core.
- `src/MarkdownTranslator.{h,cpp}` — `BTranslator` add-on and STXT writer.
- `tests/core_test.cpp` — portable core checks.
- `tests/document_test.cpp` — golden-document before/after checks.
- `tests/documents/` — Markdown fixtures with expected `.txt` and `.html`.
- `tests/translator_test.cpp` — Haiku add-on, roster, STXT and fixture checks.
- `third_party/md4c/` — vendored md4c v0.6.0.

## License

MIT. See `LICENSE` and `third_party/md4c/LICENSE.md`.
