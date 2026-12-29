# Created by niihuel on 2026/12/27.
# Copyright (c) 2026 niihuel. All rights reserved.
"""The page of the performance, drawn from what bench/measure.py wrote and from the library's roadmap.

Every metric is in the page: which one shows is a matter of radio buttons and of site.css. A computer sees the
library's own charts in their place (app/Performance), which read the same figures from `data-chart`."""
import html
import json
import statistics
from pathlib import Path

SITE = Path(__file__).resolve().parent
SOURCE = "https://github.com/Niiihuel/morphglass-website/blob/main/bench"
ROADMAP = "https://github.com/Niiihuel/Morphglass/blob/main/Documentation/Roadmap.md#performance-stage-8"
RESULTS = json.loads((SITE / "bench/results.json").read_text())
SCREEN = RESULTS["screen"]
MACHINE = f'Radeon 780M, {SCREEN["width"]} × {SCREEN["height"]} at {SCREEN["rate"]:.0f} Hz'
# From a picture to the next, in milliseconds.
INTERVAL = 1000 / SCREEN["rate"]
BINS = 8

MOVING = (("list", "A list of 10,000 rows, scrolling"), ("switches", "40 switches, turning"), ("segments", "Segmented control, sliding"))
# Of the roadmap: what is measured, before and now, and the unit.
EARLIER = (
    ("Animations", "Time of the processor for a frame. Lower is better.", (
        ("800 views that move", 23.6, .65, "ms"), ("50 views that move", .12, .04, "ms"), ("2,000 views that rest", 95, .8, "µs"))),
    ("Lists", "Millions of instructions for a frame of 10,000 rows that scroll. Lower is better.", (
        ("Rows of one height", 18.1, .57, "M"), ("A height for each row", 15.2, .59, "M"), ("Heights of the content", 12.0, .66, "M"))),
    ("Launch", "Seconds until the first frame, on an NVIDIA RTX 5060. Lower is better.", (
        ("Nothing cached", 2.82, .90, "s"), ("First of another app", 2.80, .33, "s"), ("Every one after", .34, .24, "s"))),
    ("Pointer", "A frame of a column that a mouse at 1,000 Hz drags. Lower is better.", (
        ("Instructions", 36, 12, "M"), ("Pixels drawn", 100, 55, "%"), ("Render passes", 52, 33, ""))),
)


def number(value):
    """Three figures at the most, as they are read."""
    return f"{value:.0f}" if value >= 100 or value == round(value) else f"{value:.1f}".removesuffix(".0") if value >= 10 else f"{value:.2f}"


def histogram(values, step, start, bins):
    """How many fall in each of the bins; the last one takes those beyond."""
    counts = [0] * bins
    for value in values:
        counts[max(0, min(bins - 1, int((value - start) / step)))] += 1
    return counts


