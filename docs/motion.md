title: Motion
group: Guidelines
summary: Springs that keep their speed, and movement that explains something.
demo: Animators

## Springs first

A spring has no fixed end, so it can change its mind: a new animation starts from the position and the speed of the one before.

```cpp
auto card = std::make_shared<View>();
PropertyAnimator::run(Animation::smooth(), [card] { card->setCenter({160, 240}); });
```

| Animation | How it feels | Use it for |
| --- | --- | --- |
| `smooth` | No bounce | Most changes |
| `snappy` | A little bounce, quick | Controls and selections |
| `bouncy` | Clearly bounces | Something playful, seldom |
| `easeInOut` | Fixed duration | Fades and colors |

::: guidelines
+ Animate from where a thing was to where it is, so people don't have to look for it.
+ Follow the finger exactly while it drags, and give its speed to the spring when it lets go.
+ Keep what happens often under a third of a second.
- Don't animate what people didn't cause.
- Don't make them wait. Everything has to respond during the animation.
:::

## Less motion

The library reads the system's setting, and its pages, sheets, menus and glass stop travelling and growing. For what you animate yourself, look at the traits: replace a movement with a short fade, and stop what repeats.

```cpp
if (view->traitCollection().accessibilityReduceMotion) {
    view->setAlpha(1);
} else {
    View::animate(0.3, [&] { view->setAlpha(1); });
}
```
