title: Canvas & Timeline
gallery: Canvas & Timeline
api: Views/Canvas/Canvas.h Views/TimelineView/TimelineView.h
summary: Drawing by code, and views that follow the clock.

## Canvas

```cpp
auto chart = Canvas::create([](GraphicsContext &context, lightmorph::Size size) {
    for (int i = 0; i < 7; ++i) {
        const double height = size.height * (0.3 + 0.1 * i);
        const lightmorph::Rect bar{i * 24.0, size.height - height, 16, height};
        context.fill(lightmorph::Path::roundedRectangle(bar, 4), Color::systemBlue());
    }
});
chart->setNeedsDisplay();
```

## Timeline

It calls you on a schedule, and stops while it is not on screen.

```cpp
auto time = std::make_shared<Label>();
auto clock = TimelineView::create(
    TimelineSchedule::everyMinute(), time,
    [weak = std::weak_ptr(time)](TimelineView::Date) {
        if (const auto label = weak.lock()) {
            label->setText("10:42");
        }
    }
);
```

::: guidelines
+ Use the slowest schedule that looks right: a clock without seconds needs one update per minute.
- Don't draw controls in a canvas. They would have no states, focus or menus.
:::
