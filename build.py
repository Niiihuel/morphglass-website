#!/usr/bin/env python3
# Created by niihuel on 2026/12/26.
# Copyright (c) 2026 niihuel. All rights reserved.
"""Builds Morphglass's website into .build/Website, out of these pages and the library in Morphglass/.

    python3 build.py --app            # the gallery that the pages run, and the pages
    python3 build.py                  # only the pages
    python3 build.py --shots          # also photographs every component again, with Chromium
    python3 build.py --shots missing  # or only those without a picture
    python3 build.py --serve          # and serves them on http://127.0.0.1:8790

The components, their number and the version are those of the library. One without a page of its own gets a
short one. The build fails on a link that goes nowhere, and on a guide whose example is not the code that runs
beside it. check.py compiles the examples.
"""
import argparse
import functools
import hashlib
import html
import http.server
import importlib.util
import json
import re
import shutil
import subprocess
import sys
import threading
from pathlib import Path

import headers
import performance

SITE = Path(__file__).resolve().parent
LIBRARY = SITE / "Morphglass"
INCLUDE = LIBRARY / "include/Morphglass"
OUT = SITE / ".build/Website"
APP = SITE / ".build/App"
REPOSITORY = "https://github.com/Niiihuel/Morphglass"
SOURCE = f"{REPOSITORY}/blob/" + subprocess.run(
    ["git", "-C", LIBRARY, "rev-parse", "HEAD"], capture_output=True, text=True, check=True).stdout.strip()
VERSION = re.search(r"project\(Morphglass VERSION ([\d.]+)", (LIBRARY / "CMakeLists.txt").read_text())[1]

DOCS = ["introduction", "installation", "first-screen", "concepts", "platforms", "liquid-glass", "materials", "color",
        "typography", "layout", "motion", "input", "symbols", "accessibility"]


def catalog():
    """The gallery's sections: their titles, and the symbol and the components of each."""
    gallery = LIBRARY / "KitGallery/Darwin"
    names = re.findall(r'"([^"]+)"', re.search(
        r"> names = \{(.*?)\};", (gallery / "KitGallery/Gallery/GalleryScene.cpp").read_text(), re.S)[1])
    text = (gallery / "KitGalleryIOS/Gallery/GalleryListViewController.cpp").read_text()
    sections = re.findall(r'\{"([^"]+)",\s*"([^"]+)",\s*\{([\d,\s]+)\}\}', text)
    shown = sorted(int(at) for _, _, ids in sections for at in ids.split(","))
    assert shown == list(range(len(names))), "a component is in no section of the gallery, or in two"
    return names, {title: (symbol, [names[int(at)] for at in ids.split(",")]) for title, symbol, ids in sections}


NAMES, GROUPS = catalog()

ICONS = {
    "search": '<circle cx="8.5" cy="8.5" r="5.5"/><path d="m13 13 4 4"/>',
    "filter": '<path d="M3 6h14M6 10h8M8.5 14h3"/>',
    "menu": '<path d="M3 6h14M3 10h14M3 14h14"/>',
    "sun": '<circle cx="10" cy="10" r="3.4"/><path d="M10 2v1.6M10 16.4V18M2 10h1.6M16.4 10H18M4.3 4.3l1.2 1.2M14.5 14.5l1.2 1.2M15.7 4.3l-1.2 1.2M5.5 14.5l-1.2 1.2"/>',
    "moon": '<path d="M16.6 11.8A7 7 0 0 1 8.2 3.4a7 7 0 1 0 8.4 8.4z"/>',
    "previous": '<path d="m12 4-6 6 6 6"/>',
    "next": '<path d="m8 4 6 6-6 6"/>',
    "expand": '<path d="M12 3h5v5M17 3l-6 6M8 17H3v-5M3 17l6-6"/>',
    "do": '<path d="m4 10.5 4 4 8-9"/>',
    "dont": '<path d="m5 5 10 10M15 5 5 15"/>',
    "copy": '<rect x="7" y="7" width="10" height="10" rx="2.5"/><path d="M13 7V5.5A2.5 2.5 0 0 0 10.500 3h-5A2.500 2.500 0 0 0 3 5.500v5A2.500 2.500 0 0 0 5.500 13H7"/>',
}


def icon(name):
    return (f'<svg class="icon" viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="1.8" '
            f'stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">{ICONS[name]}</svg>')


