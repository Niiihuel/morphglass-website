title: Table View
api: Views/TableView/TableView.h Views/TableView/TableViewCell.h
summary: Rows in sections that can be edited, moved, swiped and indexed.

## Usage

```cpp
class Mailboxes final : public TableViewDataSource {
    public:
    size_t numberOfRowsInSection(TableView &, size_t) override {
        return names.size();
    }

    std::shared_ptr<TableViewCell> cellForRowAtIndexPath(TableView &table, const IndexPath &path) override {
        auto cell = table.dequeueReusableCell("name", path);
        auto content = cell->defaultContentConfiguration();
        content.text = names[path.item];
        cell->setContentConfiguration(std::make_shared<ListContentConfiguration>(content));
        cell->setAccessoryType(TableViewCellAccessoryType::DisclosureIndicator);
        return cell;
    }

    std::vector<std::string> names{"Inbox", "Drafts", "Sent"};
};

const auto mailboxes = std::make_shared<Mailboxes>();
auto table = std::make_shared<TableView>(TableViewStyle::InsetGrouped);
table->registerCell("name", [] { return std::make_shared<TableViewCell>(); });
table->setDataSource(mailboxes);
```

::: guidelines
+ Use it to port code that has a table already, or for editing with insert and delete controls.
+ For something new, start from a collection view: it does lists, and everything else.
- Don't put more than two lines of detail in a row. Open a screen.
:::
