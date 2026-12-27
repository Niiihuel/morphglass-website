//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#include "Film/Devices.h"
#include "Morphglass/Resources/ResourceBundle.h"
#include "Morphglass/Images/Image.h"
#include "Morphglass/Views/GradientView/GradientView.h"
#include "Morphglass/Views/ImageView/ImageView.h"
#include "Morphglass/Views/Label/Label.h"
#include "Morphglass/Views/ShapeView/ShapeView.h"
#include "Morphglass/Views/VisualEffectView/VisualEffectView.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <utility>

using namespace morphglass;

namespace {
// The measures are those of a phone of 402 points with its edge, and here the screen has them.
constexpr double unit = 402 / 372.67;

struct Band {
    // From the phone's edge.
    double inset;
    uint32_t color;
};

// The curve of the metal as the light shows it, and the glass inside of it.
constexpr std::array bands{
    Band{0, 0x8e8e8d},
    Band{0.667, 0x989796},
    Band{1.333, 0xa7a6a5},
    Band{2, 0xbbbab9},
    Band{2.667, 0xcbcbca},
    Band{3.333, 0xd8d8d7},
    Band{3.667, 0xe1e1e0},
    Band{4, 0xe8e8e8},
    Band{4.333, 0xdfdfde},
    Band{4.667, 0xc9c8c8},
    Band{5, 0x9d9d9c},
    Band{5.333, 0x555555},
    Band{5.667, 0x000000},
};

struct Side {
    double top;
    double height;
    bool left;
};

// The action button, the volume's two and the one that puts it to sleep.
constexpr std::array sides{
    Side{185, 41.67, true},
    Side{257.33, 67.67, true},
    Side{343, 67.67, true},
    Side{280.67, 106.67, false},
};

// The one that puts it to sleep, and the volume's.
constexpr std::array androidSides{Side{269.7, 75.3, false}, Side{390.6, 131.7, false}};

Color color(uint32_t value, float part = 1) {
    const float whole = 255 / part;
    return {float(value >> 16 & 255) / whole, float(value >> 8 & 255) / whole, float(value & 255) / whole, 1};
}

// The Android phone has the same body, of a dark metal, with its own buttons.
Color metalOf(phone::Model model, uint32_t value) {
    return color(value, model == phone::Model::Android ? 0.42f : 1);
}

std::span<const Side> sidesOf(phone::Model model) {
    return model == phone::Model::Android ? std::span<const Side>(androidSides) : sides;
}

// The laptop's edge, by its distance to it.
constexpr std::array lightLid{
    Band{0, 0xd8d9db},
    Band{0.35, 0xb7b8ba},
    Band{0.7, 0x9a9b9d},
    Band{1, 0x9c9d9f},
    Band{2.5, 0x232323},
    Band{6, 0x000000}
};

// The dark ones', of a laptop and of a monitor.
constexpr std::array darkLid{
    Band{0, 0x5d6064}, Band{0.5, 0x44474b}, Band{1.2, 0x34373a}, Band{2.4, 0x101112}, Band{4, 0x000000}
};

// Around the screen of each computer: at its sides, over it and below it.
struct Edges {
    double side;
    double top;
    double bottom;
    double corner;
};

Edges edgesOf(Machine machine) {
    switch (machine) {
        case Machine::Mac:
            return {17.6, laptop::bezel, 45.4, 30.3};
        case Machine::Windows:
            return {13, 22, 40, 14};
        case Machine::Linux:
            return {11, 11, 24, 10};
    }
    return {};
}

// A plain shape at a place of its parent.
std::shared_ptr<View> piece(View &parent, lightmorph::Rect frame, double radius, Color color) {
    auto view = std::make_shared<View>();
    view->setFrame(frame);
    view->setBackgroundColor(color);
    view->layer()->setCornerRadius(radius);
    parent.addSubview(view);
    return view;
}
} // namespace

void roundCorners(View &view, double radius) {
    view.layer()->setCornerCurve(lightmorph::CornerCurve::Continuous);
    view.layer()->setCornerRadius(radius);
}

std::shared_ptr<PhoneBody> PhoneBody::create(phone::Model model) {
    auto body = std::make_shared<PhoneBody>();
    body->model_ = model;
    const auto metal = [model](uint32_t value) { return metalOf(model, value); };
    for (const auto &side : sidesOf(model)) {
        // Its edge catches the light as the one of the metal does.
        const auto button = GradientView::create(
            Gradient::linear(
                Gradient::evenly({metal(0x8e8e8d), metal(0xbbbab9), metal(0xe8e8e8), metal(0xc9c8c8)}),
                {side.left ? 1.0 : 0.0, 0.5},
                {side.left ? 0.0 : 1.0, 0.5}
            )
        );
        button->setClipsToBounds(true);
        button->layer()->setCornerRadius(1.5);
        body->addSubview(button);
        body->buttons_.push_back(button);
    }
    for (const auto &band : bands) {
        body->bands_.push_back(piece(*body, {}, 0, metal(band.color)));
    }
    const auto &edge = body->bands_.front()->layer();
    edge->setShadowOpacity(0.22f);
    edge->setShadowRadius(44);
    edge->setShadowOffset({0, 26});
    return body;
}

