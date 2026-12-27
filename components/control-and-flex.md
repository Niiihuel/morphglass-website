title: Control & Flex
gallery: Control & Flex
api: Views/Control/Control.h Interactions/FlexInteraction/FlexInteraction.h
summary: The base of every control, and the interaction that makes surfaces give under a finger.

## A control of your own

Subclass `Control` to get tracking, states, target actions, keyboard shortcuts and pointer effects. Draw the state, and send an event when the value changes.

```cpp
class Heart final : public Control {
    public:
    Heart() {
        icon_->setUserInteractionEnabled(false);
        addAction([](const std::shared_ptr<Control> &sender) {
            sender->setSelected(!sender->isSelected());
            sender->sendActionsForControlEvents(ControlEvent::ValueChanged);
        }, ControlEvent::TouchUpInside);
    }

    protected:
    void layoutSubviews() override {
        if (!icon_->superview()) {
            addSubview(icon_);
        }
        icon_->setFrame(bounds());
    }

    void stateDidChange() override {
        icon_->setImage(Image::systemNamed(isSelected() ? "heart.fill" : "heart"));
        icon_->setAlpha(isHighlighted() ? 0.5 : 1);
    }

    private:
    std::shared_ptr<ImageView> icon_ = std::make_shared<ImageView>(Image::systemNamed("heart"));
};
auto heart = std::make_shared<Heart>();
```

## Flex

`FlexInteraction` stretches a view towards the finger and lets it spring back. Interactive glass has it built in.

```cpp
auto card = std::make_shared<View>();
auto flex = std::make_shared<FlexInteraction>();
flex->setPreferredVariant(FlexVariant::Large);
card->addInteraction(flex);
```

::: guidelines
+ Send `ValueChanged` only for what people do, not when code sets the value.
+ Give every state a look: highlighted, selected and disabled.
- Don't flex a surface that does nothing when it is pressed.
:::
