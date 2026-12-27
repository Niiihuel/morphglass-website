title: Your First Screen
group: Get Started
summary: A window with a navigation bar, a number, and a button that adds to it.

## A view controller

A view controller owns a screen. It makes its views in `viewDidLoad` and places them in `viewDidLayoutSubviews`. Save this as `main.cpp`.

```cpp file
#include "Morphglass/Controllers/NavigationController/NavigationController.h"
#include "Morphglass/Views/Button/Button.h"
#include "Morphglass/Views/Label/Label.h"
#include "MorphglassSDLHost.h"

using namespace morphglass;

class CounterController final : public ViewController {
    protected:
    void viewDidLoad() override {
        ViewController::viewDidLoad();
        setTitle("Counter");
        view()->setBackgroundColor(Color::systemBackground());

        count_->setText("0");
        count_->setFont(Font::systemFont(64, FontWeight::Bold));
        count_->setTextAlignment(TextAlignment::Center);
        count_->setContentTransition(ContentTransition::numericText());
        view()->addSubview(count_);

        auto configuration = ButtonConfiguration::glass(ButtonConfiguration::Style::ProminentGlass);
        configuration.title = "Add One";
        add_->setConfiguration(configuration);
        add_->addAction([this](const auto &) { add(); }, ControlEvent::PrimaryActionTriggered);
        view()->addSubview(add_);
    }

    void viewDidLayoutSubviews() override {
        ViewController::viewDidLayoutSubviews();
        const lightmorph::Rect bounds = view()->bounds();
        const double middle = bounds.size.height / 2;
        count_->setFrame({0, middle - 90, bounds.size.width, 80});
        const lightmorph::Size size = add_->sizeThatFits(bounds.size);
        add_->setFrame({(bounds.size.width - size.width) / 2, middle + 20, size.width, size.height});
    }

    private:
    void add() {
        ++value_;
        PropertyAnimator::run(Animation::snappy(), [this] { count_->setText(std::to_string(value_)); });
    }

    int value_ = 0;
    std::shared_ptr<Label> count_ = std::make_shared<Label>();
    std::shared_ptr<Button> add_ = std::make_shared<Button>();
};

int main() {
    SDLHost::Options options;
    options.title = "Counter";
    options.size = {420, 720};
    const auto host = SDLHost::create(options, [] {
        auto navigation = std::make_shared<NavigationController>();
        navigation->setViewControllers({std::make_shared<CounterController>()});
        return navigation;
    });
    if (!host) {
        return 1;
    }
    host->run();
}
```

## What happened

- The **host** opened a window and asked for its root view controller.
- The **navigation controller** drew the bar and gave the screen its safe area.
- The **button** drew its glass, took the click, and sent an action.
- The **animator** gave the label a new text, and its transition rolled the digits.

## Next

Most screens are lists. A [Collection View](../../components/collection-view/) or a [Form](../../components/form/) saves you the layout above.
