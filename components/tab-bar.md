title: Tab Bar
api: Views/TabBar/TabBar.h
summary: Floating glass with the sections of an app, and a lens that slides between them.

## Usage

In an app, use a [Tab Bar Controller](../tab-bar-controller/), which makes the bar and switches the screens. The bar can also be used alone.

```cpp
auto bar = std::make_shared<TabBar>();
bar->setItems({
    {.identifier = "home", .title = "Home"},
    {.identifier = "search", .title = "Search"},
    {.identifier = "profile", .title = "Profile"},
});
bar->setSelectedIndex(0);
bar->setSelectionChanged([](std::shared_ptr<TabBar>, size_t index) { static_cast<void>(index); });
```

Each item draws a template with its icon and its title: see `TabBarItem::content`. A tab controller draws them from an image and a title.

## Badges and the minimized bar

```cpp
auto bar = std::make_shared<TabBar>();
bar->setItems({{.identifier = "home", .title = "Home"}, {.identifier = "inbox", .title = "Inbox"}});
bar->setBadgeValue(1, "3");
bar->setMinimized(true, true);
```

::: guidelines
+ Keep between three and five tabs.
+ Keep every tab where it is, even when it has nothing to show. Explain why inside.
- Don't put actions in a tab bar. It says where to go, not what to do.
:::
