title: Async Image
api: Views/AsyncImageView/AsyncImageView.h
summary: Loads an image from an address, with something to show meanwhile.

## Usage

Morphglass has no network of its own. Give it a loader once, when the app starts.

```cpp
AsyncImageView::setLoader([](const std::string &url, AsyncImageView::Completion completion) {
    // Fetch `url` and decode it, then, on the UI thread:
    static_cast<void>(url);
    completion(nullptr);
});

auto cover = AsyncImageView::create("https://example.com/cover.jpg");
cover->setPlaceholder(std::make_shared<ActivityIndicatorView>());
cover->setFailureView(std::make_shared<ImageView>(Image::systemNamed("photo")));
```

A null image means that it failed, and `reload` tries again.

::: guidelines
+ Give the view its size before the image arrives, so nothing jumps.
- Don't show an error for a picture that is only decoration.
:::
