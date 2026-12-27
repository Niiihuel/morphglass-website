#!/usr/bin/env python3
# Created by niihuel on 2026/12/26.
# Copyright (c) 2026 niihuel. All rights reserved.
"""Compiles every C++ example of the website against Morphglass's headers, without linking.

    python3 check.py [page ...]

It needs a C++20 compiler (CXX, or clang++) and Lightmorph in Morphglass/External/Lightmorph. An example is the body of a function that
has a `view` and the `controller` that shows it, or a whole file in a ```cpp file block.
"""
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

SITE = Path(__file__).resolve().parent
ROOT = SITE / "Morphglass"
FENCE = re.compile(r"^```cpp( file)?\n(.*?)^```", re.S | re.M)
FLAGS = ["-std=c++20", f"-I{ROOT / 'include'}", f"-I{ROOT / 'External/Lightmorph/Source/Core'}", f"-I{ROOT / 'Typeset/include'}",
         f"-I{ROOT / 'External/Lightmorph/Source/Clipper2/include'}",
         f"-I{ROOT / 'Platform/SDL/include'}"]


def main():
    compiler = os.environ.get("CXX", "clang++")
    pages = [Path(page) for page in sys.argv[1:]] or sorted([*SITE.glob("components/*.md"), *SITE.glob("docs/*.md")])
    headers = sorted((ROOT / "include/Morphglass").rglob("*.h"))
    with tempfile.TemporaryDirectory() as directory:
        everything = Path(directory) / "Everything.h"
        everything.write_text("".join(f'#include "{path.relative_to(ROOT / "include")}"\n' for path in headers))
        subprocess.run([compiler, *FLAGS, "-x", "c++-header", everything, "-o", f"{everything}.pch"], check=True)

        def check(page):
            text = page.read_text()
            source = ["using namespace morphglass;"]
            for index, match in enumerate(FENCE.finditer(text)):
                line = text.count("\n", 0, match.start()) + 2
                location = f'#line {line} "{page}"'
                if match[1]:
                    source += [location, match[2]]
                    continue
                source += [
                    f"void example{index}([[maybe_unused]] const std::shared_ptr<View> &view, "
                    "[[maybe_unused]] const std::shared_ptr<ViewController> &controller) {",
                    location,
                    match[2] + "}",
                ]
            unit = Path(directory) / f"{page.parent.name}-{page.stem}.cpp"
            unit.write_text("\n".join(source) + "\n")
            result = subprocess.run(
                [compiler, *FLAGS, "-include-pch", f"{everything}.pch", "-fsyntax-only", "-Wall", "-Wno-missing-field-initializers",
                 "-Wno-unused-variable", "-Wno-unused-but-set-variable", "-Wno-unused-local-typedef", "-ferror-limit=5", unit],
                capture_output=True, text=True)
            return page, len(FENCE.findall(text)), result.returncode, result.stderr

        with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 4) // 2)) as pool:
            results = list(pool.map(check, pages))
    failed = [result for result in results if result[2]]
    for page, _, _, errors in failed:
        print(errors, file=sys.stderr)
    print(f"{sum(count for _, count, _, _ in results)} examples in {len(pages)} pages, {len(failed)} pages with errors")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
