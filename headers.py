# Created by niihuel on 2026/12/26.
# Copyright (c) 2026 niihuel. All rights reserved.
"""Reads the public types of Morphglass's headers, with their comments, for the website's API reference.

It is no C++ parser: it relies on the headers being formatted by clang-format, with `//` comments above what
they describe. Types in `detail` namespaces, private members and overrides are left out.
"""
import re
from dataclasses import dataclass, field


@dataclass
class Member:
    kind: str  # method, field, value or type
    code: str
    comment: str = ""


@dataclass
class Type:
    kind: str  # class, struct or enum
    name: str
    bases: str = ""
    comment: str = ""
    members: list = field(default_factory=list)


TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|#[^\n]*(?:\\\n[^\n]*)*|\n|.', re.S)
HEAD = re.compile(
    r"^(?:template\s*<.*?>\s*)?(?P<kind>class|struct|enum class|enum)\s+(?P<name>\w+)(?:\s+final)?\s*(?::(?!:)\s*(?P<bases>.*))?$",
    re.S,
)


def statements(text):
    """Yields (comment, head, body) for what is at the top level of `text`. A body is what braces hold."""
    comment, head, body, depth, blank = [], "", None, 0, 0
    for match in TOKEN.finditer(text):
        token = match.group()
        if depth:
            depth += (token == "{") - (token == "}")
            if depth:
                body += token
            continue
        if token.startswith("//"):
            if not head.strip():
                comment.append(token.lstrip("/").strip())
                blank = 0
            continue
        if token.startswith(("/*", "#")):
            continue
        if token == "\n":
            blank += 1
            # A comment apart from what follows describes the section, or nothing.
            if blank > 1 and not head.strip():
                comment = []
            head += " "
            continue
        if not token.isspace():
            blank = 0
        if token == "{" and head.count("(") == head.count(")"):
            body, depth = "", 1
        elif token == ";" and head.count("(") == head.count(")"):
            yield " ".join(comment), " ".join(head.split()), body
            comment, head, body = [], "", None
        elif token == ":" and head.strip() in ("public", "protected", "private"):
            yield "", head.strip() + ":", None
            comment, head = [], ""
        else:
            # The body of a function ends its declaration without a semicolon.
            if body is not None and not token.isspace() and is_definition(head):
                yield " ".join(comment), " ".join(head.split()), body
                comment, head, body = [], "", None
            head += token
    if body is not None:
        yield " ".join(comment), " ".join(head.split()), body


def is_definition(head):
    return head.lstrip().startswith("namespace") or (")" in head and "=" not in head.split(")")[-1])


def signature(head):
    head = re.sub(r"\)\s*:\s*\w+[({].*$", ")", head)  # A constructor's initializers.
    head = re.sub(r"^(virtual|inline|explicit)\s+", "", head)
    head = re.sub(r"\(\s+", "(", re.sub(r"\s+\)", ")", head))
    return head


def parse_type(comment, match, body):
    kind = match["kind"].split()[0]
    result = Type(kind, match["name"], re.sub(r"\bpublic\s+", "", match["bases"] or "").strip(), comment)
    if kind == "enum":
        result.members = enum_values(body)
        return result, []
    access, nested = "private" if kind == "class" else "public", []
    for note, head, inner in statements(body):
        if head.endswith(":") and head[:-1] in ("public", "protected", "private"):
            access = head[:-1]
            continue
        if access != "public" or not head or "= delete" in head or re.search(r"\boverride\b|\bfinal\b", head):
            continue
        if head.startswith(("friend ", "~", "virtual ~", "static_assert")) or "operator" in head or "ForTesting" in head:
            continue
        inside = HEAD.match(head)
        if inside:
            if inner is not None:
                type_, deeper = parse_type(note, inside, inner)
                type_.name = f"{result.name}::{type_.name}"
                nested += [type_, *deeper]
            continue
        code = signature(head)
        if code.startswith("using "):
            result.members.append(Member("type", code, note))
        elif "(" in re.sub(r"<.*?>", "", code.split("=")[0]) and not re.match(r"[\w:<>, ]*std::function<[^=]*> \w+$", code):
            result.members.append(Member("method", code, note))
        elif not code.endswith("_"):
            if inner is not None:
                code += " " * code.endswith("=")
                code += f"{{{inner.strip()}}}" if len(inner) < 40 and "\n" not in inner else "{…}"
            result.members.append(Member("field", code, note))
    return result, nested


def enum_values(body):
    values, comment = [], []
    for line in body.replace(",", ",\n").splitlines() if "//" not in body else body.splitlines():
        line, _, trailing = line.strip().partition("//")
        if not line:
            if trailing:
                comment.append(trailing.strip("/ "))
            continue
        for value in filter(None, (part.strip() for part in line.split(","))):
            values.append(Member("value", value, " ".join(comment + ([trailing.strip()] if trailing else []))))
            comment = []
    return values


def parse(text):
    """The public types of a header, in order."""
    types = []
    for comment, head, body in statements(text):
        if body is None:
            continue
        if head.startswith("namespace"):
            if "detail" not in head:
                types += parse(body)
            continue
        match = HEAD.match(head)
        if match:
            type_, nested = parse_type(comment, match, body)
            types += [type_, *nested]
    return types