def symbol(name):
    """A symbol of the library."""
    variants = json.loads((LIBRARY / f"Resources/Symbols/{name}.json").read_text())["variants"]
    drawn = next(each for each in variants if each["weight"] == "regular" and each["scale"] == "medium")
    width, height = drawn["contentSize"]
    paths = "".join(f'<path d="{layer["path"]}"/>' for layer in drawn["layers"])
    # All to the same scale, in the middle of the same square.
    side = 1.5
    return (f'<svg class="symbol" viewBox="{(width - side) / 2:.3f} {(height - side) / 2:.3f} {side} {side}" fill="currentColor" '
            # Their y axis points up.
            f'aria-hidden="true"><g transform="matrix(1 0 0 -1 0 {height})">{paths}</g></svg>')


# Code

KEYWORDS = set("""alignas auto bool break case catch char class const constexpr continue default delete do double else
enum explicit extern false final float for friend if inline int long mutable namespace new noexcept nullptr operator
override private protected public requires return short signed sizeof static static_cast struct switch template this
throw true try typedef typename uint32_t uint64_t uint8_t size_t union unsigned using virtual void volatile
while""".split())
CPP = re.compile(r"""(?P<c>//[^\n]*|/\*.*?\*/)|(?P<p>^\s*\#\w+)|(?P<s>"(?:[^"\\\n]|\\.)*"|<[\w/]+\.h>)|(?P<n>\b\d[\w.']*)|"""
                 r"""(?P<w>\b[A-Za-z_]\w*\b)(?P<call>(?=\s*\())?|(?P<o>.)""", re.S | re.M | re.X)


def cpp(code):
    out = []
    for match in CPP.finditer(code):
        text = html.escape(match.group(), quote=False)
        style = match.lastgroup if match.lastgroup in "cpsn" else None
        if match["w"]:
            word = match["w"]
            style = "k" if word in KEYWORDS else "t" if word[0].isupper() else "f" if match["call"] is not None else None
        out.append(f'<span class="{style}">{text}</span>' if style else text)
    return "".join(out)


def shell(code):
    return re.sub(r"(^|\s)(#[^\n]*)", r'\1<span class="c">\2</span>', html.escape(code, quote=False))


def block(code, language):
    painted = cpp(code) if language == "cpp" else shell(code)
    return (f'<div class="code"><button class="copy" type="button" aria-label="Copy">{icon("copy")}</button>'
            f'<pre tabindex="0"><code>{painted}</code></pre></div>')


# Markdown: what the pages here use, and nothing else.

def slug(text):
    return re.sub(r"[^a-z0-9]+", "-", re.sub(r"<[^>]+>|&\w+;", "", text).lower()).strip("-")


def inline(text):
    codes = []

    def keep(match):
        codes.append(f"<code>{html.escape(match[1], quote=False)}</code>")
        return f"\0{len(codes) - 1}\0"

    text = html.escape(re.sub(r"`([^`]+)`", keep, text), quote=False)
    text = re.sub(r'"([^"]*)"', r"“\1”", text).replace("'", "’")
    text = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", r'<a href="\2">\1</a>', text)
    text = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", text)
    return re.sub(r"\0(\d+)\0", lambda match: codes[int(match[1])], text)


def markdown(text):
    """Returns the HTML and the headings, as (level, id, text)."""
    out, headings, lines, i = [], [], text.split("\n"), 0

    def gather(test):
        nonlocal i
        start = i
        while i < len(lines) and test(lines[i]):
            i += 1
        return lines[start:i]

    while i < len(lines):
        line = lines[i]
        if not line.strip():
            i += 1
        elif line.startswith("```"):
            language = line[3:].split()[0] if line[3:].strip() else ""
            i += 1
            code = gather(lambda each: not each.startswith("```"))
            i += 1
            out.append(block("\n".join(code), language))
        elif match := re.match(r"(#{2,3}) (.+)", line):
            level, title = len(match[1]), inline(match[2])
            headings.append((level, slug(title), title))
            out.append(f'<h{level} id="{slug(title)}">{title}</h{level}>')
            i += 1
        elif line.startswith("::: guidelines"):
            i += 1
            rows = gather(lambda each: each != ":::")
            i += 1
            assert all(row[:2] in ("+ ", "- ") for row in rows), rows
            out.append('<div class="guidelines">')
            for sign, title, name in (("+ ", "Do", "do"), ("- ", "Don’t", "dont")):
                if items := [row[2:] for row in rows if row.startswith(sign)]:
                    # The heading says it already, so that an item can start with the verb.
                    items = [re.sub(r"^Don't (\w)", lambda m: m[1].upper(), each) if sign == "- " else each for each in items]
                    out.append(f'<div class="{name}"><p class="verdict">{title}</p><ul>')
                    out += [f"<li>{icon(name)}<span>{inline(each)}</span></li>" for each in items]
                    out.append("</ul></div>")
            out.append("</div>")
        elif line.startswith("|"):
            rows = [[inline(cell.strip()) for cell in row.strip("|").split("|")] for row in gather(lambda each: each.startswith("|"))]
            head = "".join(f'<th scope="col">{cell}</th>' for cell in rows[0])
            body = "".join("<tr>" + "".join(f"<td>{cell}</td>" for cell in row) + "</tr>" for row in rows[2:])
            out.append(f'<div class="table"><table><thead><tr>{head}</tr></thead><tbody>{body}</tbody></table></div>')
        elif line.startswith("- "):
            items = gather(lambda each: each.startswith("- "))
            out.append("<ul>" + "".join(f"<li>{inline(item[2:])}</li>" for item in items) + "</ul>")
        elif line.startswith("> "):
            quote = gather(lambda each: each.startswith(">"))
            out.append(f'<aside class="note">{inline(" ".join(each.lstrip("> ") for each in quote))}</aside>')
        else:
            paragraph = gather(lambda each: each.strip() and not re.match(r"```|#{2,3} |\||- |> |:::", each))
            assert paragraph, line
            out.append(f"<p>{inline(' '.join(paragraph))}</p>")
    return "\n".join(out), headings


