title: Edit Menu & Tool Tips
gallery: Edit Menu & Tool Tips
api: Interactions/EditMenuInteraction/EditMenuInteraction.h Interactions/ToolTipInteraction/ToolTipInteraction.h
summary: Commands beside a selection, and help that shows under a resting pointer.

## Edit menu

```cpp
class Commands final : public EditMenuInteractionDelegate {
    public:
    std::shared_ptr<Menu>
    menuForConfiguration(EditMenuInteraction &, const EditMenuConfiguration &) override {
        return Menu::create({
            Action::create("Copy", [](Action &) {}),
            Action::create("Look Up", [](Action &) {}),
        });
    }
};

const auto commands = std::make_shared<Commands>();
auto editing = std::make_shared<EditMenuInteraction>(commands);
view->addInteraction(editing);
editing->presentEditMenu({.identifier = "selection", .sourcePoint = {120, 40}});
```

## Tool tips

```cpp
auto trash = std::make_shared<Button>(ButtonType::System);
trash->setImage(Image::systemNamed("trash"));
trash->addInteraction(std::make_shared<ToolTipInteraction>("Move to Trash"));
```

::: guidelines
+ Give every button without a title a tool tip.
- Don't put anything in a tool tip that people need to get the job done: on a phone nobody sees it.
:::
