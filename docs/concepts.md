title: Concepts
group: Get Started
summary: Ownership, layout, colors that adapt, and how events find their view.

## Ownership

Views and controllers are created with `std::make_shared`. A view owns its subviews and holds its superview weakly, so removing a view from its superview is enough to let it go.

Handlers are the place to be careful. Capture weakly what owns the view that keeps the handler.

```cpp
auto button = std::make_shared<Button>();
const std::weak_ptr<View> panel = view;
button->addAction([panel](const auto &) {
    if (const auto strong = panel.lock()) {
        strong->setHidden(true);
    }
}, ControlEvent::PrimaryActionTriggered);
```

## One thread

Views, layout, animations and events belong to the thread of the window. Do long work elsewhere and come back with the result.

## Layout

There are no constraints. A view tells the size it wants in `sizeThatFits`, and places its subviews in `layoutSubviews`. Changing the bounds asks for a layout, which happens once before the next frame.

```cpp
class Pair final : public View {
    public:
    void layoutSubviews() override {
        View::layoutSubviews();
        const auto margins = layoutMargins();
        const double width = bounds().size.width - margins.left - margins.right;
        for (size_t i = 0; i < subviews().size(); ++i) {
            subviews()[i]->setFrame({margins.left + i * width / 2, margins.top, width / 2, 44});
        }
    }
};
```

For most screens, [Stack View](../../components/stack-view/), [Grid](../../components/grid/), [Form](../../components/form/) and [Collection View](../../components/collection-view/) do this for you.

## Traits

Traits describe where a view is: light or dark, narrow or wide, on a phone or a computer, the text size, the writing direction. They go down from the window to every view, and a view can change them for what is inside it.

```cpp
view->setOverrideUserInterfaceStyle(UserInterfaceStyle::Dark);
const auto accent = Color::dynamic([](const TraitCollection &traits) {
    return traits.userInterfaceStyle == UserInterfaceStyle::Dark ? Color::systemCyan() : Color::systemBlue();
});
view->setTintColor(accent);
```

## Events

A touch goes to the deepest view under it. Its gesture recognizers, and those of the views that contain it, watch the touch and settle which one wins. If nobody handles an event it climbs the responder chain: view, superview, controller, window.

## Frames

The library draws when something changed, and rests when nothing did. Animations run on the frames of the display.
