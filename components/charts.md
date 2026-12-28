title: Charts
api: Charts/Chart.h Charts/ChartMark.h Charts/ChartAxis.h Charts/PlottableValue.h
summary: Draws bars, lines, areas, points and pies, with the axes, scales and legend that the data asks for.

## Usage

A chart takes a list of marks. Each mark says what it is and which values it stands for, and the chart works out the rest: the scales, the lines of the grid, the labels and their language.

```cpp
auto chart = Chart::create({
    {.x = {"Kind", "Cakes"}, .y = {"Sold", 34}},
    {.x = {"Kind", "Cookies"}, .y = {"Sold", 52}},
    {.x = {"Kind", "Pies"}, .y = {"Sold", 41}},
});
chart->setFrame({16, 120, 358, 240});
view->addSubview(chart);
```

A mark is a bar unless you say otherwise. A value is a number, a name or a date.

## Several series

Color the marks by a value, and each series gets its color and its place in the legend. Bars at the same place go one on the other.

```cpp
const std::vector<std::string> months{"Jan", "Feb", "Mar", "Apr"};
const std::vector<double> cakes{34, 52, 41, 78};
const std::vector<double> pies{20, 31, 44, 39};
std::vector<ChartMark> marks;
for (size_t month = 0; month < months.size(); ++month) {
    marks.push_back({
        .x = {"Month", months[month]}, .y = {"Sold", cakes[month]}, .foregroundStyleBy = {"Kind", "Cakes"}
    });
    marks.push_back({
        .x = {"Month", months[month]}, .y = {"Sold", pies[month]}, .foregroundStyleBy = {"Kind", "Pies"}
    });
}
auto chart = Chart::create(marks);
```

To put them side by side, give each mark a `positionBy` with the same value.

## Lines, areas and pies

Change the `kind`. The marks of a series make one line, in the order you give them, and marks of different kinds can share a chart.

```cpp
const std::vector<double> values{34, 52, 41, 78, 66, 93};
std::vector<ChartMark> marks;
for (size_t day = 0; day < values.size(); ++day) {
    marks.push_back({
        .kind = ChartMarkKind::Area,
        .x = {"Day", day},
        .y = {"Visits", values[day]},
        .interpolation = InterpolationMethod::monotone(),
        .opacity = 0.2
    });
    marks.push_back({
        .kind = ChartMarkKind::Line,
        .x = {"Day", day},
        .y = {"Visits", values[day]},
        .interpolation = InterpolationMethod::monotone()
    });
}
auto chart = Chart::create(marks);
```

A pie is made of sectors. With an inner radius it is a donut.

```cpp
auto pie = Chart::create({
    {.kind = ChartMarkKind::Sector,
     .angle = {"Share", 62},
     .innerRadius = MarkDimension::ratio(0.6),
     .angularInset = 1.5,
     .foregroundStyleBy = {"System", "Linux"},
     .cornerRadius = 5},
    {.kind = ChartMarkKind::Sector,
     .angle = {"Share", 38},
     .innerRadius = MarkDimension::ratio(0.6),
     .angularInset = 1.5,
     .foregroundStyleBy = {"System", "Windows"},
     .cornerRadius = 5},
});
```

## Changes

Set the new marks inside an animation. Every bar, point and corner of a line goes from where it was to where it is now, and the axis goes with them.

```cpp
auto chart = Chart::create({{.x = {"Kind", "Cakes"}, .y = {"Sold", 34}}});
View::animate(0.6, [&] {
    chart->setMarks({{.x = {"Kind", "Cakes"}, .y = {"Sold", 87}}});
});
```

If marks come and go, give each one an `identifier`, so that the chart knows which was which.

## Axes and scales

The chart chooses the values that its axes mark. To choose them yourself, give the axis its marks; an empty list hides it.

```cpp
auto chart = Chart::create({{.x = {"Hour", 8}, .y = {"Load", 0.4}}});
chart->setYScale({.domain = {0, 1}});
chart->setYAxis({{{
    .values = AxisMarkValues::every(0.25),
    .content = [](const AxisValue &value) {
        const int percent = static_cast<int>(*value.value.number() * 100);
        return AxisMark{
            .gridLine = AxisGridLine{}, .label = AxisValueLabel{.text = std::to_string(percent) + " %"}
        };
    }
}}});
```

## Choosing a value

A finger that stays on the plot, or the pointer over it, chooses a value. The chart tells you which, and you decide what to show.

```cpp
auto chart = Chart::create({{.x = {"Kind", "Cakes"}, .y = {"Sold", 34}}});
chart->setXSelectionHandler([](const Plottable &value) {
    if (const auto *name = value.category()) {
        std::printf("%s\n", name->c_str());
    }
});
```

There is one for ranges, and another for the angle of a pie.

## Long ones

With a visible domain the chart scrolls. Dates count in seconds, so this one shows three weeks at a time and stops where a week starts.

```cpp
const auto start = std::chrono::local_days(std::chrono::year(2026) / 1 / 1);
std::vector<ChartMark> marks;
for (int day = 0; day < 90; ++day) {
    marks.push_back({
        .x = {"Day", CalendarMoment(start + std::chrono::days(day)), CalendarUnit::Day},
        .y = {"Visits", 40 + day % 7 * 6}
    });
}
auto chart = Chart::create(marks);
chart->setXVisibleDomain(21 * 86400.0);
chart->setXScrollAlignment(CalendarUnit::Week);
```

::: guidelines
+ Say what the chart shows in a title above it: a chart has none of its own.
+ Give each value a name that means something. A screen reader says it.
+ Use bars to compare amounts, a line for what changes over time, and a pie only for a few parts of a whole.
- Don't tell series apart by color alone. Give lines a symbol as well with `symbolBy`.
- Don't cut the axis of a bar chart short of zero. The length of a bar is its value.
:::