class Page:
    def __init__(self, slug, section, text):
        self.slug, self.section = slug, section
        head, _, self.body = text.replace("{{count}}", str(len(NAMES))).replace("{{version}}", VERSION).partition("\n\n")
        self.meta = dict(line.split(": ", 1) for line in head.split("\n"))
        self.title, self.summary = self.meta["title"], self.meta["summary"]
        self.url = f"{section}/{self.slug}/"
        self.demo = self.meta.get("demo") or (self.meta.get("gallery", self.title) if section == "components" else None)
        self.group = self.meta["group"] if section == "docs" else next(
            (group for group, (_, names) in GROUPS.items() if self.demo in names), None)
        assert self.group, f"{self.slug}: the gallery has no {self.demo}"


def read_docs():
    assert {path.stem for path in SITE.glob("docs/*.md")} == set(DOCS)
    return [Page(name, "docs", (SITE / f"docs/{name}.md").read_text()) for name in DOCS]


# The summary of what the library has and nobody wrote about yet.
UNWRITTEN = "New in Morphglass. Its guide is still to be written."


def read_components():
    pages = [Page(path.stem, "components", path.read_text()) for path in SITE.glob("components/*.md")]
    pages += [Page(slug(name), "components", f"title: {name}\nsummary: {UNWRITTEN}\n\n")
              for name in NAMES if name not in {page.demo for page in pages}]
    return sorted(pages, key=lambda page: (list(GROUPS).index(page.group), page.title))


# API reference

def reference(page):
    out = []
    for at, path in enumerate(map(Path, page.meta.get("api", "").split())):
        source = f"{SOURCE}/include/Morphglass/{path}"
        types = [each for each in headers.parse((INCLUDE / path).read_text()) if each.members or each.comment]
        main = path.stem if any(each.name == path.stem for each in types) else types[0].name if types else None
        out.append(f'<p class="header"><code>#include "Morphglass/{path}"</code> <a href="{source}">Source</a></p>')
        for each in types:
            bases = f' <span class="bases">: {html.escape(each.bases)}</span>' if each.bases else ""
            out.append(f'<details{" open" if at == 0 and each.name == main else ""}><summary><span class="kind">{each.kind}</span> '
                       f"<code>{html.escape(each.name)}</code>{bases}</summary>")
            if each.comment:
                out.append(f"<p>{inline(each.comment)}</p>")
            if each.kind == "enum":
                values = "".join(f"<li><code>{html.escape(value.code)}</code>"
                                 f"{' ' + inline(value.comment) if value.comment else ''}</li>" for value in each.members)
                out.append(f'<ul class="values">{values}</ul>')
            else:
                out.append("<dl>")
                for member in each.members:
                    out.append(f"<dt><code>{cpp(member.code)}</code></dt>")
                    if member.comment:
                        out.append(f"<dd>{inline(member.comment)}</dd>")
                out.append("</dl>")
            out.append("</details>")
    return "\n".join(out)


# Templates

LOGO = ('<svg class="logo" viewBox="0 0 32 20" aria-hidden="true"><rect x="1" y="1" width="30" height="18" rx="9" '
        'fill="none" stroke="currentColor" stroke-width="2"/><circle cx="21.500" cy="10" r="5.500" fill="currentColor"/></svg>')


# The one that was chosen, before anything is drawn. It is light until then.
APPEARANCE = ('<script>try{var t=localStorage.getItem("theme");if(t=="dark"||t=="auto"&&matchMedia("(prefers-color-scheme: dark)").matches)'
              'document.documentElement.dataset.theme="dark"}catch(_){}</script>')
