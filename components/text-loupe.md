title: Text Loupe
api: Interactions/TextLoupeSession/TextLoupeSession.h
summary: Enlarges what the finger covers, in a drop of glass above it.

## Usage

Text fields and text views have it. For a view that draws its own text, run a session while the finger moves.

```cpp
if (const auto loupe = TextLoupeSession::begin({80, 24}, view)) {
    loupe->moveTo({96, 24}, lightmorph::Rect{95, 14, 2, 20}, true);
    loupe->invalidate();
}
```

With the rectangle of the caret, the loupe follows its line instead of the finger.

::: guidelines
+ Start it once the long press is recognized, and end it when the finger lifts.
- Don't use it as a magnifying glass for pictures. Zoom them.
:::
