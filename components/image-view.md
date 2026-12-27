title: Image View
api: Views/ImageView/ImageView.h Images/Image.h Images/ImageConfiguration.h
summary: Shows a picture or a symbol, scaled as you say.

## Usage

```cpp
auto photo = std::make_shared<ImageView>(Image::fromFile("photo.jpg", 2));
photo->setContentGravity(lightmorph::ContentGravity::ResizeAspectFill);
photo->setClipsToBounds(true);
```

## Symbols

Symbols take the tint color and have the weight of the text beside them. They are drawn with [Phosphor](https://phosphoricons.com), under Apple's names.

```cpp
auto icon = std::make_shared<ImageView>(
    Image::systemNamed("heart.fill", ImageSymbolConfiguration::withPointSize(22, ImageSymbolWeight::Semibold))
);
icon->setTintColor(Color::systemPink());
```

::: guidelines
+ Use `ResizeAspectFill` with clipping for photographs in tiles, and `ResizeAspect` for pictures that must be seen whole.
- Don't scale a symbol through its frame. Ask for the point size.
:::