# What the menus of the bar have beside the sections of the components.
POPULAR = ["button", "tab-bar", "switch", "slider", "sheet", "navigation", "context-menu", "liquid-lens"]
PROJECT = [("GitHub", REPOSITORY), ("Roadmap", f"{SOURCE}/Documentation/Roadmap.md"),
           ("Lightmorph, the engine", "https://github.com/Niiihuel/Lightmorph"), ("License", f"{SOURCE}/LICENSE")]


def links(items):
    return "<ul>" + "".join(f'<li><a href="{html.escape(url)}">{html.escape(title)}</a></li>' for title, url in items) + "</ul>"


def directory():
    """The pages that the foot of every page lists."""
    def guides(group):
        return [(page.title, f"/{page.url}") for page in read_docs() if page.group == group]

    return {"start": guides("Get Started"), "guidelines": guides("Guidelines"),
            "sections": [(title, f"/components/#{slug(html.escape(title))}") for title in GROUPS]}


def guides(pages):
    return '<ul class="guides">' + "".join(
        f'<li><a href="/{page.url}">{html.escape(page.title)}<small>{html.escape(page.summary)}</small></a></li>' for page in pages) + "</ul>"


def shot(name):
    return (f'<span class="shot"><img class="light" src="/assets/tiles/{name}-light.webp" alt="" width="320" height="180" loading="lazy">'
            f'<img class="dark" src="/assets/tiles/{name}-dark.webp" alt="" width="320" height="180" loading="lazy"></span>')


def menu(name, title, url, current, *groups):
    """A link of the bar, and what it unfolds: groups of links, each under a title."""
    mark = ' aria-current="true"' if current else ""
    return (f'<li><a href="{url}"{mark}>{title}</a><button class="unfold" type="button" aria-expanded="false" '
            f'aria-controls="fly-{name}" aria-label="{title} menu">{icon("next")}</button><div class="fly" id="fly-{name}"><div>'
            + "".join(f"<div><h2>{heading}</h2>{content}</div>" for heading, content in groups) + "</div></div></li>")


def document(title, description, body, depth, kind, extra=""):
    root = "../" * depth or "./"
    lists = directory()
    pages = f'<button class="round menu" type="button" aria-label="Pages" aria-expanded="false">{symbol("sidebar.left")}</button>' \
        if kind in ("docs", "guidelines", "components") else ""
    docs, components = read_docs(), {page.slug: page for page in read_components()}
    start, design = ([page for page in docs if page.group == group] for group in ("Get Started", "Guidelines"))
    film = ('<ul class="pictures"><li><a href="/docs/introduction/#film"><span class="shot"><img src="/assets/film/cover.webp" alt="" '
            'width="720" height="405" loading="lazy"></span>Meet Morphglass, in two minutes</a></li></ul>')
    popular = '<ul class="pictures">' + "".join(
        f'<li><a href="/{components[name].url}">{shot(name)}{html.escape(components[name].title)}</a></li>' for name in POPULAR) + "</ul>"
    menus = (menu("start", "Get Started", "/docs/introduction/", kind == "docs",
                  ("Learn Morphglass", guides(start)), ("Project", links(PROJECT)), ("The film", film))
             + menu("components", "Components", "/components/", kind == "components",
                    ("Browse by purpose", links(lists["sections"]).replace("<ul>", "<ul class=large>")), ("Popular", popular))
             + menu("guidelines", "Guidelines", "/docs/liquid-glass/", kind == "guidelines",
                    ("Design", guides(design[:5])), ("Interaction", guides(design[5:])))
             + f'<li><a href="/performance/"{" aria-current=true" if kind == "performance" else ""}>Performance</a></li>')
    foot = "".join(f"<div><h2>{title}</h2>{links(items)}</div>" for title, items in (
        ("Get Started", lists["start"]), ("Components", lists["sections"]), ("Guidelines", lists["guidelines"]), ("Project", PROJECT)))
    looks = "".join(f'<label><input type="radio" name="appearance" value="{look.lower()}"><span>{look}</span></label>'
                    for look in ("Light", "Dark", "Auto"))
    sides = "".join(f'<label title="{name}"><input type="radio" name="side" value="{name.lower()}" aria-label="{name}"><span>{icon(drawn)}</span></label>'
                    for name, drawn in (("Light", "sun"), ("Dark", "moon")))
    page = f"""<!doctype html>
<html lang="en" data-root="{root}" class="{'landing' if kind == 'home' else 'reading'}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>{title}</title>
<meta name="description" content="{html.escape(description)}">
<meta name="color-scheme" content="light dark">
<meta property="og:title" content="{title}">
<meta property="og:description" content="{html.escape(description)}">
<link rel="icon" href="{root}assets/icon.svg" type="image/svg+xml">
<link rel="preload" href="{root}assets/fonts/inter-latin.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="{root}assets/site.css">
{APPEARANCE}
<script src="{root}assets/site.js" defer></script>
</head>
<body>
<a class="skip" href="#main">Skip to content</a>
<header class="bar"><div>
{pages}<a class="brand" href="{root}">{LOGO}Morphglass</a>
<nav aria-label="Main"><ul>{menus}<li><a href="{REPOSITORY}">GitHub</a></li></ul></nav>
<fieldset class="appearance" aria-label="Appearance" hidden>{sides}</fieldset>
<button class="round find" type="button" aria-label="Search">{icon("search")}</button>
<button class="round more" type="button" aria-label="Menu" aria-expanded="false">{icon("menu")}</button>
</div></header>
<div class="curtain"></div>
{body}
<footer><div>
<nav class="directory" aria-label="Directory">{foot}</nav>
<div class="notes">
<p>Based on <a href="https://github.com/ktiays/UiUi">UiUi</a> by ktiays. Symbols by <a href="https://phosphoricons.com">Phosphor</a>.</p>
<fieldset class="appearance" aria-label="Appearance" hidden>{looks}</fieldset>
</div>
<div class="legal">
<p>Copyright © 2026 ktiays and niihuel. Under the MIT License.</p>
<p>Not affiliated with, or endorsed by, Apple Inc. UIKit, iPhone, Mac, iOS and macOS are trademarks of Apple Inc., Windows is a trademark of Microsoft Corporation, Android is a trademark of Google LLC, and Linux is a trademark of Linus Torvalds.</p>
</div>
</div></footer>
<dialog class="palette" aria-label="Search">
<form method="dialog"><label>{icon("search")}<input type="search" placeholder="Search components and guides" autocomplete="off" spellcheck="false" aria-label="Search"></label></form>
<div class="results" role="listbox" aria-label="Results"></div>
</dialog>
</body>
</html>
"""
    # Links are written from the root, as /docs/…, so that the site can live in any directory.
    return re.sub(r'(href|src|data-src|srcset|poster)="/(?!/)', rf'\1="{root}', page)


