title: Symbols
group: Guidelines
summary: Icons by name, which match the text next to them.
demo: Symbol Effects

Symbols are asked for by the names Apple's have, and drawn with [Phosphor](https://phosphoricons.com), an open set. None of Apple's drawings are included.

```cpp
const auto image = Image::systemNamed(
    "square.and.arrow.up",
    ImageSymbolConfiguration::withPointSize(20, ImageSymbolWeight::Medium)
);
auto icon = std::make_shared<ImageView>(image);
```

If a name isn't in the set, `systemNamed` returns null. Buttons and bars then show their title.

## Adding one

Name it in `Resources/System.json`, map it in `script/resources/import_phosphor.py`, and run the script. To use a set of your own, pass its directory in `MORPHGLASS_SYSTEM_SYMBOLS_DIR`.

::: guidelines
+ Match the weight of the text beside it.
+ Use the filled version for what is selected, and the outline for the rest.
+ Write a title when the symbol isn't one everybody knows.
- Don't export Apple's symbols to use them on other platforms. Their license doesn't allow it.
:::
