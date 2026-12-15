# LEMFS

Scripts and the book for "Linux Even More From Scratch".
The book's source of truth is a Claude Doc; this repo holds exports of it.

## What is here

| Path | What it is |
| --- | --- |
| `book/NN-slug.md` | One file per part or chapter, with YAML front matter (`title`, `slug`, `kind`, `order`, `part`). Code blocks are untouched. |
| `book/chapters.json` | Reading order for site navigation: `order`, `slug`, `title`, `kind`, `file`. |
| `LEMFS-book.md` | The whole book in one file (same cleaned text). |
| `chNN-R.sh` | The latest revision of each chapter's build script (for example `ch27-3.sh`). |
| `tools/split_book.py` | Rebuilds `LEMFS-book.md` and `book/` from a raw Claude Docs markdown export. |

Rebuild after a new export: `python3 tools/split_book.py RAW_EXPORT.md .`

Fetch one script: `wget https://raw.githubusercontent.com/JJtmc1234/LEMFS/main/ch27-3.sh`

## Notes for a site

- Reading order is `chapters.json` order: Read Me First, Part 0, Part 1 and its chapters, and so on.
- `kind` is `front`, `part` or `chapter`. Part files hold only the part's introduction.
- The first paragraph of "Read Me First" says "skip to §0.0 ... halfway down the page"; on a split site that should link to the Part 0 page.
- The doc's byline chips (date and author) became one italic line at the top of `LEMFS-book.md`.