def preview(name, picture, label, query=None):
    query = query or f"component={html.escape(name).replace(' ', '%20').replace('&amp;', '%26')}&amp;embed"
    return f"""<figure class="preview">
<div class="stage" data-src="/gallery/?backend=webgl&amp;{query}" data-title="{html.escape(label)}">
<img class="light" src="/assets/shots/{picture}-light.webp" alt="{html.escape(label)}" width="760" height="520">
<img class="dark" src="/assets/shots/{picture}-dark.webp" alt="" width="760" height="520" loading="lazy">
</div>
<figcaption><span>The component itself, running here. Play with it.</span><a href="/gallery/?{query.replace('&amp;embed', '')}">{icon("expand")}Open in the gallery</a></figcaption>
</figure>"""


# Cloudflare Pages gives no part of a file. Without one Safari does not play, and Chrome does not move to another moment, so
# they get it in pieces. Firefox plays it whole.
FILM = """<figure class="preview movie" id="film">
<video controls playsinline preload="none" poster="/assets/film/film.webp" width="2560" height="1440" aria-label="Meet Morphglass, a film with music and without speech">
<source src="/assets/film/film/film.m3u8" type="application/vnd.apple.mpegurl">
<source src="/assets/film/film.mp4" type='video/mp4; codecs="av01.0.12M.10, mp4a.40.2"'>
</video>
<figcaption><span>Meet Morphglass, in two minutes. The library drew every frame of it.</span></figcaption>
</figure>"""


def sidebar(pages, current):
    out = ['<nav class="sidebar" aria-label="Pages">']
    if pages[0].section == "components":
        mark = "" if current else ' aria-current="page"'
        out.append(f'<label class="filter" hidden>{icon("filter")}<input type="search" placeholder="Filter" autocomplete="off" '
                   f'spellcheck="false" aria-label="Filter the components"></label>'
                   f'<div><section><ul><li><a href="/components/"{mark}>Overview</a></li></ul></section>')
    else:
        out.append("<div>")
    for group in dict.fromkeys(page.group for page in pages):
        out.append(f"<section><h2>{html.escape(group)}</h2><ul>")
        for page in pages:
            if page.group == group:
                mark = ' aria-current="page"' if page is current else ""
                out.append(f'<li><a href="/{page.url}"{mark}>{html.escape(page.title)}</a></li>')
        out.append("</ul></section>")
    return "".join(out) + "</div></nav>"


