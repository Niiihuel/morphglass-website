title: Mesh Gradient
api: Views/MeshGradientView/MeshGradientView.h
summary: Blends colors between the points of a grid, and animates both.

## Usage

Points go from 0 to 1 and are listed by rows, with one color each.

```cpp
auto sky = MeshGradientView::create(
    3, 2,
    {{0, 0}, {0.5, 0}, {1, 0},
     {0, 1}, {0.5, 1}, {1, 1}},
    {Color::systemIndigo(), Color::systemBlue(), Color::systemTeal(),
     Color::systemPink(), Color::systemOrange(), Color::systemYellow()}
);
```

## Motion

```cpp
auto sky = MeshGradientView::create(
    2, 2, {{0, 0}, {1, 0}, {0, 1}, {1, 1}},
    {Color::systemIndigo(), Color::systemBlue(), Color::systemPink(), Color::systemOrange()}
);
sky->setAnimationDuration(3);
sky->setColors({Color::systemBlue(), Color::systemTeal(), Color::systemOrange(), Color::systemPink()}, true);
```

::: guidelines
+ Leave the points of the border on the border, or the background shows.
+ Use it behind glass: a rich backdrop is what makes the material visible.
- Don't set body text directly on it. The contrast changes from one word to the next.
:::
