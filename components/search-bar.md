title: Search Bar
api: Views/SearchBar/SearchBar.h Views/SearchTextField/SearchTextField.h
summary: A field to search, with a cancel button, scopes and tokens.

## Usage

```cpp
class Search final : public SearchBarDelegate {
    public:
    void searchBarTextDidChange(SearchBar &, const std::string &text) override {
        static_cast<void>(text);
    }
};

const auto search = std::make_shared<Search>();
auto bar = std::make_shared<SearchBar>();
bar->setPlaceholder("Places and collections");
bar->setDelegate(search);
bar->setScopeButtonTitles({"All", "Places", "Collections"});
bar->setShowsScopeBar(true);
```

## Tokens

A token stands for a filter inside the field.

```cpp
auto bar = std::make_shared<SearchBar>();
bar->searchTextField()->setTokens({{.icon = Image::systemNamed("person"), .text = "Ana"}});
```

::: guidelines
+ Search as people type if it is fast enough.
+ Say in the placeholder what can be searched.
- Don't clear the text when the results are opened. People come back to them.
:::
