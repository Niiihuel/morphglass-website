title: Visual Effect
api: Views/VisualEffectView/VisualEffectView.h VisualEffects/GlassEffect.h VisualEffects/GlassContainerEffect.h VisualEffects/BlurEffect.h VisualEffects/VibrancyEffect.h
summary: Liquid Glass, blurs and vibrancy over whatever is behind.

## Glass

Put the content in `contentView()` and give the view its corners.

```cpp
auto effect = GlassEffect::effectWithStyle(GlassEffectStyle::Regular);
effect->setInteractive(true);
auto glass = std::make_shared<VisualEffectView>(effect);
glass->setContinuousCornerRadius(24);
glass->contentView()->addSubview(std::make_shared<ImageView>(Image::systemNamed("heart")));
```

| Style | What it does | Use it |
| --- | --- | --- |
| `Regular` | Blurs what is behind and adapts its brightness | Nearly always |
| `Clear` | Lets everything through | Over photographs and video, with bold content on top |

## Glass that joins

Glass shapes inside a container are rendered together. Closer than `spacing`, they flow into one another, and the container samples its backdrop once.

```cpp
auto container = std::make_shared<VisualEffectView>(GlassContainerEffect::effectWithSpacing(20));
for (int i = 0; i < 3; ++i) {
    auto drop = std::make_shared<VisualEffectView>(GlassEffect::effectWithStyle(GlassEffectStyle::Regular));
    drop->setFrame({i * 60.0, 0, 48, 48});
    drop->setContinuousCornerRadius(24);
    container->contentView()->addSubview(drop);
}
```

## Blurs and vibrancy

Standard materials belong to the content layer. Vibrancy lets text and symbols take color from behind them.

```cpp
const auto blur = BlurEffect::effectWithStyle(BlurEffectStyle::SystemThinMaterial);
auto material = std::make_shared<VisualEffectView>(blur);
auto vibrancy = std::make_shared<VisualEffectView>(
    VibrancyEffect::effectForBlurEffect(blur, VibrancyEffectStyle::SecondaryLabel)
);
material->contentView()->addSubview(vibrancy);
```

::: guidelines
+ Keep glass for what floats over the content: bars, buttons and menus.
+ Put neighboring glass in one container. It looks better and costs less.
- Don't lay glass on glass.
- Don't use the clear style over text or a plain background.
:::
