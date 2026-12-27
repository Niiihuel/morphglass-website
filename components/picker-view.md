title: Picker View
api: Views/PickerView/PickerView.h Views/Picker/Picker.h
summary: Chooses from a list, as spinning wheels, a menu, a palette or segments.

## Usage

`Picker` is the short way to a single choice. Its style changes how it looks, not how you use it.

```cpp
auto flavor = Picker::create({{"Vanilla"}, {"Chocolate"}, {"Pistachio"}}, PickerStyle::Wheel);
flavor->setSelectedIndex(1);
flavor->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const auto index = std::static_pointer_cast<Picker>(sender)->selectedIndex();
        static_cast<void>(index);
    },
    ControlEvent::ValueChanged
);
```

| Style | Use it for |
| --- | --- |
| `Menu` | A choice that takes little room until it is opened |
| `Palette` | A few images or colors |
| `Segmented` | Two to five options people compare |
| `Wheel` | A longer list in a known order |

## Several wheels

`PickerView` asks a data source and a delegate for its columns.

```cpp
class Sizes final : public PickerViewDataSource, public PickerViewDelegate {
    public:
    int numberOfComponents(PickerView &) override {
        return 2;
    }

    int numberOfRowsInComponent(PickerView &, int component) override {
        return component == 0 ? 10 : 4;
    }

    std::string titleForRow(PickerView &, int row, int component) override {
        return component == 0 ? std::to_string(row + 36) : "Width " + std::to_string(row + 1);
    }
};

// The picker holds both weakly: keep them for as long as it lives.
const auto sizes = std::make_shared<Sizes>();
auto picker = std::make_shared<PickerView>();
picker->setDataSource(sizes);
picker->setDelegate(sizes);
picker->selectRow(4, 0);
```

::: guidelines
+ Use wheels when the values are in an order people know, such as sizes or times.
- Don't put a long, unordered list on a wheel. Use a list with a search bar.
:::
