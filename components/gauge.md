title: Gauge
api: Views/Gauge/Gauge.h
summary: Where a value stands within its range.

## Usage

```cpp
auto battery = std::make_shared<Gauge>();
battery->setGaugeStyle(GaugeStyle::AccessoryCircular);
battery->setRange(0, 100);
battery->setValue(72, true);
battery->setCurrentValueText("72");
battery->setTintColors({Color::systemRed(), Color::systemYellow(), Color::systemGreen()});
```

::: guidelines
+ Write the value too. A gauge shows about how much, not how much.
- Don't use it for the progress of a task. A progress view says that it will end.
:::
