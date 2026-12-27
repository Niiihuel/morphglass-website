title: Page Control
api: Views/PageControl/PageControl.h
summary: Shows which page of a series is on screen, as a row of dots.

## Usage

```cpp
auto pages = std::make_shared<PageControl>();
pages->setNumberOfPages(5);
pages->setCurrentPage(0);
pages->setHidesForSinglePage(true);
pages->addAction(
    [](const std::shared_ptr<Control> &sender) {
        const int page = std::static_pointer_cast<PageControl>(sender)->currentPage();
        static_cast<void>(page);
    },
    ControlEvent::ValueChanged
);
```

A tap beside the current dot goes to the next page or the previous one. Holding and dragging runs through all of them.

## Background and images

```cpp
auto photos = std::make_shared<PageControl>();
photos->setNumberOfPages(8);
photos->setBackgroundStyle(PageControlBackgroundStyle::Prominent);
photos->setIndicatorImage(Image::systemNamed("star.fill"), 0);
```

::: guidelines
+ Center it at the bottom of the pages it controls.
- Don't use it for more pages than fit in a row. People can't aim at one dot among thirty.
- Don't use it for steps that have an order and a name. Use a navigation stack.
:::
