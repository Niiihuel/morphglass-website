title: Scroll Transitions
api: Interactions/ScrollTransition/ScrollTransitionInteraction.h
summary: Views that change as they come into a scroll view and leave it.

## Usage

The phase goes from -1, before the view comes in, through 0, when it is in place, to 1.

```cpp
auto card = std::make_shared<View>();
card->addInteraction(ScrollTransitionInteraction::interactive([](View &view, double phase) {
    const double scale = 1 - 0.15 * std::abs(phase);
    view.setAlpha(1 - 0.6 * std::abs(phase));
    view.setTransform(lightmorph::Transform3D::scale(scale, scale));
}));
```

`interactive` follows the scrolling. `animated` runs an animation when the view passes a threshold.

::: guidelines
+ Leave the view as it is at phase 0. That is where people read it.
- Don't move text while it scrolls. Fade it at most.
:::
