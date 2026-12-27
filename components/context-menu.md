title: Context Menu
api: Menus/ContextMenuInteraction/ContextMenuInteraction.h Menus/ContextMenuConfiguration/ContextMenuConfiguration.h Menus/Menu/Menu.h Menus/Action/Action.h Menus/DeferredMenuElement/DeferredMenuElement.h
summary: Commands for one thing, on a long press or a secondary click.

## Usage

```cpp
class PhotoMenu final : public ContextMenuInteractionDelegate {
    public:
    std::shared_ptr<ContextMenuConfiguration>
    configurationForMenuAtLocation(ContextMenuInteraction &, lightmorph::Point) override {
        return ContextMenuConfiguration::create("photo", [](const auto &) {
            auto erase = Action::create("Delete", Image::systemNamed("trash"), "delete", [](Action &) {});
            erase->setAttributes(MenuElementAttributes::Destructive);
            return Menu::create({
                Action::create("Copy", Image::systemNamed("doc.on.doc"), "copy", [](Action &) {}),
                Action::create("Share", Image::systemNamed("square.and.arrow.up"), "share", [](Action &) {}),
                erase,
            });
        });
    }
};

const auto menu = std::make_shared<PhotoMenu>();
auto photo = std::make_shared<ImageView>();
photo->addInteraction(std::make_shared<ContextMenuInteraction>(menu));
```

## Sections, submenus and late items

```cpp
auto layout = Menu::create("View", nullptr, "view", MenuOptions::DisplayInline | MenuOptions::SingleSelection, {
    Action::create("Icons", [](Action &) {}),
    Action::create("List", [](Action &) {}),
});
auto recent = DeferredMenuElement::create([](DeferredMenuElement::Completion done) {
    done({Action::create("Trip.pages", [](Action &) {})});
});
auto more = Menu::create("Open Recent", {recent});
```

::: guidelines
+ Put the most used commands first, and the destructive one last.
+ Offer the same commands somewhere visible. Many people never find a context menu.
- Don't nest more than one level of submenus.
:::
