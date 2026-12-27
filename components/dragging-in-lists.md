title: Dragging in Lists
api: Views/CollectionView/CollectionViewDragAndDrop.h
summary: Rows and tiles that change places, go to another list, or enter a folder.

## Moving rows

With a diffable data source, say which items move and what to do after.

```cpp
auto list = std::make_shared<CollectionView>(
    CollectionViewCompositionalLayout::list(CollectionLayoutListConfiguration(CollectionLayoutListAppearance::InsetGrouped))
);
using Source = CollectionViewDiffableDataSource<int, int>;
const auto source = Source::make(list, [](CollectionView &, const IndexPath &, const int &) {
    return std::make_shared<CollectionViewListCell>();
});
Source::ReorderingHandlers handlers;
handlers.canReorderItem = [](const int &) { return true; };
source->setReorderingHandlers(handlers);
```

## Between lists

A drag delegate gives the items and a drop delegate takes them, as with any other [drag and drop](../drag-and-drop/).

```cpp
auto list = std::make_shared<CollectionView>(
    CollectionViewCompositionalLayout::list(CollectionLayoutListConfiguration(CollectionLayoutListAppearance::InsetGrouped))
);
list->setDragInteractionEnabled(true);
```

::: guidelines
+ Open the gap where the row will land while it is dragged.
- Don't sort a list again right after people arranged it.
:::
