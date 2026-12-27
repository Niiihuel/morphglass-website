title: Color
group: Guidelines
summary: Colors with a name for what they do, which adapt to the appearance.

## Use the semantic ones

They have a light and a dark version, and change by themselves.

| For | Color |
| --- | --- |
| Text | `label`, `secondaryLabel`, `tertiaryLabel`, `placeholderText` |
| Backgrounds | `systemBackground`, `secondarySystemBackground` |
| Grouped lists | `systemGroupedBackground`, `secondarySystemGroupedBackground` |
| Fills behind controls | `systemFill` to `quaternarySystemFill` |
| Lines | `separator`, `opaqueSeparator` |
| Accents | `systemBlue`, `systemGreen`, `systemRed` and the others |

```cpp
auto detail = std::make_shared<Label>();
detail->setTextColor(Color::secondaryLabel());
view->setBackgroundColor(Color::systemGroupedBackground());
```

## One accent

The tint color goes down from the window to every control. Set it once.

```cpp
view->setTintColor(Color::systemIndigo());
```

::: guidelines
+ Use the accent for what can be tapped and what is selected.
+ Give text a contrast of at least 4.5 to 1, or 3 to 1 if it is large.
- Don't say something with color alone. Add a symbol or a word.
- Don't use red for anything but destructive actions and errors.
:::

## Dark is not inverted

In the dark, depth comes from light: what is closer is lighter. The secondary and tertiary backgrounds do this. Check pictures and shadows, which often need a version of their own.
