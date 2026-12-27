title: Scroll View
api: Views/ScrollView/ScrollView.h
summary: Shows content larger than its frame, with momentum, bouncing, paging and zoom.

## Usage

```cpp
auto scroll = std::make_shared<ScrollView>();
auto content = std::make_shared<View>();
content->setFrame({0, 0, 390, 1600});
scroll->addSubview(content);
scroll->setContentSize({390, 1600});
scroll->setAlwaysBounceVertical(true);
```

## Pages

```cpp
auto pages = std::make_shared<ScrollView>();
pages->setPagingEnabled(true);
pages->setShowsHorizontalScrollIndicator(false);
```

## Following it

```cpp
class Follows final : public ScrollViewDelegate {
    public:
    void scrollViewDidScroll(ScrollView &scroll) override {
        const double offset = scroll.contentOffset().y;
        static_cast<void>(offset);
    }
};

const auto follows = std::make_shared<Follows>();
auto scroll = std::make_shared<ScrollView>();
scroll->setDelegate(follows);
```

::: guidelines
+ Let content run under the bars. The insets keep it reachable and the glass shows it.
- Don't scroll in both directions unless the content is a map or a picture.
- Don't put a scroll view in another one with the same direction.
:::
