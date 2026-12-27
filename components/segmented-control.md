title: Segmented Control
api: Views/SegmentedControl/SegmentedControl.h
summary: Chooses one of a few related options, all of them in view.

## Usage

```cpp
auto range = std::make_shared<SegmentedControl>();
range->setSegments({{"Day"}, {"Week"}, {"Month"}});
range->setSelectedSegmentIndex(0);
range->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const auto index = std::static_pointer_cast<SegmentedControl>(sender)->selectedSegmentIndex();
        static_cast<void>(index);
    },
    ControlEvent::ValueChanged
);
```

Dragging along the control lifts the selection into a lens that slides between the segments.

## Images, widths and momentary segments

```cpp
auto alignment = std::make_shared<SegmentedControl>();
alignment->setSegments({
    {.title = "", .image = Image::systemNamed("text.alignleft")},
    {.title = "", .image = Image::systemNamed("text.aligncenter")},
    {.title = "", .image = Image::systemNamed("text.alignright")},
});
alignment->setWidth(64, 0);
alignment->setSegmentEnabled(false, 2);

auto step = std::make_shared<SegmentedControl>();
step->setSegments({{"Back"}, {"Forward"}});
step->setMomentary(true);
```

::: guidelines
+ Keep to five segments or fewer, with titles of similar length.
+ Use titles or images in one control, not a mix of both.
- Don't navigate between the sections of an app with it. That is what a tab bar is for.
:::
