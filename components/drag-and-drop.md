title: Drag & Drop
gallery: Drag & Drop
api: Interactions/DragInteraction/DragInteraction.h Interactions/DropInteraction/DropInteraction.h Interactions/DragSession/DragSession.h Application/SharedItem.h
summary: Lifts things from one view and drops them on another.

## Dragging

```cpp
class Source final : public DragInteractionDelegate {
    public:
    std::vector<DragItem> itemsForBeginningDrag(DragInteraction &, lightmorph::Point) override {
        return {DragItem{.item = {}, .localObject = std::string("photo-12")}};
    }
};

const auto source = std::make_shared<Source>();
auto photo = std::make_shared<View>();
photo->addInteraction(std::make_shared<DragInteraction>(source));
```

## Dropping

```cpp
class Album final : public DropInteractionDelegate {
    public:
    DropOperation sessionDidUpdate(DropInteraction &, const DragSession &) override {
        return DropOperation::Copy;
    }

    void performDrop(DropInteraction &, const DragSession &session) override {
        for (const auto &item : session.items()) {
            static_cast<void>(item);
        }
    }
};

const auto album = std::make_shared<Album>();
auto target = std::make_shared<View>();
target->addInteraction(std::make_shared<DropInteraction>(album));
```

A long press lifts the view under a finger. A mouse drags it at once.

::: guidelines
+ Show where it will land before the finger lets go.
+ Offer the same result with a menu, for people who can't drag.
- Don't delete the original until the drop is done.
:::
