title: Tab Bar Controller
api: Controllers/TabBarController/TabBarController.h Controllers/TabBarController/Tab.h
summary: The sections of an app, as a tab bar or as a sidebar when there is room.

## Usage

Each tab makes its screen the first time it is shown.

```cpp
const auto screen = [](Tab &tab) -> std::shared_ptr<ViewController> {
    auto root = std::make_shared<ViewController>();
    root->setTitle(tab.title());
    auto navigation = std::make_shared<NavigationController>();
    navigation->setViewControllers({root});
    return navigation;
};
auto tabs = std::make_shared<TabBarController>(std::vector<std::shared_ptr<Tab>>{
    std::make_shared<Tab>("Library", Image::systemNamed("books.vertical.fill"), "library", screen),
    std::make_shared<Tab>("Radio", Image::systemNamed("radio.fill"), "radio", screen),
    std::make_shared<SearchTab>(screen),
});
```

The search tab stands apart, in a circle of its own.

## Sidebar, minimizing and accessory

```cpp
auto tabs = std::make_shared<TabBarController>();
tabs->setMode(TabBarControllerMode::TabSidebar);
tabs->setTabBarMinimizeBehavior(TabBarMinimizeBehavior::OnScrollDown);
tabs->setBottomAccessory(std::make_shared<TabAccessory>(std::make_shared<View>()));
```

The accessory floats above the bar, as the player of a music app does, and moves beside it when the bar minimizes.

::: guidelines
+ Let the bar minimize on screens people scroll for a long time.
+ Use the sidebar mode when the app has more sections than fit in a bar.
- Don't switch tabs from code as the result of an action. People lose their place.
:::
