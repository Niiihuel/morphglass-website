title: Progress View
api: Views/ProgressView/ProgressView.h
summary: How much of a task is done.

## Usage

```cpp
auto progress = std::make_shared<ProgressView>();
progress->setProgress(0.35f, true);
progress->setProgressTintColor(Color::systemGreen());
```

::: guidelines
+ Use it when you know how much is left.
+ Keep it moving. If a step takes long, say which one it is.
- Don't go backwards.
:::
