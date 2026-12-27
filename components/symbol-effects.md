title: Symbol Effects
api: Images/SymbolEffect.h Views/ImageView/ImageView.h
summary: Symbols that bounce, light up in turn, and turn into others.

## Usage

```cpp
auto wifi = std::make_shared<ImageView>(Image::systemNamed("wifi"));
wifi->addSymbolEffect(SymbolEffect::variableColor(), {.speed = 1.5});

auto bell = std::make_shared<ImageView>(Image::systemNamed("bell.fill"));
bell->addSymbolEffect(SymbolEffect::bounce(), {.repeatCount = 1});
```

Effects such as `pulse`, `breathe` and `variableColor` go on until `removeSymbolEffect`.

## Replacing

```cpp
auto player = std::make_shared<ImageView>(Image::systemNamed("play.fill"));
player->setSymbolImage(Image::systemNamed("pause.fill"), SymbolReplaceTransition::DownUp);
```

::: guidelines
+ Bounce once to confirm an action. Pulse while something is going on.
- Don't keep a symbol moving next to text people are reading.
:::
