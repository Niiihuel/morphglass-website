title: Document
api: Views/NavigationTitleControl/NavigationTitleControl.h Events/UndoManager/UndoManager.h Interactions/FindInteraction/FindInteraction.h Controllers/ActivityViewController/ActivityViewController.h Events/KeyCommand/KeyCommand.h
summary: What an editor needs around its text: rename, undo, find, share and shortcuts.

## Undo

```cpp
auto undo = std::make_shared<UndoManager>();
auto title = std::make_shared<Label>();
const std::string before = "Untitled";
title->setText("Trip");
undo->registerUndo([title, before] { title->setText(before); });
undo->setActionName("Rename");
undo->undo();
```

## Find

```cpp
auto text = std::make_shared<TextView>();
auto find = FindInteraction::forTextView(text);
text->addInteraction(find);
find->presentFindNavigator(true);
```

## Share

```cpp
auto share = ShareLink::create(SharedItem{});
```

::: guidelines
+ Name the undo after the action, so the menu can say "Undo Rename".
+ Save without being asked.
- Don't take over a shortcut people already know.
:::
