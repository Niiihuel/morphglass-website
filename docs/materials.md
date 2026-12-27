title: Materials
group: Guidelines
summary: Blur for the content layer, and text that stays readable over it.
demo: Visual Effect

Glass is for controls. When a part of the content needs to stand apart from what is behind it, use a material: a blur that keeps some of the color of what it covers.

## Thickness

A thicker material gives more contrast. A thinner one keeps more of the context.

| Style | Use it for |
| --- | --- |
| `SystemUltraThinMaterial` | A caption over a photograph |
| `SystemThinMaterial` | A small panel with large text |
| `SystemMaterial` | Most panels |
| `SystemThickMaterial` | Small text, or a busy background |
| `SystemChromeMaterial` | The background of a bar of your own |

```cpp
const auto blur = BlurEffect::effectWithStyle(BlurEffectStyle::SystemMaterial);
auto panel = std::make_shared<VisualEffectView>(blur);
auto text = std::make_shared<VisualEffectView>(
    VibrancyEffect::effectForBlurEffect(blur, VibrancyEffectStyle::SecondaryLabel)
);
panel->contentView()->addSubview(text);
```

## Vibrancy

Vibrancy pulls the color of the background into the text, so it reads on any of them. Put the labels in the content view of the vibrancy.

::: guidelines
+ Choose by meaning: `Label` for what matters, `SecondaryLabel` for the rest.
+ Look at it over your brightest and your darkest content.
- Don't use the quaternary style on a thin material. It can't be read.
- Don't choose a material because of the color it has today. The content will change.
:::
