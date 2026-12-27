title: Stepper
api: Views/Stepper/Stepper.h
summary: Adds or takes away one step from a value.

## Usage

```cpp
auto guests = std::make_shared<Stepper>();
guests->setMinimumValue(1);
guests->setMaximumValue(12);
guests->setValue(2);
guests->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const double value = std::static_pointer_cast<Stepper>(sender)->value();
        static_cast<void>(value);
    },
    ControlEvent::ValueChanged
);
```

## Holding and wrapping

Holding a side repeats the step, faster as it goes on. Wrapping goes from the last value back to the first.

```cpp
auto hour = std::make_shared<Stepper>();
hour->setMaximumValue(23);
hour->setWraps(true);
hour->setAutorepeat(true);
```

::: guidelines
+ Show the value next to the stepper: the control doesn't draw it.
+ Use it for small changes. Twenty taps are too many.
- Don't use a stepper when the value can be typed faster than it can be stepped to.
:::
