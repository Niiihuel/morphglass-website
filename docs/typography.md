title: Typography
group: Guidelines
summary: Text styles that keep the hierarchy and follow the reader's size.
demo: Text

## Styles, not sizes

A style is a size, a weight and a line height that work together. They grow with the text size people choose.

| Style | Use it for |
| --- | --- |
| `LargeTitle` | The title of a main screen |
| `Title1` to `Title3` | Sections of the content |
| `Headline` | The title of a row or a card |
| `Body` | Text to read |
| `Subheadline`, `Footnote` | What goes with it |
| `Caption1`, `Caption2` | Labels of figures and dates |

```cpp
auto body = std::make_shared<Label>();
body->setFont(Font::preferredFont(FontTextStyle::Body));
body->setAdjustsFontForContentSizeCategory(true);
body->setNumberOfLines(0);
```

::: guidelines
+ Make differences with weight and color before size.
+ Try the screen with the largest accessibility size. Rows should grow, and columns become rows.
+ Keep lines of text to about 70 characters: `setLayoutMarginsFollowReadableWidth`.
- Don't write in capitals to stand out.
- Don't use more than three styles on a screen.
:::

## The typeface

`Font::systemFont` is the font of the system: San Francisco on Apple's, Roboto on Android, and Inter or Adwaita Sans on Linux if they are installed. Metrics differ, so don't count on a text having an exact width.
