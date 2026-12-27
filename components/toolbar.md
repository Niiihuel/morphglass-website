title: Toolbar
api: Views/Toolbar/Toolbar.h Views/BarButtonItem/BarButtonItem.h
summary: Actions for the current screen, on glass at its bottom edge.

## Usage

Spaces split the items into groups, and each group shares its glass.

```cpp
const auto symbol = [](const char *name) {
    auto item = std::make_shared<BarButtonItem>("", [] {});
    item->setImage(Image::systemNamed(name));
    return item;
};
auto bar = std::make_shared<Toolbar>();
bar->setItems({
    symbol("square.and.arrow.up"),
    BarButtonItem::flexibleSpace(),
    symbol("heart"),
    symbol("info.circle"),
    BarButtonItem::flexibleSpace(),
    symbol("trash"),
});
```

A navigation controller has one ready: `navigation->toolbar()` and `setToolbarHidden(false)`.

## Changing items

Animated, the glass of the old items flows into that of the new ones.

```cpp
auto bar = std::make_shared<Toolbar>();
bar->setItems({BarButtonItem::systemItem(BarButtonSystemItem::Trash)}, true);
```

::: guidelines
+ Group by meaning, and leave the destructive action by itself.
+ Use symbols people know. Give the rest a title.
- Don't mix a symbol and a title in the same group: they read as one button.
:::
