title: Dock
api: Views/Dock/Dock.h
summary: The icons of a Mac at an edge of the screen. They grow under the pointer, move, jump, and open menus and folders.

## Usage

Give it the bounds of a window or of a screen. It places itself at the middle of an edge, and only its glass and its icons take the pointer.

```cpp
auto trash = DockItem{.identifier = "trash", .title = "Trash", .image = Image::systemNamed("trash.fill")};
trash.isFixed = true;
auto dock = Dock::create({
    {.identifier = "mail", .title = "Mail", .image = Image::systemNamed("envelope.fill"), .badge = "3"},
    {.identifier = "music", .title = "Music", .image = Image::systemNamed("music.note"), .isRunning = true},
    DockItem::separator("end"),
    trash,
});
dock->setMagnifiedSize(96);
dock->setFrame(view->bounds());
view->addSubview(dock);
```

An icon goes to another place, or out of the Dock, with a drag. A drag of a separator changes the size of all. `setEdge` puts the Dock at a side, and `setAutohides` hides it until the pointer waits at the edge.

## What is chosen, and what it opens

The delegate hears what the person chooses, moves and removes, and gives each icon its menu. `bounceItem` makes an icon jump while its app opens, and `showStack` opens a folder as a fan, a grid or a list.

```cpp
struct Apps final : DockDelegate {
    void dockDidSelectItem(Dock &dock, const DockItem &item) override {
        if (item.identifier == "downloads") {
            dock.showStack(item.identifier, {.title = "Downloads", .items = {{.identifier = "trip", .title = "Trip"}}});
        } else {
            dock.bounceItem(item.identifier);
        }
    }

    std::shared_ptr<Menu> dockMenuForItem(Dock &, const DockItem &) override {
        return Menu::create({Action::create("Open", [](Action &) {})});
    }
};
auto dock = Dock::create({{.identifier = "downloads", .title = "Downloads", .image = Image::systemNamed("tray")}});
auto apps = std::make_shared<Apps>();
dock->setDelegate(apps);
```

The Dock doesn't keep its delegate: you do. `minimize` takes a view into the Dock with the genie, where it stays live, and `restore` brings it back.

## Keyboard

| Keys | What they do |
| --- | --- |
| The arrows along the Dock, Tab | Go through the icons, and round its ends |
| Option and an arrow | Move the icon |
| Page Up, Page Down | Go to the next section |
| A letter | Goes to the icon whose title starts with it |
| The arrow away from the edge | Opens the menu |
| Return, Space | Choose |
| Escape | Leaves |

::: guidelines
+ Make an icon jump only while its app opens, or when it needs the person.
+ Save the order when the delegate hears of a move.
- Don't put in the Dock what belongs in a toolbar. It opens things; it doesn't act on what is open.
:::
