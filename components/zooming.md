title: Zooming
api: Views/ScrollView/ScrollView.h
summary: A scroll view that enlarges its content under two fingers.

## Usage

```cpp
class Zooms final : public ScrollViewDelegate {
    public:
    std::shared_ptr<View> viewForZooming(ScrollView &) override {
        return photo;
    }

    std::shared_ptr<View> photo = std::make_shared<ImageView>();
};

const auto zooms = std::make_shared<Zooms>();
auto scroll = std::make_shared<ScrollView>();
scroll->addSubview(zooms->photo);
scroll->setDelegate(zooms);
scroll->setMinimumZoomScale(1);
scroll->setMaximumZoomScale(4);
```

Two fingers zoom on a touch screen, and on a trackpad where the platform reports the pinch.

::: guidelines
+ Zoom to the tapped point on a double tap: `zoomToRect`.
- Don't let the content get smaller than the screen.
:::
