title: Corners
api: Views/View/CornerConfiguration.h
summary: Rounds corners by a radius, as a capsule, or so that they follow their container.

## Usage

```cpp
auto card = std::make_shared<View>();
card->setCornerConfiguration(CornerConfiguration::corners(CornerRadius::fixed(24)));

auto badge = std::make_shared<View>();
badge->setCornerConfiguration(CornerConfiguration::capsule());
```

## Concentric corners

Two rounded rectangles, one inside the other, look right when their corners share a center. A concentric corner works its radius out from the container's and the distance to it.

```cpp
auto sheet = std::make_shared<View>();
sheet->setCornerConfiguration(CornerConfiguration::corners(CornerRadius::fixed(38)));
auto button = std::make_shared<View>();
button->setCornerConfiguration(CornerConfiguration::corners(CornerRadius::containerConcentric(8)));
sheet->addSubview(button);
```

The number is the smallest radius it takes, for when the view is far from the corner.

::: guidelines
+ Use capsules for controls people touch, and fixed or concentric corners for containers.
- Don't give a nested card the radius of its container. The gap between them gets thicker at the corners.
:::
