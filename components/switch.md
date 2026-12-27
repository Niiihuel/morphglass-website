title: Switch
api: Views/Switch/Switch.h
summary: Turns one thing on or off, at once.

## Usage

```cpp
auto wifi = std::make_shared<Switch>();
wifi->setOn(true);
wifi->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const bool on = std::static_pointer_cast<Switch>(sender)->isOn();
        static_cast<void>(on);
    },
    ControlEvent::ValueChanged
);
```

While a finger holds the knob it lifts into a liquid lens that shows the track through it. It works by tapping and by dragging.

## Checkbox

The same control draws a box with a mark, and a title beside it. A checkbox that stands for several things can be mixed.

```cpp
auto all = std::make_shared<Switch>();
all->setPreferredStyle(SwitchStyle::Checkbox);
all->setTitle("Select All");
all->setMixed(true);
```

## Color

```cpp
auto power = std::make_shared<Switch>();
power->setOnTintColor(Color::systemBlue());
```

::: guidelines
+ Apply the change when the switch moves. There is no Save button for a switch.
+ Label what is on, not the action: "Notifications", not "Turn on notifications".
- Don't use a switch for something that needs a confirmation. Use a button.
- Don't use two switches for a choice between two things. Use a segmented control.
:::
