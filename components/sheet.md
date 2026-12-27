title: Sheet
api: Controllers/Presentation/SheetPresentationController.h
summary: A panel that comes up from the bottom and rests at the heights you choose.

## Usage

```cpp
auto filters = std::make_shared<ViewController>();
filters->setModalPresentationStyle(PresentationStyle::PageSheet);
if (const auto sheet = filters->sheetPresentationController()) {
    using Detent = SheetPresentationController::Detent;
    sheet->setDetents({Detent::medium(), Detent::large()});
    sheet->setPrefersGrabberVisible(true);
}
controller->present(filters, true);
```

At a partial height the sheet floats on glass. At full height it becomes opaque and joins the edges of the screen.

## Heights of your own

```cpp
using Detent = SheetPresentationController::Detent;
const auto compact = Detent::custom("compact", [](const auto &context) {
    return std::optional(context.maximumDetentValue * 0.3);
});
```

With `setLargestUndimmedDetentIdentifier` the screen behind keeps working up to that height, as in a map with its list of places.

::: guidelines
+ Show the grabber when the sheet has more than one height.
+ Ask before discarding work: refuse to close with `setModalInPresentation(true)`.
- Don't stack sheets. Push a screen inside the one that is open.
:::
