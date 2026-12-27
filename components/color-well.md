title: Color Well
api: Views/ColorWell/ColorWell.h Controllers/ColorPickerViewController/ColorPickerViewController.h
summary: Shows a color and opens the picker that changes it.

## Usage

```cpp
auto stroke = std::make_shared<ColorWell>();
stroke->setTitle("Stroke Color");
stroke->setSelectedColor(Color::systemIndigo());
stroke->setSupportsAlpha(false);
stroke->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const auto color = std::static_pointer_cast<ColorWell>(sender)->selectedColor();
        static_cast<void>(color);
    },
    ControlEvent::ValueChanged
);
```

## The picker by itself

Present the color picker from any control when a well does not fit the design.

```cpp
auto picker = std::make_shared<ColorPickerViewController>();
picker->setSelectedColor(Color::systemTeal());
controller->present(picker, true);
```

::: guidelines
+ Show the result in the document while the color changes.
- Don't offer opacity if the result ignores it.
:::
