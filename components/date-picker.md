title: Date Picker
api: Views/DatePicker/DatePicker.h Text/CalendarLocale/CalendarLocale.h
summary: Chooses a date, a time, both, or a duration.

## Usage

```cpp
using namespace std::chrono;

auto start = std::make_shared<DatePicker>();
start->setMode(DatePickerMode::DateAndTime);
start->setPreferredStyle(DatePickerStyle::Compact);
start->setDate(local_days{2026y / December / 24} + 20h);
start->setMinuteInterval(5);
start->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const auto date = std::static_pointer_cast<DatePicker>(sender)->date();
        static_cast<void>(date);
    },
    ControlEvent::ValueChanged
);
```

A date is a `std::chrono::local_seconds`: what the clock on the wall says, without a time zone.

| Style | Shows |
| --- | --- |
| `Compact` | A button with the value, which opens the calendar |
| `Inline` | The calendar, in place |
| `Wheels` | One wheel per part of the date |

## Limits

```cpp
using namespace std::chrono;

auto birthday = std::make_shared<DatePicker>();
birthday->setMode(DatePickerMode::Date);
birthday->setMinimumDate(local_days{1900y / January / 1});
birthday->setMaximumDate(local_days{2026y / December / 31});

auto timer = std::make_shared<DatePicker>();
timer->setMode(DatePickerMode::CountDownTimer);
timer->setCountDownDuration(25min);
```

::: guidelines
+ Start from a likely value, such as the next full hour.
+ Use the compact style in forms and the inline one when the date is the point of the screen.
- Don't let people pick a date you will reject. Set the limits.
:::