def article(page, docs, components):
    siblings = components if page.section == "components" else docs
    body, headings = markdown(page.body)
    parts = [f"<h1>{html.escape(page.title)}</h1>", f'<p class="lead">{inline(page.summary)}</p>']
    if page.slug == "first-screen":
        parts.append(preview("Counter", "counter", "The counter this page builds", "scene=counter"))
    elif page.slug == "introduction":
        parts.append(FILM)
    elif page.demo:
        picture = next(each.slug for each in components if each.demo == page.demo)
        parts.append(preview(page.demo, picture, f"{page.demo}, running"))
    parts.append(body)
    if api := reference(page):
        headings.append((2, "api-reference", "API Reference"))
        parts.append(f'<section class="api"><h2 id="api-reference">API Reference</h2>{api}</section>')
    index = siblings.index(page)
    pager = "".join(
        f'<a class="{side}" href="/{siblings[at].url}">{icon(side)}<span>{html.escape(siblings[at].title)}</span></a>'
        for side, at in (("previous", index - 1), ("next", index + 1)) if 0 <= at < len(siblings))
    contents = "".join(f'<li class="level{level}"><a href="#{anchor}">{title}</a></li>' for level, anchor, title in headings)
    toc = f'<nav class="toc" aria-label="On this page"><h2>On This Page</h2><ul>{contents}</ul></nav>' if headings else ""
    kind = "guidelines" if page.group == "Guidelines" else page.section
    return document(f"{html.escape(page.title)} – Morphglass", page.summary, f"""<div class="layout">
{sidebar(siblings, page)}
<main id="main"><article>{"".join(parts)}</article><nav class="pager" aria-label="Previous and next">{pager}</nav></main>
{toc}
</div>""", 2, kind), headings


def overview(components):
    parts = ["<h1>Components</h1>", f'<p class="lead">{len(components)} of them, by what they are for. Each has a live preview, '
             "how to use it, and its reference.</p>"]
    for group in GROUPS:
        parts.append(f'<h2 id="{slug(html.escape(group))}">{html.escape(group)}</h2><ul class="thumbnails">')
        for page in components:
            if page.group == group:
                parts.append(f'<li><a href="/{page.url}">{shot(page.slug)}<strong>{html.escape(page.title)}</strong>'
                             f'{"" if page.summary == UNWRITTEN else html.escape(page.summary)}</a></li>')
        parts.append("</ul>")
    return document("Components – Morphglass", f"The {len(components)} components of Morphglass, live.",
                    f'<div class="layout wide">{sidebar(components, None)}<main id="main"><article>{"".join(parts)}</article></main></div>',
                    1, "components")


def landing(components):
    tiles = [f'<span><img class="light" src="/assets/tiles/{page.slug}-light.webp" alt="" width="320" height="180" loading="lazy">'
             f'<img class="dark" src="/assets/tiles/{page.slug}-dark.webp" alt="" width="320" height="180" loading="lazy"></span>'
             for page in components]
    # The film's last shot, in the middle of the wall.
    tiles.insert(31, '<span class="last-shot">' + "".join(
        f'<picture class="{look}"><source media="(max-width: 699px)" srcset="/assets/shots/film-22-phone-{look}.webp">'
        f'<img src="/assets/shots/film-22-{look}.webp" alt="" width="320" height="180" loading="lazy"></picture>'
        for look in ("light", "dark")) + "</span>")
    text = (SITE / "landing.html").read_text().replace("{{tiles}}", "".join(tiles))
    text = re.sub(r"\{\{icon (\w+)\}\}", lambda match: icon(match[1]), text)
    text = re.sub(r"\{\{(cpp|sh)\n(.*?)\}\}", lambda match: block(match[2].strip("\n"), match[1]), text, flags=re.S)
    text = text.replace("{{count}}", str(len(components))).replace("{{performance}}", performance.summary())
    assert "{{" not in text, re.search(r"\{\{.{0,40}", text, re.S)[0]
    return document("Morphglass: Liquid Glass for C++", "A C++20 interface library with Liquid Glass, for Linux, the web, "
                    "Android and Apple’s platforms.", text, 0, "home")


# Checks

