title: Font Picker
api: Controllers/FontPickerViewController/FontPickerViewController.h
summary: Lists the fonts of the platform and returns the chosen one.

## Usage

```cpp
class Chosen final : public FontPickerViewControllerDelegate {
    public:
    void fontPickerViewControllerDidPickFont(FontPickerViewController &picker) override {
        const auto font = picker.selectedFont();
        static_cast<void>(font);
    }
};

const auto chosen = std::make_shared<Chosen>();
auto picker = std::make_shared<FontPickerViewController>(FontPickerConfiguration{.includeFaces = true});
picker->setDelegate(chosen);
controller->present(picker, true);
```

The configuration can filter families, and list them in the system font when their own is hard to read.

> Linux and the browser do not look fonts up by name yet, so the picker has little to list there.

::: guidelines
+ Offer it in editors, where the font belongs to the document.
- Don't let people change the font of the interface with it. Follow the text size of the system.
:::
