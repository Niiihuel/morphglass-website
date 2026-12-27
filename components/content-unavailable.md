title: Content Unavailable
api: Views/ContentUnavailable/ContentUnavailableConfiguration.h Views/ContentUnavailable/ContentUnavailableView.h
summary: What a screen says when it has nothing to show.

## Usage

```cpp
auto content = ContentUnavailableConfiguration::empty();
content.image = Image::systemNamed("tray");
content.text = "No Messages";
content.secondaryText = "What people send you shows up here.";
content.button.configuration.title = "Invite Someone";
content.button.action = [] {};
auto empty = std::make_shared<ContentUnavailableView>(content);
```

Two cases are ready: `loading()`, and `search(query)` for a search without results.

::: guidelines
+ Say what will be here, and offer the way to get it.
- Don't make jokes about an error. Say what failed and what to do.
:::