void PhoneBody::fit(lightmorph::Size screen, double corner, double part) {
    const double edge = phone::bezel * part;
    const lightmorph::Size whole{screen.width + 2 * edge, screen.height + 2 * edge};
    setBounds({0, 0, whole.width, whole.height});
    for (size_t i = 0; i < bands_.size(); ++i) {
        const double inset = bands[i].inset * unit * part;
        bands_[i]->setFrame({inset, inset, whole.width - 2 * inset, whole.height - 2 * inset});
        roundCorners(*bands_[i], corner + edge - inset);
    }
    // They go in while it stretches.
    const double width = 3 * unit * std::clamp(part * 4 - 3, 0.0, 1.0);
    for (size_t i = 0; i < buttons_.size(); ++i) {
        const auto &[top, height, left] = sidesOf(model_)[i];
        buttons_[i]->setHidden(width <= 0);
        buttons_[i]->setFrame({left ? -width : whole.width - 1, top * unit, width + 1, height * unit});
    }
}

std::shared_ptr<MachineBody> MachineBody::create(Machine machine) {
    auto body = std::make_shared<MachineBody>();
    body->machine_ = machine;
    const bool mac = machine == Machine::Mac;
    const auto metal = [&body](std::vector<GradientStop> stops, lightmorph::CornerRadii corners) {
        const auto view = GradientView::create(Gradient::linear(std::move(stops)));
        view->setClipsToBounds(true);
        view->layer()->setCornerRadii(corners);
        body->addSubview(view);
        return view;
    };
    // Of a dark metal, with the same light.
    const auto dark = [&metal](lightmorph::CornerRadii corners) {
        return metal(
            {{color(0x75787c), 0},
             {color(0x55585c), 0.06},
             {color(0x4a4d51), 0.5},
             {color(0x2c2e31), 0.85},
             {color(0x3d4044), 1}},
            corners
        );
    };
    if (machine == Machine::Linux) {
        // The neck is behind the screen.
        body->hinge_ = dark({});
        body->base_ = dark({5, 3, 3, 5});
    }
    for (int i = 0; i < 2 && machine != Machine::Linux; ++i) {
        body->feet_.push_back(
            metal({{color(0x6e6f71), 0}, {color(0xa3a4a6), 0.7}, {color(0x8e8f91), 1}}, {0, 5, 5, 0})
        );
    }
    for (const auto &band : mac ? std::span<const Band>(lightLid) : darkLid) {
        const auto view = piece(*body, {}, 0, color(band.color));
        const double radius = std::max(0.0, edgesOf(machine).corner - band.inset);
        const double below = machine == Machine::Linux ? radius : 0;
        view->layer()->setCornerRadii({radius, below, below, radius});
        body->bands_.push_back(view);
    }
    if (machine == Machine::Linux) {
        return body;
    }
    body->hinge_ = metal({{color(0x1d1d1d), 0}, {color(0x060606), 1}}, {});
    if (!mac) {
        body->base_ = dark({2, 12, 12, 2});
        return body;
    }
    body->base_ = metal(
        {{color(0xf0f1f3), 0},
         {color(0xd6d7d9), 0.02},
         {color(0xd0d1d3), 0.2},
         {color(0xcecfd1), 0.42},
         {color(0xc3c4c6), 0.55},
         {color(0xa8a9ab), 0.64},
         {color(0x8e8f91), 0.74},
         {color(0x858688), 0.84},
         {color(0x9fa0a2), 0.92},
         {color(0xc9cacc), 1}},
        {3, 19, 19, 3}
    );
    body->scoop_ = metal({{color(0xc4c5c7), 0}, {color(0xdcddde), 0.5}, {color(0xf3f4f6), 1}}, {0, 9, 9, 0});
    return body;
}

lightmorph::Rect MachineBody::lid(lightmorph::Size screen) const {
    const auto edges = edgesOf(machine_);
    return {-edges.side, -edges.top, screen.width + 2 * edges.side, screen.height + edges.top + edges.bottom};
}

