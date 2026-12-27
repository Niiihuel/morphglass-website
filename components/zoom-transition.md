title: Zoom Transition
api: Controllers/Transition/ZoomTransition.h Controllers/ViewController.h
summary: A screen that grows out of the view that opened it, and can be dragged back into it.

## Usage

Say which view the screen comes from. It works both pushed and presented.

```cpp
auto thumbnail = std::make_shared<ImageView>();
auto photo = std::make_shared<ViewController>();
photo->setPreferredTransition(ZoomTransition{
    .sourceView = [weak = std::weak_ptr<View>(thumbnail)](ViewController &) { return weak.lock(); },
    .interactiveDismissShouldBegin = {},
});
controller->navigationController()->pushViewController(photo);
```

The provider runs again on the way back. Return the thumbnail of the photo that is on screen now, and the transition lands there.

::: guidelines
+ Use it when the two screens show the same thing at two sizes.
- Don't use it from a row of text to an unrelated page. A push says that better.
:::
