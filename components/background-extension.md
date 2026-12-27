title: Background Extension
api: Views/BackgroundExtensionView/BackgroundExtensionView.h
summary: Continues a picture under a sidebar by mirroring and blurring its edges.

## Usage

```cpp
auto photo = std::make_shared<ImageView>(Image::systemNamed("photo"));
auto header = BackgroundExtensionView::create(photo);
view->addSubview(header);
```

The picture stays inside the safe area, where all of it is seen. What the sidebar covers is filled with its reflection.

To place the picture yourself, for example to extend it only on one side, turn the automatic placement off.

```cpp
auto header = std::make_shared<BackgroundExtensionView>();
header->setAutomaticallyPlacesContentView(false);
```

::: guidelines
+ Use it for the large picture at the top of a page next to a sidebar.
- Don't extend a picture with text in it: the reflection repeats the text backwards.
:::