void MachineBody::fit(lightmorph::Size screen) {
    const auto whole = lid(screen);
    const double bottom = whole.origin.y + whole.size.height;
    for (size_t i = 0; i < bands_.size(); ++i) {
        const double inset = machine_ == Machine::Mac ? lightLid[i].inset : darkLid[i].inset;
        const double below = machine_ == Machine::Linux ? inset : 0;
        bands_[i]->setFrame(
            {whole.origin.x + inset,
             whole.origin.y + inset,
             whole.size.width - 2 * inset,
             whole.size.height - inset - below}
        );
    }
    if (machine_ == Machine::Linux) {
        hinge_->setFrame({screen.width / 2 - 62, bottom - 10, 124, 74});
        base_->setFrame({screen.width / 2 - 150, bottom + 60, 300, 12});
        return;
    }
    hinge_->setFrame({whole.origin.x + 6, bottom - 34, whole.size.width - 12, 34});
    const double width = whole.size.width + 212;
    base_->setFrame({whole.origin.x - 106, bottom - 7, width, 42.2});
    if (scoop_) {
        scoop_->setFrame({screen.width / 2 - 91, bottom - 7, 182, 14.9});
    }
    for (size_t i = 0; i < feet_.size(); ++i) {
        const double x = i == 0 ? whole.origin.x - 40 : whole.origin.x + whole.size.width - 40;
        feet_[i]->setFrame({x, bottom + 33, 80, 8.5});
    }
}

std::shared_ptr<View> makeSystemBar(Machine machine) {
    constexpr double width = laptop::screen.width;
    constexpr double height = laptop::screen.height;
    auto screen = std::make_shared<View>();
    screen->setBounds({0, 0, width, height});
    const auto text = [&](const char *words,
                          lightmorph::Rect frame,
                          TextAlignment alignment,
                          Color color,
                          FontWeight weight = FontWeight::Medium) {
        const auto label = std::make_shared<Label>();
        label->setText(words);
        label->setFont(Font::systemFont(12, weight));
        label->setTextColor(color);
        label->setTextAlignment(alignment);
        label->setFrame(frame);
        screen->addSubview(label);
    };
    const auto symbol = [&](const char *name, lightmorph::Rect frame, Color tint) {
        const auto view = std::make_shared<ImageView>(Image::systemNamed(
            name,
            ImageSymbolConfiguration::withPointSize(frame.size.height, ImageSymbolWeight::Semibold)
                .applying(ImageSymbolConfiguration::withDisplayScale(4))
        ));
        view->setContentGravity(lightmorph::ContentGravity::ResizeAspect);
        view->setTintColor(tint);
        view->setFrame(frame);
        screen->addSubview(view);
    };
    if (machine == Machine::Windows) {
        // Its bar is at the bottom, and lets the picture through: a start button, the search, and what is
        // open in the middle of it.
        constexpr double bar = 46;
        constexpr double middle = height - bar / 2;
        const auto material = std::make_shared<VisualEffectView>(
            BlurEffect::effectWithStyle(BlurEffectStyle::SystemThickMaterialLight)
        );
        material->setFrame({0, height - bar, width, bar});
        screen->addSubview(material);
        piece(*screen, {0, height - bar, width, 0.75}, 0, Color::white().withAlphaComponent(0.6f));
        const auto ink = color(0x1b1b1f);
        constexpr std::array apps{"image", "mail", "calendar", "video", "notebook", "settings"};
        constexpr double place = 38;
        constexpr double field = 132;
        double x = (width - place * double(apps.size() + 2) - field - 8) / 2;
        symbol("square.grid.2x2.fill", {x + 7.5, middle - 11.5, 23, 23}, color(0x0a78d6));
        x += place;
        piece(*screen, {x, middle - 15, field, 30}, 15, Color::white().withAlphaComponent(0.72f));
        symbol("magnifyingglass", {x + 10, middle - 6.5, 13, 13}, ink);
        text("Search", {x + 30, middle - 8, 80, 16}, TextAlignment::Left, color(0x5b5b62));
        x += field + 8;
        symbol("folder.fill", {x + 7, middle - 12, 24, 24}, color(0xf7b928));
        x += place;
        // The first of them is the window's.
        piece(*screen, {x + 1, middle - 18, 36, 36}, 5, Color::white().withAlphaComponent(0.6f));
        piece(*screen, {x + 11, height - 6.5, 16, 3}, 1.5, color(0x0a78d6));
        const auto bundle = ResourceBundle::fromResourceNamed("Site.resources");
        for (const std::string app : apps) {
            if (bundle) {
                const auto view = std::make_shared<ImageView>(Image::named(app, *bundle));
                view->setFrame({x + 7, middle - 12, 24, 24});
                screen->addSubview(view);
            }
            x += place;
        }
        symbol("chevron.up", {width - 172, middle - 5.5, 11, 11}, ink);
        symbol("wifi", {width - 148, middle - 7, 15, 14}, ink);
        symbol("speaker.wave.3.fill", {width - 126, middle - 7, 16, 14}, ink);
        text("9:41 AM", {width - 106, middle - 15, 68, 15}, TextAlignment::Right, ink, FontWeight::Regular);
        text("12/26/2026", {width - 106, middle, 68, 15}, TextAlignment::Right, ink, FontWeight::Regular);
        symbol("bell.fill", {width - 28, middle - 7, 14, 14}, ink);
        return screen;
    }
    const bool mac = machine == Machine::Mac;
    piece(*screen, {0, 0, width, 26}, 0, Color::black().withAlphaComponent(mac ? 0.3f : 1.0f));
    const auto white = Color::white();
    symbol("wifi", {width - (mac ? 172.0 : 34.0), 5, 18, 16}, white);
    if (mac) {
        text("Gallery", {20, 5, 60, 16}, TextAlignment::Left, white, FontWeight::Bold);
        double x = 82;
        for (const auto &[name, room] :
             {std::pair{"File", 40}, {"Edit", 42}, {"View", 46}, {"Window", 64}, {"Help", 40}}) {
            text(name, {x, 5, double(room), 16}, TextAlignment::Left, white);
            x += room;
        }
        text("Sat Dec 26  9:41 AM", {width - 150, 5, 132, 16}, TextAlignment::Right, white);
    } else {
        // Its desktops, and the clock in the middle.
        piece(*screen, {14, 9, 30, 8}, 4, white);
        piece(*screen, {50, 9, 8, 8}, 4, white.withAlphaComponent(0.5f));
        piece(*screen, {64, 9, 8, 8}, 4, white.withAlphaComponent(0.5f));
        text("Dec 26  9:41", {width / 2 - 60, 5, 120, 16}, TextAlignment::Center, white, FontWeight::Bold);
    }
    return screen;
}

