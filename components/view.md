title: View
api: Views/View/View.h Views/View/EdgeInsets.h
summary: The rectangle everything is made of: it draws, lays out its subviews and receives touches.

## A view of your own

```cpp
class Avatar final : public View {
    public:
    Avatar() {
        setBackgroundColor(Color::systemGray());
        setClipsToBounds(true);
        setCornerConfiguration(CornerConfiguration::capsule());
    }

    lightmorph::Size sizeThatFits(lightmorph::Size) const override {
        return {44, 44};
    }

    protected:
    void layoutSubviews() override {
        View::layoutSubviews();
        if (!photo_->superview()) {
            addSubview(photo_);
        }
        photo_->setFrame(bounds());
    }

    private:
    std::shared_ptr<ImageView> photo_ = std::make_shared<ImageView>();
};
auto avatar = std::make_shared<Avatar>();
avatar->setFrame({20, 20, 44, 44});
view->addSubview(avatar);
```

Layout is direct: a view says how large it wants to be in `sizeThatFits` and places its subviews in `layoutSubviews`. There are no constraints to solve.

## Things to know

- Views are created with `std::make_shared`. A view owns its subviews and holds its superview weakly.
- `setNeedsLayout` asks for a layout before the next frame. `layoutIfNeeded` does it now.
- Everything runs on one thread, the one that owns the window.

::: guidelines
+ Keep to the safe area and the layout margins, so nothing ends under a bar or a rounded corner.
+ Use a stack or a grid before writing a layout.
- Don't call `layoutSubviews` yourself.
:::
