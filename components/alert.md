title: Alert
api: Controllers/AlertController/AlertController.h
summary: Interrupts with something that needs an answer now.

## Usage

```cpp
auto alert = AlertController::create("Delete “Summer”?", "The photos stay in your library.");
alert->addAction(AlertAction::create("Cancel", AlertAction::Style::Cancel));
alert->addAction(AlertAction::create("Delete", AlertAction::Style::Destructive, [](AlertAction &) {}));
controller->present(alert, true);
```

## Text fields

```cpp
auto rename = AlertController::create("Rename Album", "");
rename->addTextField([](const std::shared_ptr<TextField> &field) { field->setText("Summer"); });
const auto save = AlertAction::create("Save", AlertAction::Style::Default, [](AlertAction &) {});
rename->addAction(AlertAction::create("Cancel", AlertAction::Style::Cancel));
rename->addAction(save);
rename->setPreferredAction(save);
```

## Action sheets

A sheet of choices about something people just did.

```cpp
auto sheet = AlertController::create("", "", AlertController::Style::ActionSheet);
sheet->addAction(AlertAction::create("Save Draft", AlertAction::Style::Default));
sheet->addAction(AlertAction::create("Delete Draft", AlertAction::Style::Destructive));
sheet->addAction(AlertAction::create("Cancel", AlertAction::Style::Cancel));
```

::: guidelines
+ Name the buttons after what they do: "Delete", not "Yes".
+ Always offer a way out.
- Don't use an alert to say that something went well.
- Don't ask to confirm what can be undone.
:::
