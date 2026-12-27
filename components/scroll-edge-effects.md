title: Scroll Edge Effects
api: Views/ScrollView/ScrollEdgeEffect.h Interactions/ScrollEdgeElementContainerInteraction/ScrollEdgeElementContainerInteraction.h
summary: Fades content where it passes under floating controls.

## Usage

Bars do this by themselves. For your own bar over a scroll view, add the interaction to it.

```cpp
auto scroll = std::make_shared<ScrollView>();
auto controls = std::make_shared<View>();
controls->addInteraction(
    std::make_shared<ScrollEdgeElementContainerInteraction>(scroll, ScreenEdge::Bottom)
);
```

## Style

The soft effect fades and blurs. The hard one ends in a line, for bars with a lot of text.

```cpp
auto scroll = std::make_shared<ScrollView>();
scroll->topEdgeEffect().setStyle(ScrollEdgeEffectStyle::Hard);
scroll->bottomEdgeEffect().setHidden(true);
```

::: guidelines
+ Use one style per screen.
- Don't add it where nothing floats. It is there so controls stay legible, not as decoration.
- Don't put a colored background behind a bar as well.
:::
