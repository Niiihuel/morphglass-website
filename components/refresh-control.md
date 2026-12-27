title: Refresh Control
api: Views/RefreshControl/RefreshControl.h
summary: Loads new content when a list is pulled down.

## Usage

```cpp
auto scroll = std::make_shared<ScrollView>();
auto refresh = std::make_shared<RefreshControl>();
refresh->addAction(
    [](const std::shared_ptr<Control> &sender) {
        // Load, and when it is done:
        std::static_pointer_cast<RefreshControl>(sender)->endRefreshing();
    },
    ControlEvent::ValueChanged
);
scroll->setRefreshControl(refresh);
```

`beginRefreshing` starts it from code, for example when the app comes back after a long time.

::: guidelines
+ Always call `endRefreshing`, also when loading fails.
+ Refresh by yourself too. Pulling is for people who can't wait.
- Don't use it where the content never changes.
:::
