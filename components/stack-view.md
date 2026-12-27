title: Stack View
api: Views/StackView/StackView.h
summary: Arranges views in a row or a column.

## Usage

```cpp
auto title = std::make_shared<Label>();
title->setText("Ana Torres");
auto detail = std::make_shared<Label>();
detail->setText("Online");
auto stack = StackView::create({title, detail});
stack->setAxis(Axis::Vertical);
stack->setAlignment(StackViewAlignment::Leading);
stack->setSpacing(4);
stack->setCustomSpacing(12, title);
```

A hidden view leaves its place to the others. Hide it within an animation and they move there.

| Distribution | What it does |
| --- | --- |
| `Fill` | Stretches the view that resists least |
| `FillEqually` | Makes all of them the same size |
| `FillProportionally` | Keeps the proportions of their own sizes |
| `EqualSpacing` | Puts the same space between them |
| `EqualCentering` | Puts the same distance between their centers |

::: guidelines
+ Nest rows in columns for forms and cards.
- Don't use a stack for hundreds of views. A list makes only those on screen.
:::
