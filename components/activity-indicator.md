title: Activity Indicator
api: Views/ActivityIndicatorView/ActivityIndicatorView.h
summary: Spins while something of unknown length happens.

## Usage

```cpp
auto spinner = std::make_shared<ActivityIndicatorView>(ActivityIndicatorViewStyle::Large);
spinner->setHidesWhenStopped(true);
spinner->startAnimating();
```

::: guidelines
+ Show it where the content will appear.
+ Wait a moment before showing it. A flash of a spinner feels slower than nothing.
- Don't cover the whole screen if only a part is loading.
:::
