title: Text View
api: Views/TextView/TextView.h
summary: Edits text of any length, and scrolls.

## Usage

```cpp
class Notes final : public TextViewDelegate {
    public:
    void textViewDidChange(TextView &view) override {
        static_cast<void>(view.text());
    }
};

const auto notes = std::make_shared<Notes>();
auto editor = std::make_shared<TextView>();
editor->setText("Shopping\nBread, tomatoes, basil");
editor->setFont(Font::preferredFont(FontTextStyle::Body));
editor->setTextContainerInset({16, 16, 16, 16});
editor->setDelegate(notes);
```

## Reading and finding

```cpp
auto page = std::make_shared<TextView>();
page->setEditable(false);
page->setSelectable(true);
page->setFindInteractionEnabled(true);
```

::: guidelines
+ Keep the caret in view when the keyboard comes up: `scrollRangeToVisible` does it for a range.
- Don't use a text view for a name or an address. A text field ends with Return.
:::
