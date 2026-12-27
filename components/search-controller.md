title: Search Controller
api: Controllers/SearchController/SearchController.h
summary: Searches a screen from its navigation bar, and shows the results over it.

## Usage

```cpp
class Results final : public SearchResultsUpdating {
    public:
    void updateSearchResults(SearchController &search) override {
        const std::string query = search.searchBar()->text();
        static_cast<void>(query);
    }
};

const auto results = std::make_shared<Results>();
auto search = SearchController::create();
search->setSearchResultsUpdater(results);
search->searchBar()->setPlaceholder("Search Mail");
controller->navigationItem()->setSearchController(search);
```

Pass a view controller to `create` to show the results in a screen of their own. Without one, filter the list that is already there.

::: guidelines
+ Show recent searches, or suggestions, before anything is typed.
+ When nothing is found, say what was searched: `ContentUnavailableConfiguration::search(query)`.
- Don't hide the search behind a button if it is the main way into the content.
:::