def check(components):
    problems = []
    guide = (SITE / "docs/first-screen.md").read_text()
    ran = (SITE / "app/Counter/CounterController.h").read_text()
    if re.search(r"^class CounterController.*?^};", guide, re.S | re.M)[0] not in ran:
        problems.append("docs/first-screen.md and app/Counter/CounterController.h differ")
    pages = {path: path.read_text() for path in OUT.rglob("*.html") if "gallery" not in path.relative_to(OUT).parts}
    anchors = {path: set(re.findall(r'\bid="([^"]+)"', text)) for path, text in pages.items()}
    for path, text in pages.items():
        for link in re.findall(r'(?:href|src|data-src|srcset|poster)="([^"]+)"', text):
            # The other one is the base of 404.html.
            if re.match(r"https?:|/$", link):
                continue
            link, _, anchor = html.unescape(link).partition("#")
            target = (path.parent / link.partition("?")[0]).resolve() if link else path
            target = target / "index.html" if target.is_dir() else target
            if not target.exists() or (anchor and anchor not in anchors.get(target, ())):
                problems.append(f"{path.relative_to(OUT)}: {link}#{anchor} goes nowhere")
    return problems


def photograph(components, port, names):
    """The scenes and the components in both appearances, into assets/shots and assets/tiles."""
    base = f"http://127.0.0.1:{port}/gallery/?backend=webgl&appearance="
    scenes = [(page.slug, "component=" + page.demo.replace(" ", "%20").replace("&", "%26") + "&embed", 760, 520, 1) for page in components]
    scenes += [("counter", "scene=counter", 760, 520, 1)]
    # The film's shots, for while it loads and for who prefers no motion.
    for shot, at in enumerate((
            2.45, 3.42, 4.7, 5.4, 6.6, 7.65, 8.26, 9.3, 10.6, 11.6, 12.6, 13.4, 14.6, 15.56, 16.38, 17.72, 18.56, 19.5, 20.7, 21.84, 22), 2):
        scenes += [(f"film-{shot}", f"scene=film&at={at}", 1440, 900, 1.5), (f"film-{shot}-phone", f"scene=film&at={at}", 390, 844, 2)]
    # A finger takes the film to where it is.
    scenes = [(f"shots/{name}", *scene, 7000 if name.startswith("film") else 1700) for name, *scene in scenes]
    # An alert or a menu is as large as the window lets it, and a sheet and three columns need a wide one.
    room = lambda name: (912, 513, 640 / 912) if name in ("sheet", "split-view-controller") else (480, 270, 640 / 480)
    scenes += [(f"tiles/{page.slug}", "scene=tile&component=" + page.demo.replace(" ", "%20").replace("&", "%26"), *room(page.slug), 1500)
               for page in components]
    folder = SITE / ".build/shots"
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    shots = [{"url": f"{base}{look}&{query}", "out": str(folder / f"{name}-{look}.png"), "width": width, "height": height,
              "scale": scale, "draws": True, "wait": wait}
             for name, query, width, height, scale, wait in scenes for look in ("light", "dark")
             if not names or {name, *name.split("/")} & set(names)
             or "missing" in names and not (SITE / f"assets/{name}-{look}.webp").exists()]
    (folder / "shots.json").write_text(json.dumps(shots))
    if not shots:
        return
    result = subprocess.run(["node", SITE / "capture.mjs", folder / "shots.json", "6"])
    for kind in ("shots", "tiles"):
        (SITE / "assets" / kind).mkdir(exist_ok=True)
        if pictures := list(folder.glob(f"{kind}/*.png")):
            # ImageMagick 6, which Ubuntu has, comes without the first word.
            subprocess.run([*(["magick"] if shutil.which("magick") else []), "mogrify", "-format", "webp", "-quality", "82", "-path", SITE / "assets" / kind, *pictures], check=True)
    if result.returncode:
        sys.exit("Some pictures failed; see above.")


def build_app():
    """The library's web gallery with the scenes of app/, in WebGL 2, with the engine and the SDK that it fetches."""
    sys.path.insert(0, str(LIBRARY / "script/web"))
    specification = importlib.util.spec_from_file_location("web", LIBRARY / "script/web/build.py")
    web = importlib.util.module_from_spec(specification)
    specification.loader.exec_module(web)
    engine = LIBRARY / "External/Lightmorph"
    environment = web.ensure_sdk(engine, needs_webgpu=False, root=LIBRARY)
    if environment is None or web.build_gallery(APP, engine, environment, backend="webgl", root=SITE):
        sys.exit("The gallery did not build; see above.")


