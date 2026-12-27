title: Split View
api: Views/SplitView/SplitView.h
summary: Views side by side with a line between them that can be dragged.

## Usage

```cpp
auto files = std::make_shared<View>();
auto editor = std::make_shared<View>();
auto split = SplitView::create(Axis::Horizontal, {
    {.view = files, .minimumLength = 160, .maximumLength = 320, .length = 220},
    {.view = editor, .minimumLength = 300},
});
split->setResizeHandler([] { /* remember the lengths */ });
```

For the columns of an app, which hide and collapse in a narrow window, use a [Split View Controller](../split-view-controller/).

::: guidelines
+ Give each pane the smallest length at which it is still useful.
- Don't split a window in more than three.
:::
