title: Widgets
api: Views/Widget/WidgetBoard.h Views/Widget/Widget.h Views/Widget/WidgetView.h Views/NotificationList/NotificationList.h
summary: The widgets of a Mac's desktop, with their gallery, and the notification center at the right.

## Usage

A `Widget` is a kind that an app offers: its name, its sizes, and a timeline that says what it shows from each date. A `WidgetBoard` has the ones that the person placed.

```cpp
Widget note;
note.kind = "note";
note.name = "Note";
note.description = "What you have to remember.";
note.families = {WidgetFamily::Small, WidgetFamily::Medium};
note.timeline = [](const WidgetContext &, const auto &answer) {
    answer({.entries = {{std::chrono::system_clock::now(), [](const WidgetContext &context) {
        auto label = std::make_shared<Label>();
        label->setText("Buy milk");
        label->setFrame({0, 0, context.size.width, 20});
        return label;
    }}}});
};
auto board = WidgetBoard::create({note});
board->setFrame(view->bounds());
view->addSubview(board);
board->addWidget("note", WidgetFamily::Small);
```

A widget that is dragged near others goes to a place in line with them, which an outline shows, and elsewhere it stays where it is dropped. Its menu changes its size, configures it or removes it.

## The gallery

`showGallery` brings up a sheet with every widget. A press adds one, and a drag takes it to its place. The gallery gives way to a widget that is dragged over it, and comes back.

## Behind windows

`setDimmed` makes the widgets step back into the desktop, all in one white on clear glass, as when there is a window over them. `setWidgetAccentable` keeps a part of one brighter than the rest.

```cpp
auto figure = std::make_shared<Label>();
figure->setText("19:42");
setWidgetAccentable(*figure);
```

## Notification center

`showCenter` brings a column from the right with its own widgets, and the notifications over them. Those of a group are one over the other until a press spreads them.

```cpp
auto board = WidgetBoard::create({});
board->notifications()->setItems({
    {.identifier = "1", .group = "ana", .groupTitle = "Ana", .title = "Ana", .body = "The photos are ready."},
    {.identifier = "2", .group = "ana", .groupTitle = "Ana", .title = "Ana", .body = "Do you want them all?"},
});
board->showCenter();
```

For the new ones, a `NotificationList` of its own with the style `Banners` shows each at the top right until it goes away by itself. Morphglass shows notifications: it doesn't get them from the system.

::: guidelines
+ Show one thing in the small size, and more of the same in the larger ones.
+ Save the placements when `widgetBoardDidChange` tells of a change.
+ Give each entry its date, so that the widget is right without your app doing anything.
- Don't make a widget a small version of your app.
:::
