title: Outline
api: Views/OutlineView/OutlineView.h
summary: A list whose rows open to show what is inside them.

## Usage

```cpp
auto outline = OutlineView::create({
    {.title = "Projects",
     .image = Image::systemNamed("folder"),
     .children = {{.title = "Website"}, {.title = "App", .badge = "4"}},
     .isExpanded = true},
    {.title = "Archive", .image = Image::systemNamed("archivebox")},
});
outline->setSelectionHandler([](const OutlineView::Path &path) { static_cast<void>(path); });
outline->setExpanded({1}, true, true);
```

A path is the position at each level: `{0, 1}` is "App".

::: guidelines
+ Remember what was open the next time.
- Don't go deeper than three or four levels. Let people search.
:::
