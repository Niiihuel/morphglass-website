title: Shapes & Gradients
gallery: Shapes & Gradients
api: Views/ShapeView/ShapeView.h Views/ShapeView/Shape.h Views/GradientView/GradientView.h Colors/Gradient.h
summary: Outlines with a fill and a stroke, and gradients of four kinds.

## Usage

```cpp
auto ring = ShapeView::create(Shape::circle(), std::nullopt);
ring->setStroke(Color::systemBlue());
ring->setStrokeStyle({.lineWidth = 8, .lineCap = lightmorph::path::LineCap::Round});
ring->setTrim(0, 0.7);
```

Everything animates: the shape's parameters, its paint, the stroke and the trim.

## Gradients

```cpp
auto dusk = GradientView::create(Gradient::linear(
    Gradient::evenly({Color::systemIndigo(), Color::systemPink(), Color::systemOrange()})
));
auto card = ShapeView::create(
    Shape::roundedRectangle(24),
    Gradient::radial(Gradient::evenly({Color::systemYellow(), Color::systemRed()}), 0, 120)
);
```

## A shape of your own

The builder gets the rectangle and the parameters, which can animate.

```cpp
const auto notch = Shape::custom("notch", [](lightmorph::Rect rect, const std::vector<double> &parameters) {
    lightmorph::Path path;
    path.moveToPoint({rect.origin.x, rect.origin.y});
    path.addLineToPoint({rect.origin.x + rect.size.width, rect.origin.y});
    path.addLineToPoint({rect.origin.x + rect.size.width / 2, rect.origin.y + parameters[0]});
    path.closeSubpath();
    return path;
}, {40});
```

::: guidelines
+ Prefer a shape to an image for anything geometric. It stays sharp at any scale.
- Don't redraw an animated shape by hand when `setTrim` or a parameter can do it.
:::
