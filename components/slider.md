title: Slider
api: Views/Slider/Slider.h
summary: Picks a value from a continuous range.

## Usage

```cpp
auto brightness = std::make_shared<Slider>();
brightness->setMinimumValue(0);
brightness->setMaximumValue(100);
brightness->setValue(60);
brightness->setMinimumValueImage(Image::systemNamed("sun.min"));
brightness->setMaximumValueImage(Image::systemNamed("sun.max.fill"));
brightness->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const float value = std::static_pointer_cast<Slider>(sender)->value();
        static_cast<void>(value);
    },
    ControlEvent::ValueChanged
);
```

The thumb turns into glass while it is dragged. With the keyboard, the arrows move it by a twentieth of the range.

## When the value arrives

A slider reports each step of the drag. If applying the value is expensive, ask for it once at the end.

```cpp
auto quality = std::make_shared<Slider>();
quality->setContinuous(false);
```

## Without a thumb

`SliderStyle::Thumbless` draws the filled track alone, as volume and playback use it.

```cpp
auto volume = std::make_shared<Slider>();
volume->setSliderStyle(SliderStyle::Thumbless);
volume->setMinimumTrackTintColor(Color::systemOrange());
```

::: guidelines
+ Show the result while the slider moves, so people can stop when it looks right.
+ Put the smaller value on the leading side, with an image that says what each end means.
- Don't ask for an exact number with a slider alone. Add a text field or a stepper.
:::