def build():
    docs, components = read_docs(), read_components()
    # The site takes the place of the last one when it is whole: a page may be open.
    fresh = OUT.with_name(OUT.name + ".new")
    shutil.rmtree(fresh, ignore_errors=True)
    shutil.copytree(SITE / "assets", fresh / "assets")
    (fresh / "gallery").mkdir()
    program = APP / "Morphglass/KitGalleryWebGL.js"
    if not program.exists():
        sys.exit("The gallery is not built. Build it with: python3 build.py --app")
    # The name changes with the program: a browser never keeps an old one, nor asks again for the same. With only a `?v=`, while a
    # new site spreads the server gives the old wasm to the new program, and the browser keeps it for a year.
    stamp = hashlib.sha256(program.with_suffix(".wasm").read_bytes() + program.read_bytes()).hexdigest()[:12]
    text, count = re.subn(r"KitGalleryWebGL\.wasm(\?v=\w+)?", f"KitGalleryWebGL.{stamp}.wasm", program.read_text())
    assert count == 1, "The program names its wasm in another way."
    (fresh / f"gallery/KitGalleryWebGL.{stamp}.js").write_text(text)
    shutil.copy(program.with_suffix(".wasm"), fresh / f"gallery/KitGalleryWebGL.{stamp}.wasm")
    # What its page of the video player plays, from the version that has it.
    for path in program.parent.glob("*.mp4"):
        shutil.copy(path, fresh / "gallery" / path.name)
    shell = (SITE / "app/shell.html").read_text()
    for old, new in (("@MORPHGLASS_WEB_HAS_WEBGPU@", "false"), ("@MORPHGLASS_WEB_HAS_WEBGL@", "true"),
                     ('"KitGalleryWebGL.js"', f'"KitGalleryWebGL.{stamp}.js"')):
        assert old in shell, old
        shell = shell.replace(old, new)
    (fresh / "gallery/index.html").write_text(shell)
    shutil.copy(SITE / "app/_headers", fresh / "_headers")
    search = []

    def write(url, text):
        path = fresh / url / "index.html"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    for page in docs + components:
        text, headings = article(page, docs, components)
        write(page.url, text)
        search.append({"title": page.title, "group": page.group, "url": page.url, "summary": re.sub(r"[`*]", "", page.summary),
                       "headings": [html.unescape(re.sub(r"<[^>]+>", "", title)) for _, _, title in headings if title != "API Reference"],
                       "types": re.findall(r"/(\w+)\.h", page.meta.get("api", ""))})
    write("components", overview(components))
    write("performance", document("Performance – Morphglass", "What a frame, a launch and a window at rest cost, measured.",
                                  performance.page(), 1, "performance"))
    search.append({"title": "Performance", "group": "Project", "url": "performance/", "summary": "What a frame, a launch and a window at rest cost.",
                   "headings": [], "types": []})
    write(".", landing(components))
    # It answers for any address, so its links begin at the root.
    lost = '<main id="main" class="lost"><h1>Not here.</h1><p class="intro">This page does not exist, or it has moved.</p>' \
        '<p><a class="action" href="./">Go to the beginning</a></p></main>'
    (fresh / "404.html").write_text(document("Page not found: Morphglass", "This page does not exist.", lost, 0, "")
                                    .replace("<head>", '<head>\n<base href="/">', 1))
    (fresh / "assets/search.json").write_text(json.dumps(search, ensure_ascii=False, separators=(",", ":")))
    shutil.rmtree(OUT, ignore_errors=True)
    fresh.rename(OUT)
    return docs, components


def self_check():
    text, headings = markdown("## A `b` & c\n\nSee [d](../e/) and **f**.\n\n- one\n- two\n\n| x |\n| --- |\n| `y` |")
    assert headings == [(2, "a-b-c", "A <code>b</code> &amp; c")]
    assert '<p>See <a href="../e/">d</a> and <strong>f</strong>.</p>' in text and "<td><code>y</code></td>" in text
    assert cpp('auto a = Foo::bar("x<y"); // z') == (
        '<span class="k">auto</span> a = <span class="t">Foo</span>::<span class="f">bar</span>(<span class="s">"x&lt;y"</span>); '
        '<span class="c">// z</span>')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--app", action="store_true")
    parser.add_argument("--serve", action="store_true")
    parser.add_argument("--shots", nargs="*", metavar="NAME", help="only these, only the shots, the tiles or the missing, or all")
    parser.add_argument("--port", type=int, default=8790)
    options = parser.parse_args()
    self_check()
    if options.app:
        build_app()
    docs, components = build()
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=OUT)
    if options.shots is not None:
        handler.func.log_message = lambda *_: None
        with http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler) as server:
            threading.Thread(target=server.serve_forever, daemon=True).start()
            photograph(components, server.server_port, options.shots)
            server.shutdown()
        build()
    if problems := check(components):
        sys.exit("\n".join(problems))
    print(f"{len(docs)} guides and {len(components)} components in {OUT}")
    if options.serve:
        print(f"http://127.0.0.1:{options.port}")
        http.server.ThreadingHTTPServer(("127.0.0.1", options.port), handler).serve_forever()


if __name__ == "__main__":
    main()
