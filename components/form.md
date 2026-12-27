title: Form
api: Views/Form/Form.h Views/LabeledContent/LabeledContent.h Views/Picker/Picker.h
summary: Settings and data entry: sections of rows with their controls in place.

## Usage

```cpp
auto name = std::make_shared<TextField>();
name->setPlaceholder("Required");
auto form = Form::create({
    {.header = "Profile",
     .rows = {
         FormRow::labeled("Name", name),
         FormRow::toggle("Show When Online", true, [](bool on) { static_cast<void>(on); }),
         FormRow::picker("Language", {{"English"}, {"Español"}, {"한국어"}}, 0, [](size_t) {}),
     },
     .footer = "People you share an album with see your name."},
    {.header = "", .rows = {FormRow::button("Sign Out", [] {}, true)}, .footer = ""},
});
```

| Row | What it is |
| --- | --- |
| `labeled` | A title with a value or a control |
| `toggle` | A title with a switch |
| `picker`, `navigationPicker`, `inlinePicker` | A choice in a menu, on another screen, or in the list |
| `button`, `link` | An action, or a way to another screen |
| `disclosure` | Rows that show on demand |

::: guidelines
+ Explain a setting in the section's footer, not in an alert.
+ Ask only for what you need now.
- Don't validate the whole form at the end. Say it next to the field.
:::
