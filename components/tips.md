title: Tips
api: Tips/Tip.h Views/TipView/TipView.h Controllers/TipPopoverController/TipPopoverController.h
summary: Short advice next to what it is about, until it is no longer useful.

## Usage

```cpp
const auto tip = Tip::create("favorite", {
    .title = "Save as a Favorite",
    .message = "Your favorites are kept at the top of the list.",
    .image = Image::systemNamed("star.fill"),
    .actions = {},
});
auto inlineTip = TipView::create(tip);
controller->present(TipPopoverController::create(tip, view), true);
```

## When it shows

```cpp
const auto tip = Tip::create("shortcut", {.title = "There Is a Shortcut", .message = "Press the space bar.", .image = nullptr, .actions = {}});
auto uses = std::make_shared<int>(0);
tip->setRule([uses] { return *uses >= 3; });
tip->setMaximumDisplayCount(2);
++*uses;
tip->updateStatus();
```

Invalidate the tip once people do what it says.

::: guidelines
+ Wait until people have used the thing the tip improves.
- Don't explain the obvious, and don't advertise.
- Don't show two at once.
:::
