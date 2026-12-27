title: Layout & Corners
group: Guidelines
summary: Safe areas, margins, sizes to touch, and corners that fit in one another.
demo: Corners

## Safe areas

The content goes to the edges of the window. What people need to read or touch stays inside the safe area, which bars and the display's corners make smaller.

```cpp
const EdgeInsets safe = view->safeAreaInsets();
const double top = safe.top + 16;
```

## Concentric corners

A rounded shape inside another looks right when both share a center: the inner radius is the outer one minus the space between them. Ask for that instead of a number.

```cpp
auto card = std::make_shared<View>();
card->setCornerConfiguration(CornerConfiguration::corners(CornerRadius::containerConcentric(8)));
```

The number is the smallest radius, for when the shape is far from the corner.

## Sizes

::: guidelines
+ Make everything that can be tapped at least 44 points in each direction, even if it looks smaller.
+ Leave 16 points at the sides on a phone, and 20 on a wider window.
+ Use capsules for controls that stand alone, and concentric corners inside containers.
- Don't make all the spaces equal. What goes together should be closer.
:::

## Narrow and wide

Lay out by the size class, not by the device. A window on a computer can be as narrow as a phone.

```cpp
const bool wide = view->traitCollection().horizontalSizeClass == UserInterfaceSizeClass::Regular;
```

A [Split View Controller](../../components/split-view-controller/) and a [Tab Bar Controller](../../components/tab-bar-controller/) adapt by themselves.
