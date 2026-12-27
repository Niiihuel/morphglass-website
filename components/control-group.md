title: Control Group
api: Views/ControlGroup/ControlGroup.h Views/Link/Link.h Views/PasteControl/PasteControl.h
summary: Joins related buttons into one shape.

## Usage

```cpp
const auto button = [](const char *symbol) {
    auto result = std::make_shared<Button>(ButtonType::System);
    result->setImage(Image::systemNamed(symbol));
    return result;
};
auto history = ControlGroup::create({button("arrow.uturn.backward"), button("arrow.uturn.forward")});
```

## Links, sharing and paste

These are buttons that already know what to do.

```cpp
auto site = Link::create("Read the License", "https://opensource.org/license/mit");
auto help = HelpLink::create([] { /* open the help */ });
auto paste = PasteControl::create([](std::string text) { static_cast<void>(text); });
```

A paste control reads the clipboard only when it is pressed, so the platform has no reason to ask for permission.

::: guidelines
+ Group actions that work on the same thing, such as undo and redo.
- Don't group more than four. Move the rest to a menu.
:::
