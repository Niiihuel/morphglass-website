title: Table & Inspector
gallery: Table & Inspector
api: Views/Table/Table.h Controllers/InspectorController/InspectorController.h
summary: Rows of several values with columns to sort and resize, and the details of one beside them.

## Usage

```cpp
struct File {
    std::string name;
    std::string size;
};
const auto files = std::make_shared<std::vector<File>>(std::vector<File>{{"Cover.png", "2.1 MB"}, {"Notes.md", "4 KB"}});
auto table = Table::create({
    {.title = "Name", .value = [files](size_t row) { return (*files)[row].name; }, .isSortable = true},
    {.title = "Size", .value = [files](size_t row) { return (*files)[row].size; }, .width = 90, .alignment = TextAlignment::Right},
}, files->size());
table->setSortHandler([](const TableSort &sort) { static_cast<void>(sort); });
```

The table asks for the values of the rows on screen. When they are sorted again, call `reloadData`.

## Inspector

```cpp
auto files = std::make_shared<ViewController>();
auto details = std::make_shared<ViewController>();
auto window = std::make_shared<InspectorController>(files, details);
```

::: guidelines
+ Put the name in the first column, and numbers at the right.
- Don't use a table in a narrow window. Show a list with the main value of each row.
:::
