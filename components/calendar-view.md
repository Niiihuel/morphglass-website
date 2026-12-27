title: Calendar View
api: Views/CalendarView/CalendarView.h Text/CalendarLocale/CalendarLocale.h
summary: Shows the days of a month, with decorations, and selects one or several.

## Usage

```cpp
using namespace std::chrono;

auto calendar = std::make_shared<CalendarView>();
calendar->setVisibleMonth(2026y / December);
calendar->setSelectionMode(CalendarSelectionMode::MultipleDays);
calendar->setAvailableDays(CalendarDay{2026y / December / 1}, std::nullopt);
```

## Decorations

The delegate says what goes under each day: a dot, an image or a view.

```cpp
class Events final : public CalendarViewDelegate {
    public:
    std::optional<CalendarDecoration> decorationForDay(CalendarView &, CalendarDay day) override {
        if (day.day() != std::chrono::day{24}) {
            return std::nullopt;
        }
        return CalendarDecoration{.color = Color::systemRed(), .size = CalendarDecorationSize::Large};
    }

    void didSelectDay(CalendarView &, CalendarDay) override {}
};

const auto events = std::make_shared<Events>();
auto calendar = std::make_shared<CalendarView>();
calendar->setDelegate(events);
calendar->reloadDays();
```

::: guidelines
+ Decorate days that have something, and explain what the color means somewhere near.
- Don't use a calendar to enter a birthday. A date picker gets there in fewer taps.
:::
