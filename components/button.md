title: Button
api: Views/Button/Button.h
summary: Runs an action when pressed, on glass or without it.

## Usage

```cpp
auto save = std::make_shared<Button>(ButtonType::System);
save->setTitle("Save");
save->addAction([](const auto &) { /* store the document */ }, ControlEvent::TouchUpInside);
```

## Glass

A configuration lays the title and the image out over a background. The glass styles put them on Liquid Glass that bends towards the finger.

```cpp
auto share = std::make_shared<Button>(ButtonType::System);
auto configuration = ButtonConfiguration::glass();
configuration.title = "Share";
configuration.image = Image::systemNamed("square.and.arrow.up");
configuration.imagePadding = 6;
share->setConfiguration(configuration);

auto done = std::make_shared<Button>(ButtonType::System);
auto prominent = ButtonConfiguration::glass(ButtonConfiguration::Style::ProminentGlass);
prominent.title = "Done";
done->setConfiguration(prominent);
```

| Style | Use it for |
| --- | --- |
| `Plain`, `Gray`, `Tinted`, `Filled` | Buttons that are part of the content |
| `Glass` | Buttons that float over content |
| `ProminentGlass` | The one action that finishes the task |
| `ClearGlass`, `ProminentClearGlass` | Buttons over photographs and video |

## Menus

A button with a menu opens it on a long press, or on a tap when the menu is its primary action. With `setChangesSelectionAsPrimaryAction` it becomes a pop-up button that shows the choice.

```cpp
auto sort = std::make_shared<Button>(ButtonType::System);
sort->setTitle("Sort");
sort->setMenu(Menu::create({
    Action::create("Name", [](Action &) {}),
    Action::create("Date", [](Action &) {}),
}));
sort->setShowsMenuAsPrimaryAction(true);
```

::: guidelines
+ Keep one prominent button per screen, on the action people came for.
+ Start the title with a verb: "Add to Cart", not "OK".
+ Leave 44 points for the touch, even when what is drawn is smaller.
- Don't put a glass button on another glass surface. In a bar, use a bar button item, which shares the bar's glass.
- Don't tint several buttons in a row. When everything stands out, nothing does.
:::
