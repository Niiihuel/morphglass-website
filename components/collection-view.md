title: Collection View
api: Views/CollectionView/CollectionView.h Views/CollectionViewCompositionalLayout/CollectionViewCompositionalLayout.h Views/CollectionViewCompositionalLayout/CollectionLayoutSection.h Views/CollectionViewCompositionalLayout/CollectionLayoutItem.h Views/CollectionViewDiffableDataSource/CollectionViewDiffableDataSource.h Views/CollectionViewList/CollectionLayoutListConfiguration.h
summary: Large sets of items in lists, grids or any layout, made as they come on screen.

## A list

A diffable data source works the changes out and animates them.

```cpp
CollectionLayoutListConfiguration configuration(CollectionLayoutListAppearance::InsetGrouped);
auto list = std::make_shared<CollectionView>(CollectionViewCompositionalLayout::list(configuration));

const CollectionView::CellRegistration<CollectionViewListCell, std::string> cells(
    [](CollectionViewListCell &cell, const IndexPath &, const std::string &title) {
        auto content = cell.defaultContentConfiguration();
        content.text = title;
        cell.setContentConfiguration(std::make_shared<ListContentConfiguration>(content));
        cell.setAccessories({CellAccessory::disclosureIndicator()});
    }
);
using Source = CollectionViewDiffableDataSource<int, std::string>;
const auto source = Source::make(list, [cells](CollectionView &view, const IndexPath &path, const std::string &item) {
    return view.dequeueConfiguredReusableCell(cells, path, item);
});

Source::Snapshot snapshot;
snapshot.appendSections({0});
snapshot.appendItems({"Inbox", "Drafts", "Sent"});
source->apply(snapshot);
```

## A grid

Items go in groups, groups in sections, and each says its size as a fraction of what holds it.

```cpp
const auto item = CollectionLayoutItem::make(
    {CollectionLayoutDimension::fractionalWidth(1.0 / 3), CollectionLayoutDimension::fractionalHeight(1)}
);
const auto row = CollectionLayoutGroup::horizontal(
    {CollectionLayoutDimension::fractionalWidth(1), CollectionLayoutDimension::fractionalWidth(1.0 / 3)}, {item}
);
const auto section = CollectionLayoutSection::make(row);
section->setInterGroupSpacing(8);
auto grid = std::make_shared<CollectionView>(std::make_shared<CollectionViewCompositionalLayout>(section));
```

A section can scroll sideways by itself: `setOrthogonalScrollingBehavior(GroupPagingCentered)` makes a carousel.

::: guidelines
+ Identify items by something that lasts, such as a database key. The differences depend on it.
+ Configure a cell completely each time: it may come from another item.
- Don't keep a cell to change it later. Reconfigure the item.
:::
