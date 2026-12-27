//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

// The screen that docs/first-screen.md builds, for the page to show it running. build.py checks that both are
// the same.

#pragma once

#include "Morphglass/Animation/PropertyAnimator.h"
#include "Morphglass/Controllers/ViewController.h"
#include "Morphglass/Views/Button/Button.h"
#include "Morphglass/Views/Label/Label.h"
#include <memory>
#include <string>

namespace website {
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
} // namespace website
