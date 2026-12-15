#!/usr/bin/env python3
"""split_book.py: turn the raw Claude Docs markdown export into site-ready files.

Usage:   python3 tools/split_book.py RAW_EXPORT.md [OUTPUT_DIR]

Writes, inside OUTPUT_DIR (default: the repo root):
  LEMFS-book.md        the whole book, cleaned (byline fixed, stray blank lines gone)
  book/NN-slug.md      one file per part and chapter, each with YAML front matter
  book/chapters.json   the reading order, for a site's navigation

What "cleaned" means (nothing in a code block is ever touched):
  * the "date chip + mention chip" byline becomes a plain italic line
  * trailing spaces are removed and runs of blank lines collapse to one
  * picture placeholders ("[image]") are dropped with a warning; the export has no pictures
  * a single "# Title" line stays at the top of the full book only
"""
import json
import os
import re
import sys

FENCE = re.compile(r"^\s{0,3}(```|~~~)")
HEADING = re.compile(r"^(#{1,6}) +(.*?) *$")
# The docs export cannot carry pictures: it leaves a line like "## &#91;image\\]".
PLACEHOLDER = re.compile(r"^(#{1,6} +)?(&#91;|\[)image\\?\]\s*$")
BYLINE = re.compile(r"^([A-Z][a-z]{2} \d{1,2}, \d{4}) · @.*$")


def read_lines(path):
    with open(path, encoding="utf-8") as f:
        return f.read().replace("\r\n", "\n").split("\n")


def clean(lines):
    """Tidy prose lines; leave everything inside code fences exactly as it is."""
    out, in_fence, blank_run = [], False, 0
    for line in lines:
        if FENCE.match(line):
            in_fence = not in_fence
            blank_run = 0
            out.append(line.rstrip() if not in_fence else line.rstrip())
            continue
        if in_fence:
            out.append(line)
            continue
        if PLACEHOLDER.match(line):
            print("warning: dropped an image placeholder (pictures are not in the export)")
            continue
        m = BYLINE.match(line)
        if m:
            line = "*By JJ, Multiverse Enterprises. As of %s.*" % m.group(1)
        line = line.rstrip()
        if line == "":
            blank_run += 1
            if blank_run > 1:
                continue
        else:
            blank_run = 0
        out.append(line)
    return out


def slugify(title):
    m = re.match(r"Chapter (\d+): (.*)", title)
    if m:
        return "ch%02d-%s" % (int(m.group(1)), slugify(m.group(2)))
    m = re.match(r"Part (\d+)([A-Z]?): (.*)", title)
    if m:
        return "part-%s%s-%s" % (m.group(1), m.group(2).lower(), slugify(m.group(3)))
    s = re.sub(r"\(.*?\)", "", title)         # drop "(Start Here ...)" asides
    s = re.sub(r"[^A-Za-z0-9]+", "-", s).strip("-").lower()
    return s[:60].strip("-")


def kind_of(title):
    if re.match(r"Chapter \d+:", title):
        return "chapter"
    if re.match(r"Part \d+[A-Z]?:", title):
        return "part"
    return "front" if title == "Read Me First" else "other"


def split(lines):
    """Split at every top-level (#) or chapter-level (##) heading outside code."""
    sections, cur, in_fence = [], None, False
    for line in lines:
        if FENCE.match(line):
            in_fence = not in_fence
        m = None if in_fence else HEADING.match(line)
        if m and len(m.group(1)) <= 2:
            if cur:
                sections.append(cur)
            cur = {"level": len(m.group(1)), "title": m.group(2), "lines": [line]}
        elif cur:
            cur["lines"].append(line)
    if cur:
        sections.append(cur)
    return sections


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    raw = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "."
    lines = clean(read_lines(raw))

    with open(os.path.join(out, "LEMFS-book.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines).rstrip("\n") + "\n")

    # Drop the book title and the byline, then split.
    body_start = next(i for i, l in enumerate(lines) if l.startswith("## ") or l.startswith("# ") and i > 0)
    sections = split(lines[body_start:])

    book_dir = os.path.join(out, "book")
    os.makedirs(book_dir, exist_ok=True)
    for name in os.listdir(book_dir):               # regenerate cleanly
        if name.endswith(".md") or name == "chapters.json":
            os.remove(os.path.join(book_dir, name))

    part_no, manifest = None, []
    for order, sec in enumerate(sections):
        title = sec["title"]
        kind = kind_of(title)
        mp = re.match(r"Part (\d+)", title)
        if mp:
            part_no = int(mp.group(1))
        slug = "%02d-%s" % (order, slugify(title))
        front = [
            "---",
            'title: "%s"' % title.replace('"', "'"),
            "slug: %s" % slug,
            "kind: %s" % kind,
            "order: %d" % order,
        ]
        if part_no is not None and kind in ("chapter", "part"):
            front.append("part: %d" % part_no)
        front.append("---")
        body = sec["lines"][1:]                      # the file's own heading becomes the title
        text = "\n".join(front) + "\n\n# " + title + "\n" + "\n".join(body).rstrip("\n") + "\n"
        with open(os.path.join(book_dir, slug + ".md"), "w", encoding="utf-8") as f:
            f.write(text)
        manifest.append({"order": order, "slug": slug, "title": title, "kind": kind,
                         "file": "book/%s.md" % slug})

    with open(os.path.join(book_dir, "chapters.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
        f.write("\n")
    print("wrote LEMFS-book.md and %d files in book/" % len(manifest))


if __name__ == "__main__":
    main()
