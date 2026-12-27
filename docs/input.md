title: Touch, Pointer & Keyboard
group: Guidelines
summary: Gestures that settle among themselves, hover, shortcuts and haptics.
demo: Pointer

## Gestures

Recognizers watch the same touches and settle which one wins. Say what you need to be different.

```cpp
class Handler final {
    public:
    void tapped() {}
    void opened() {}
};
const auto handler = std::make_shared<Handler>();

auto open = std::make_shared<TapGestureRecognizer>(2);
open->addTarget(handler, &Handler::opened);
auto select = std::make_shared<TapGestureRecognizer>();
select->addTarget(handler, &Handler::tapped);
select->requireFailureOf(open);
view->addGestureRecognizer(open);
view->addGestureRecognizer(select);
```

::: guidelines
+ Use the gestures people know: tap, swipe, pinch, long press.
+ Offer a visible control for everything a hidden gesture does.
- Don't take the edges of the screen. Going back lives there.
- Don't make a tap wait for a double tap unless you have to. It feels slow.
:::

## Pointer

Buttons and rows highlight under the pointer. Give your own views a [pointer interaction](../../components/pointer/).

```cpp
BehaviorSettings::setDesktopInteractionEnabled(true);
```

With it, letting the mouse go outside a button cancels the click. Without it, the button allows the slack a finger needs.

## Keyboard

Add the shortcuts to the screen where they work. `Primary` is Command on Apple's platforms and Control on the others.

```cpp
controller->addKeyCommand({.input = "n", .title = "New Note", .handler = [] {}});
```

::: guidelines
+ Keep the shortcuts of the system: copy, paste, undo, find, close.
+ Let Tab reach every control, and Escape close what is open.
:::

## Haptics

```cpp
const auto feedback = SelectionFeedbackGenerator::create(view);
feedback->prepare();
feedback->selectionChanged();
```

Switches, sliders and pickers have theirs. Add one only when something happens on the screen at the same time.
