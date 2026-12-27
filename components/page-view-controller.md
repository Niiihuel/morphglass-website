title: Page View Controller
api: Controllers/PageViewController/PageViewController.h
summary: Screens that turn like pages, one at a time.

## Usage

```cpp
class Pages final : public PageViewControllerDataSource {
    public:
    std::shared_ptr<ViewController>
    viewControllerBefore(PageViewController &, const std::shared_ptr<ViewController> &shown) override {
        return neighbor(shown, -1);
    }

    std::shared_ptr<ViewController>
    viewControllerAfter(PageViewController &, const std::shared_ptr<ViewController> &shown) override {
        return neighbor(shown, 1);
    }

    std::vector<std::shared_ptr<ViewController>> screens;

    private:
    std::shared_ptr<ViewController> neighbor(const std::shared_ptr<ViewController> &shown, int step) {
        const auto found = std::find(screens.begin(), screens.end(), shown) - screens.begin() + step;
        return found >= 0 && found < std::ssize(screens) ? screens[found] : nullptr;
    }
};

const auto source = std::make_shared<Pages>();
source->screens = {std::make_shared<ViewController>(), std::make_shared<ViewController>()};
auto pages = std::make_shared<PageViewController>();
pages->setDataSource(source);
pages->setViewController(source->screens.front());
```

::: guidelines
+ Use it when there is an order and people go through all of it.
- Don't mix it with content that scrolls sideways too.
:::
