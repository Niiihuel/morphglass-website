title: Liquid Glass
group: Guidelines
summary: A layer for controls that floats over the content. What it is for, and when to leave it out.
demo: Visual Effect

Glass separates what you do from what you look at. Bars, buttons and menus float over the content in a layer of their own, and let it show through, so the content can use the whole window.

## Where it goes

Glass belongs to the controls and the navigation. Not to the content.

::: guidelines
+ Use it for bars, floating buttons, menus, sheets and players.
+ Let the content run under it, to the edges of the window.
- Don't put it on list rows, cards or backgrounds. If everything floats, nothing does.
- Don't put glass over glass. Inside a panel, use fills and vibrancy.
:::

The bars, the buttons in them, menus, popovers, sheets and alerts have their glass already. Before adding more, check that a component doesn't bring it.

## Two styles

| Style | How it looks | When to use it |
| --- | --- | --- |
| `Regular` | Blurs, and turns lighter or darker to keep its text readable | Almost always. Always with text |
| `Clear` | Lets the content through nearly as it is | Over photographs and video, with a few bold symbols |

```cpp
const auto glass = GlassEffect::effectWithStyle(GlassEffectStyle::Regular);
glass->setInteractive(true);
auto panel = std::make_shared<VisualEffectView>(glass);
panel->setCornerConfiguration(CornerConfiguration::capsule());
view->addSubview(panel);
```

With the clear style over bright content, put a dark layer of about 35% between the two.

## Glass that merges

Pieces close to one another should share a container. They are drawn together, look alike, and flow into one another when they move.

```cpp
auto container = std::make_shared<VisualEffectView>(GlassContainerEffect::effectWithSpacing(24));
for (const double x : {0.0, 60.0}) {
    auto piece = std::make_shared<VisualEffectView>(GlassEffect::effectWithStyle(GlassEffectStyle::Regular));
    piece->setFrame({x, 0, 48, 48});
    piece->setCornerConfiguration(CornerConfiguration::capsule());
    container->contentView()->addSubview(piece);
}
```

::: guidelines
+ Group the buttons that belong together, and leave space between groups.
+ Make pieces appear with `setGlassHidden`, which changes the glass and not its opacity.
- Don't fade glass with `setAlpha`. A half-transparent lens looks broken.
:::

## Color

A tint says that something matters. Keep it for the one action you want people to take.

::: guidelines
+ Tint the main button, and nothing else on the screen.
- Don't tint a bar with your brand. The color comes from the content under it.
:::

## Reading over it

Text that scrolls under a bar has to give way to the text in it. A [scroll edge effect](../../components/scroll-edge-effects/) softens the content there. Scroll views give one to the bars around them.
