title: Text Formatting
api: Controllers/TextFormattingViewController/TextFormattingViewController.h
summary: The panel that changes the style, font, size, color and alignment of a selection.

## Usage

Tell the panel what the selection looks like, and apply the changes it reports.

```cpp
class Formats final : public TextFormattingViewControllerDelegate {
    public:
    void textFormattingViewControllerDidChange(
        TextFormattingViewController &, const TextFormattingChange &change
    ) override {
        if (change.kind == TextFormattingChange::Kind::Bold) {
            // Make the selection bold.
        }
    }
};

const auto formats = std::make_shared<Formats>();
auto panel = std::make_shared<TextFormattingViewController>();
TextFormattingDescriptor selection;
selection.fonts = {Font::systemFont(17)};
selection.underline = true;
panel->setFormattingDescriptor(selection);
panel->setDelegate(formats);
controller->present(panel, true);
```

`TextFormattingConfiguration` chooses which groups the panel has.

::: guidelines
+ Update the descriptor when the selection changes while the panel is open.
- Don't show controls for formats your document can't store.
:::