def scale(*groups, bins=BINS):
    """The start and the step of the bins that these share: round, and with room for 98 of every 100."""
    everything = sorted(value for values in groups for value in values)
    low, high = everything[len(everything) // 100], everything[len(everything) * 98 // 100]
    for step in (.02, .05, .1, .2, .25, .5, 1, 2, 5, 10, 20, 25, 50, 100):
        start = int(low / step) * step
        if start + step * bins >= high:
            return start, step
    raise ValueError("a measurement is out of every scale")


def usual(values):
    """The median, and what 95 of every 100 are under."""
    return f"{number(statistics.median(values))} ms<small>95 % under {number(sorted(values)[len(values) * 95 // 100])}</small>"


def told(*parts):
    """A line for the scene of the charts, with a tab between its parts."""
    return "\t".join(str(part) for part in parts)


def segmented(name, options, label, extra=""):
    choices = "".join(f'<label><input type="radio" name="{name}" value="{at}"{" checked" if at == 0 else ""}><span>{html.escape(each)}</span></label>'
                      for at, each in enumerate(options))
    return f'<fieldset class="segmented{extra}" aria-label="{label}" style="--count:{len(options)}">{choices}</fieldset>'


def bars(values, start, step, unit, bins=BINS):
    """The drawing of how they spread, and the same for the scene."""
    counts, middle = histogram(values, step, start, bins), statistics.median(values)
    at = max(0, min(bins - 1, int((middle - start) / step)))
    drawn, lines = "", ["spread"]
    for index, count in enumerate(counts):
        share = 100 * count / len(values)
        tip, name = f"{share:.{0 if count == 0 or share >= 1 else 1}f} %", f'{start + step * index:g}{"+" if index == bins - 1 else ""}'
        drawn += f'<li class="{"here" if index == at else "" if count else "none"}" style="--part:{count / max(counts):.4f};--at:{index}"><i data-tip="{tip}"></i><b>{name}</b></li>'
        lines.append(told("bar", name, f"{share:.4f}", tip, "main" if index == at else ""))
    return f'<ol class="bars" role="img" aria-label="Median {number(middle)} {unit}, over {len(values)} samples">{drawn}</ol>', lines


def figure(title, value, unit, drawn=("", ["figure"])):
    """A column of a panel: its drawing, and its lines for the scene."""
    drawing, (kind, *lines) = drawn
    return (f'<div class="column"><h3>{html.escape(title)}</h3><p class="figure">{value}<small>{unit}</small></p>{drawing}</div>',
            [told("column", kind, title, value, unit), *lines])


def panel(name, title, intro, heads, metrics, tested, links):
    """A conclusion, what it is measured by, and how. A metric has its name, its caption, its columns, and its cells of the table
    or its own rows of it."""
    tabs = segmented(name, [metric["name"] for metric in metrics], f"What {name} is measured by") if len(metrics) > 1 else ""
    views = "".join(f'<div class="view" data-view="{at}"><div class="drawing"><div class="columns" style="--columns:{len(metric["columns"])}">{"".join(drawn for drawn, _ in metric["columns"])}</div>{metric["after"][0] if "after" in metric else ""}</div>'
                    f'<p class="legend"><span>{html.escape(metric["caption"])}</span><span>{html.escape(metric.get("machine", MACHINE))}</span></p></div>'
                    for at, metric in enumerate(metrics))
    chart = []
    for metric in metrics:
        chart += ["metric", "row", *(line for _, lines in metric["columns"] for line in lines)]
        if "after" in metric:
            chart += ["row", *metric["after"][1]]
    rows = "".join(
        f'<tr class="group"><th scope="rowgroup" colspan="{len(heads) + 1}">{html.escape(metric["name"])}</th></tr>{metric["rows"]}' if "rows" in metric else
        f'<tr><th scope="row">{html.escape(metric["name"])}</th>{"".join(f"<td>{cell}</td>" for cell in metric["cells"])}</tr>' for metric in metrics)
    head = f'<th scope="col"><span class="unseen">Measured</span></th>{"".join(f"""<th scope="col">{html.escape(each)}</th>""" for each in heads)}'
    how = "".join(f"<div><dt>{term}</dt><dd>{what}</dd></div>" for term, what in tested)
    return f"""<section class="panel" aria-labelledby="{name}">
<h2 id="{name}">{title}</h2>
<p class="intro">{intro}</p>
{tabs}
<div class="card charts" data-chart="{html.escape(chr(10).join(chart))}">{views}</div>
<div class="card figures"><div class="table"><table><thead><tr>{head}</tr></thead><tbody>{rows}</tbody></table></div></div>
<div class="sources"><details><summary>How it was measured</summary><dl>{how}</dl></details><p>{" ".join(f'<a href="{url}">{text}</a>' for text, url in links)}</p></div>
</section>"""


def smoothness():
    heads = [title for _, title in MOVING]
    taken = [RESULTS[name] for name, _ in MOVING]
    metrics = []
    for title, key, caption in (("Processor", "cpu", "Time of the processor for a frame, in milliseconds: the median, and how they spread. Lower is better."),
                                ("Graphics", "gpu", "Time of the graphics for a frame, in milliseconds: the median, and how they spread. Lower is better.")):
        middles = [statistics.median(each[key]) for each in taken]
        metrics.append({"name": title, "caption": caption, "cells": [usual(each[key]) for each in taken],
                        "columns": [figure(head, number(middle), "ms", bars(each[key], *scale(each[key]), "ms")) for head, middle, each in zip(heads, middles, taken)]})
    rates = [1000 * len(each["gaps"]) / sum(each["gaps"]) for each in taken]
    metrics.append({"name": "Frame rate", "caption": f"Frames in a second on a screen of {SCREEN['rate']:.0f} Hz, and the milliseconds from each to the next. Higher is better.",
                    "cells": [f"{rate:.0f} fps" for rate in rates],
                    "columns": [figure(head, f"{rate:.0f}", "fps", bars(each["gaps"], 0, 2, "ms")) for head, rate, each in zip(heads, rates, taken)]})
    most = max(statistics.median(each["cpu"]) for each in taken)
    return metrics, most


def meter(before, now, unit):
    """What it was and what it is, to the same scale."""
    part = now / before
    was, now_is = f"{number(before)} {unit}".strip(), f"{number(now)} {unit}".strip()
    return (f'<dl class="meter" style="--now:{part:.4f}"><div><dt>Before</dt><dd>{was}</dd></div><i class="was"></i>'
            f'<div class="is"><dt>Now</dt><dd>{now_is}</dd></div><i class="now"></i></dl>',
            ["change", told("bar", "Before", before, was, ""), told("bar", "Now", now, now_is, "main")])


def less(before, now):
    return f"−{100 * (1 - now / before):.0f}"


def middle_of(*path):
    values = RESULTS
    for key in path:
        values = values[key]
    return number(statistics.median(values))


def summary():
    """What the landing says of it."""
    return (f"A window is on screen in {middle_of('launch', 'later')} ms. A frame of a list that scrolls takes {middle_of('list', 'cpu')} ms of the processor, "
            "and at rest nothing runs. Measured on one laptop with Linux.")


def page():
    data = (("Data", f"{SOURCE}/results.json"), ("Procedure", f"{SOURCE}/measure.py"))
    parts = []

    metrics, most = smoothness()
    count = sum(len(RESULTS[name]["cpu"]) for name, _ in MOVING)
    late = sum(gap > 1.5 * INTERVAL for name, _ in MOVING for gap in RESULTS[name]["gaps"])
    parts.append(panel(
        "smoothness", f"A frame takes {number(most)} of its {INTERVAL:.1f} ms",
        "What the processor spends on the busiest of these three, on a screen that asks for " f"{SCREEN['rate']:.0f} a second.",
        [title for _, title in MOVING], metrics, (
            ("Frames", f"{count:,}, in three runs of each. {late or 'None'} came late"),
            ("Window", f'{SCREEN["width"] // 2:,} × {SCREEN["height"] // 2} points, at twice the density'),
            ("Processor", "What the library does for a frame, from its layout to the commands of the graphics"),
            ("Build", "Morphglass 0.0.4, Release, with Clang"),
            ("Machine", "A laptop with a Ryzen 9 270 and its integrated graphics, on Linux and plugged in")), data))

    rest, still = RESULTS["rest"], RESULTS["rest"]["still"]
    drawn, busiest = rest["drawn"], max(rest["drawn"])
    busy = f'{still["cpu_ms"] / still["seconds"] / 10:.3f}'.rstrip("0").rstrip(".")
    names = [f'{frames} frame{"" if frames == 1 else "s"}' for frames in drawn]
    strip = "".join(f'<li class="{"" if frames else "none"}" style="--part:{frames / busiest:.4f};--at:{at}"><i data-tip="{name}"></i></li>' for at, (frames, name) in enumerate(zip(drawn, names)))
    told_strip = [told("column", "time", "", "", ""), *(told("bar", f"{at / 4:g} s", frames, name, "main") for at, (frames, name) in enumerate(zip(drawn, names))),
                  *(told("moment", "A switch turns", second) for second in rest["turns"])]
    marks = "".join(f'<span style="--at:{4 * second}">A switch turns</span>' for second in rest["turns"])
    parts.append(panel(
        "rest", "At rest, nothing runs", "It draws while something moves, and then it stops. This is a window for ten seconds.",
        ["Processor", "Wakeups", "Frames"], [{"name": "At rest", "caption": "Frames drawn in every quarter of a second.",
          "cells": [f"{busy} %", f'{still["wakeups"] / still["seconds"]:.1f} a second', still["frames"]],
          "columns": [figure("Processor", busy, "%"),
                      figure("Wakeups", f'{still["wakeups"] / still["seconds"]:.1f}', "a second"),
                      figure("Frames", still["frames"], "")],
          "after": (f'<div class="strip"><ol class="bars" role="img" aria-label="Frames only where a switch turns, and none between">{strip}</ol><p aria-hidden="true">{marks}</p></div>', told_strip)}],
        (("Window", "One switch, that a timer turns every four seconds"), ("At rest", f'{still["seconds"]} seconds of the same window, untouched'),
         ("Processor", "Of one core, with all of its threads"), ("Single frames", "Two seconds after the last movement, the library gives back the memory that it took")), data))

    launch = RESULTS["launch"]
    later, first = (statistics.median(launch[key]) for key in ("later", "first"))
    start, step = scale(*launch.values(), bins=12)
    parts.append(panel(
        "launch", f"On screen in {number(later)} ms", f"From the start of the program to its first frame. The very first time, {number(first)} ms.",
        ["Every launch", "The very first"], [{"name": "First frame", "cells": [usual(launch["later"]), usual(launch["first"])],
          "caption": "Milliseconds until the first frame is handed over: the median, and how they spread. Lower is better.",
          "columns": [figure("Every launch", number(later), "ms", bars(launch["later"], start, step, "ms", 12)),
                      figure("The very first, with nothing cached", number(first), "ms", bars(launch["first"], start, step, "ms", 12))]}],
        (("Launches", f'{len(launch["later"])} of each'), ("The very first", "Without the pipelines that the library and the driver keep between launches"),
         ("Memory", "The program had been read from the disk before")), data))

    metrics = []
    for title, caption, rows in EARLIER:
        metrics.append({"name": title, "caption": caption, "machine": "",
                        "rows": "".join(f'<tr><th scope="row">{html.escape(name)}</th><td>{number(before)} {unit}</td><td>{number(now)} {unit}</td><td>{less(before, now)} %</td></tr>'
                                        for name, before, now, unit in rows),
                        "columns": [figure(name, less(before, now), "%", meter(before, now, unit)) for name, before, now, unit in rows]})
    parts.append(panel(
        "earlier", "It keeps getting lighter", "What the work on the library has taken away so far.",
        ["Before", "Now", "Change"], metrics, (("Before", "The library just before each of these changes"), ("Taken", "By the library's own benchmarks, on the same laptop, while each change was made")),
        (("Every change", ROADMAP),)))

    view = segmented("view", ("Charts", "Table"), "Show as", " views")
    return f"""<main id="main" class="performance">
<header><h1>Performance</h1>{view}</header>
{"".join(parts)}
<p class="aside">Everything here is from one laptop. There are no figures yet for phones, the Mac, Windows or the web.</p>
</main>"""
