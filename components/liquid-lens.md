title: Liquid Lens
api: Views/LiquidLens/LiquidLensView.h
summary: The drop of glass that switches, sliders and tab bars lift under the finger.

## Usage

Most apps never touch it: the controls own theirs. Use it directly for a control of your own that has a moving part.

```cpp
auto lens = std::make_shared<LiquidLensView>(LiquidLensStyle::Small);
lens->setFrame({0, 0, 240, 44});
lens->setLensGeometry({40, 22}, {37, 24}, {58, 38});
lens->setRestingBackgroundColor(Color::white());
lens->setLifted(true);
```

`setLensGeometry` takes the center, the size at rest and the size while lifted, in the lens view's coordinates. Set it as the finger moves, and the lens stretches with the speed.

## Content under the lens

The lens can draw its own version of what it covers, as the tab bar does to tint the tab below it.

```cpp
auto lens = std::make_shared<LiquidLensView>(LiquidLensStyle::Large);
auto tinted = std::make_shared<Label>();
tinted->setText("Search");
tinted->setTextColor(Color::systemBlue());
lens->setLiftedContent(tinted->layer());
lens->setWarpsContentBelow(true);
```

The lens holds that layer weakly. Keep it.

::: guidelines
+ Lift it when the touch starts and drop it when the touch ends.
- Don't leave a lens lifted. The glass says "you are holding this".
:::
