title: Grid
api: Views/GridView/GridView.h Views/ViewThatFits/ViewThatFits.h
summary: Cells that line up in rows and columns, each as wide as it needs.

## Usage

```cpp
const auto label = [](std::string text) {
    auto result = std::make_shared<Label>();
    result->setText(std::move(text));
    return result;
};
auto total = label("Total: 3 nights");
auto grid = GridView::create({
    {label("Check In"), label("Dec 24")},
    {label("Check Out"), label("Dec 27")},
});
grid->addRow(total);
grid->setColumnAlignment(0, GridHorizontalAlignment::Trailing);
grid->setSpacing(16, 8);
```

## The view that fits

Give several versions, the largest first. The first one that fits is shown.

```cpp
auto wide = std::make_shared<Label>();
wide->setText("Add to Favorites");
auto narrow = std::make_shared<ImageView>(Image::systemNamed("star"));
auto fitting = ViewThatFits::create({wide, narrow}, ViewThatFits::Axes::Horizontal);
```

::: guidelines
+ Align the labels to the trailing edge and the values to the leading one. The eye finds the pair.
- Don't use a grid for a long set of items. That is a collection view.
:::
