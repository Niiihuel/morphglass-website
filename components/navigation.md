title: Navigation
api: Controllers/NavigationController/NavigationController.h Views/NavigationItem/NavigationItem.h Views/BarButtonItem/BarButtonItem.h Views/NavigationBar/NavigationBar.h
summary: A stack of screens, with a bar that says where you are and how to go back.

## Usage

```cpp
auto list = std::make_shared<ViewController>();
list->setTitle("Albums");
auto navigation = std::make_shared<NavigationController>();
navigation->setViewControllers({list});
navigation->navigationBar()->setPrefersLargeTitles(true);

auto detail = std::make_shared<ViewController>();
detail->setTitle("Summer");
navigation->pushViewController(detail);
```

Dragging from the leading edge, or across the content, goes back and can be let go halfway.

## Bar items

Each screen describes its bar in its navigation item. Neighboring buttons share one piece of glass.

```cpp
const auto item = controller->navigationItem();
item->setTitle("Inbox");
item->setSubtitle("12 unread");

auto filter = std::make_shared<BarButtonItem>("", [] {});
filter->setImage(Image::systemNamed("line.3.horizontal.decrease"));
auto done = BarButtonItem::systemItem(BarButtonSystemItem::Done, [] {});
done->setProminent(true);
item->setRightBarButtonItems({done, filter});
```

::: guidelines
+ Use a large title on the first screen of the stack and an inline one further in.
+ Keep the title short enough for the next screen's back button.
- Don't color the bar. The glass takes its color from the content under it.
- Don't put more than three actions in it. Add a menu for the rest.
:::
