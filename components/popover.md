title: Popover
api: Controllers/Presentation/PopoverPresentationController.h Controllers/ViewController.h
summary: Content on glass, next to the control it came from.

## Usage

```cpp
auto button = std::make_shared<Button>(ButtonType::System);
auto options = std::make_shared<ViewController>();
options->setPreferredContentSize({280, 200});
options->setModalPresentationStyle(PresentationStyle::Popover);
if (const auto popover = options->popoverPresentationController()) {
    popover->setSourceView(button);
    popover->setPermittedArrowDirections(PopoverArrowDirection::Any);
}
controller->present(options, true);
```

In a narrow window it becomes a sheet. Turn that off with `setAdaptsToSheet(false)` when the content is small.

::: guidelines
+ Point at the control that opened it.
+ Close it when people tap outside, and keep what they changed.
- Don't open a popover from another popover.
- Don't put a warning in it. Use an alert.
:::
