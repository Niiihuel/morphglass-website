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

The library doesn't read the system's setting for reduced motion yet. If your platform tells you, replace movements with a short fade, and stop what repeats.
