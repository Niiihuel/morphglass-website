title: Text Field
api: Views/TextField/TextField.h
summary: Edits one line of text.

## Usage

```cpp
auto name = std::make_shared<TextField>();
name->setPlaceholder("Full Name");
name->setBorderStyle(TextFieldBorderStyle::RoundedRect);
name->setClearButtonMode(TextFieldViewMode::WhileEditing);
name->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const std::string text = std::static_pointer_cast<TextField>(sender)->text();
        static_cast<void>(text);
    },
    ControlEvent::EditingChanged
);
```

Selection, the caret, the edit menu, the clipboard and input methods come with it. Tab moves to the next field.

## Views at the sides and passwords

```cpp
auto password = std::make_shared<TextField>();
password->setSecureTextEntry(true);
password->setPlaceholder("Password");
password->setLeftView(std::make_shared<ImageView>(Image::systemNamed("lock")));
```

::: guidelines
+ Say what belongs in the field with a label. A placeholder goes away as soon as people type.
+ Make the field about as wide as what it expects.
- Don't check a field on every key. Wait until people leave it, and say how to fix the problem.
:::