std::shared_ptr<PhoneFront> PhoneFront::create(phone::Model model) {
    auto front = std::make_shared<PhoneFront>();
    front->model_ = model;
    front->setUserInteractionEnabled(false);
    const bool android = model == phone::Model::Android;
    // One has an island, and the other a hole as large as its camera.
    front->island_ = android ? piece(*front, {0, 0, 28, 28}, 14, Color::black())
                             : piece(*front, {0, 0, 134.5, 38.8}, 19.4, Color::black());
    const auto camera = piece(
        *front->island_,
        android ? lightmorph::Rect{3.9, 3.9, 20.2, 20.2} : lightmorph::Rect{101, 9.3, 20.2, 20.2},
        10.1,
        color(0x0a0d10)
    );
    const auto lens = piece(*camera, {4.7, 4.7, 10.8, 10.8}, 5.4, color(0x0d0b30));
    piece(*lens, {3, 2, 4.8, 4.8}, 2.4, color(0x3b3a8f));

    const auto time = std::make_shared<Label>();
    time->setText("9:41");
    time->setFont(Font::systemFont(17, FontWeight::Semibold));
    time->setTextAlignment(TextAlignment::Center);
    time->setBounds({0, 0, 80, 22});
    front->addSubview(time);
    front->clock_ = time;

    const auto state = std::make_shared<View>();
    state->setBounds({0, 0, 78, 13});
    for (int i = 0; i < 4; ++i) {
        const double height = 4.2 + 2.6 * i;
        piece(*state, {4.8 * i, 12.4 - height, 3.2, height}, 1, Color::label());
    }
    const auto wifi = std::make_shared<ImageView>(Image::systemNamed(
        "wifi",
        ImageSymbolConfiguration::withPointSize(15, ImageSymbolWeight::Bold)
            .applying(ImageSymbolConfiguration::withDisplayScale(4))
    ));
    wifi->setTintColor(Color::label());
    wifi->setContentGravity(lightmorph::ContentGravity::ResizeAspect);
    wifi->setFrame({23.5, -1.5, 20, 16});
    state->addSubview(wifi);
    const auto battery = ShapeView::create(Shape::roundedRectangle(3.8), std::nullopt);
    battery->setStroke(Color::secondaryLabel());
    battery->setFrame({49.5, 0.5, 24, 12});
    state->addSubview(battery);
    piece(*state, {51, 2, 21, 9}, 2.5, Color::label());
    piece(*state, {75.2, 4.4, 1.5, 4.2}, 0.75, Color::secondaryLabel());
    front->addSubview(state);
    front->state_ = state;

    front->line_ = piece(*front, {0, 0, android ? 116.0 : 144.0, android ? 4.0 : 5.0}, 2.5, Color::label());
    return front;
}

void PhoneFront::fit(lightmorph::Size screen) {
    setBounds({0, 0, screen.width, screen.height});
    const double middle = 15.4 + 19.4;
    island_->setCenter({screen.width / 2, middle});
    // Each one in the middle of its side of the island, or at the edges.
    const double side = model_ == phone::Model::Android ? 62 : (screen.width / 2 - 67.25) / 2 + 4;
    clock_->setCenter({side, middle});
    state_->setCenter({screen.width - side, middle});
    line_->setCenter({screen.width / 2, screen.height - 10.5});
}
