title: Split View Controller
api: Controllers/SplitViewController/SplitViewController.h
summary: Two or three columns that hide, cover or push each other, and become a stack on a phone.

## Usage

```cpp
using Column = SplitViewController::Column;

auto split = std::make_shared<SplitViewController>();
split->setViewController(std::make_shared<ViewController>(), Column::Primary);
split->setViewController(std::make_shared<ViewController>(), Column::Secondary);
split->setPrimaryBackgroundStyle(SplitViewController::BackgroundStyle::Sidebar);
split->setPreferredDisplayMode(SplitViewController::DisplayMode::OneBesideSecondary);
split->setColumnWidth({.minimum = 240, .preferred = 280, .maximum = 360, .preferredFraction = std::nullopt}, Column::Primary);
```

The sidebar is glass and floats over the secondary column, whose content runs under it.

## On a phone

A narrow window collapses the columns into one navigation stack. The delegate chooses which one is on top.

```cpp
class Collapses final : public SplitViewController::Delegate {
    public:
    SplitViewController::Column topColumnForCollapsingToProposedTopColumn(
        SplitViewController &, SplitViewController::Column
    ) override {
        return SplitViewController::Column::Primary;
    }
};
```

::: guidelines
+ Keep the selection of the sidebar visible: it says what the other column shows.
+ Extend pictures under the sidebar with a background extension.
- Don't leave the secondary column empty. Select something, or say what to do.
:::
