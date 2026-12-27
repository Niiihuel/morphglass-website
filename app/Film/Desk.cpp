//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#include "Film/Desk.h"
#include "Film/ClipView.h"
#include "Film/Devices.h"
#include "Film/Opening.h"
#include "Morphglass/Images/Image.h"
#include "Morphglass/Views/ImageView/ImageView.h"
#include "Morphglass/Views/Label/Label.h"
#include "Morphglass/Views/Slider/Slider.h"
#include "Morphglass/Views/Switch/Switch.h"
#include "Morphglass/Views/VisualEffectView/VisualEffectView.h"
#include "Morphglass/VisualEffects/GlassContainerEffect.h"
#include "Morphglass/VisualEffects/GlassEffect.h"
#include <algorithm>
#include <cmath>

using namespace morphglass;

std::shared_ptr<Desk> Desk::create() {
    auto desk = std::make_shared<Desk>();
    desk->setUserInteractionEnabled(false);
    for (size_t i = 0; i < desk->bodies_.size(); ++i) {
        desk->bodies_[i] = MachineBody::create(Machine(i));
        desk->bodies_[i]->layer()->setAnchorPoint({0, 0});
        desk->addSubview(desk->bodies_[i]);
        desk->bars_[i] = makeSystemBar(Machine(i));
        desk->bars_[i]->layer()->setAnchorPoint({0, 0});
    }
    desk->window_ = std::make_shared<View>();
    desk->window_->setClipsToBounds(true);
    desk->window_->setBackgroundColor(Color::black());
    desk->clip_ = std::make_shared<ClipView>();
    desk->clip_->setDrawableSize(lightmorph::Size{2560, 1440});
    desk->window_->addSubview(desk->clip_);
    desk->shade_ = std::make_shared<View>();
    desk->shade_->setBackgroundColor(Color::black());
    desk->window_->addSubview(desk->shade_);
    for (const auto &bar : desk->bars_) {
        desk->window_->addSubview(bar);
    }
    desk->notch_ = std::make_shared<View>();
    desk->notch_->setBackgroundColor(Color::black());
    desk->window_->addSubview(desk->notch_);
    desk->addSubview(desk->window_);
    return desk;
}

void Desk::show(lightmorph::Rect place, double part, double dim, Machine machine) {
    const auto size = bounds().size;
    const double scale = place.size.width / laptop::screen.width;
    screen_ = {
        place.origin.x * part,
        place.origin.y * part,
        std::lerp(size.width, place.size.width, part),
        std::lerp(size.height, place.size.height, part)
    };
    const double bar = track(part, {{0.7, 0}, {1, 1}});
    for (size_t i = 0; i < bodies_.size(); ++i) {
        const bool here = part > 0 && Machine(i) == machine;
        bodies_[i]->setHidden(!here);
        bars_[i]->setHidden(!here || bar <= 0);
        if (!here) {
            continue;
        }
        const lightmorph::Size fitted{screen_.size.width / scale, screen_.size.height / scale};
        bodies_[i]->fit(fitted);
        const auto lid = bodies_[i]->lid(fitted);
        lid_ = {
            screen_.origin.x + lid.origin.x * scale,
            screen_.origin.y + lid.origin.y * scale,
            lid.size.width * scale,
            lid.size.height * scale
        };
        bodies_[i]->setBounds({0, 0, fitted.width, fitted.height});
        bodies_[i]->setCenter(screen_.origin);
        bodies_[i]->setTransform(lightmorph::Transform3D::scale(scale, scale));
        bars_[i]->setAlpha(bar);
        bars_[i]->setCenter({0, 0});
        bars_[i]->setTransform(lightmorph::Transform3D::scale(scale, scale));
    }
    const double corner = (machine == Machine::Mac ? laptop::corner : 0) * scale * std::min(1.0, part * 4);
    window_->setFrame(screen_);
    window_->layer()->setCornerRadii({corner, 0, 0, corner});
    clip_->setFrame({0, 0, screen_.size.width, screen_.size.height});
    shade_->setFrame({0, 0, screen_.size.width, screen_.size.height});
    shade_->setAlpha(dim);
    // The camera's, which comes from the edge.
    const double height = 20.3 * scale;
    notch_->setHidden(part <= 0 || machine != Machine::Mac);
    notch_->setFrame({(screen_.size.width - 118.1 * scale) / 2, -height * (1 - bar), 118.1 * scale, height});
    notch_->layer()->setCornerRadii({0, 6.3 * scale, 6.3 * scale, 0});
}

namespace {
// The pieces are circles of this size, or as long as two of them and the gap.
constexpr double unit = 72;
constexpr double gap = 14;
constexpr double columns = 4;
constexpr double rows = 2;

double lengthOf(double places) {
    return places * unit + (places - 1) * gap;
}

std::shared_ptr<ImageView> makeSymbol(const char *name, double size, Color tint) {
    // Its outline is as sharp as the largest scale needs.
    auto view = std::make_shared<ImageView>(Image::systemNamed(
        name,
        ImageSymbolConfiguration::withPointSize(size, ImageSymbolWeight::Medium)
            .applying(ImageSymbolConfiguration::withDisplayScale(6))
    ));
    view->setContentGravity(lightmorph::ContentGravity::ResizeAspect);
    view->setTintColor(tint);
    return view;
}
} // namespace

void Drops::add(double column, double row, double columns, std::function<void(double, double)> layout) {
    pieces_.push_back({nullptr, column, row, columns, std::move(layout)});
}

std::shared_ptr<Drops> Drops::create() {
    auto drops = std::make_shared<Drops>();
    drops->container_ = std::make_shared<VisualEffectView>(GlassContainerEffect::effectWithSpacing(gap));
    drops->addSubview(drops->container_);
    std::vector<std::vector<std::shared_ptr<View>>> contents;

    // A title and what it is, after a symbol on a disc.
    const auto disc = std::make_shared<View>();
    disc->setBackgroundColor(Color::systemBlue());
    const auto waves = makeSymbol("wifi", 20, Color::white());
    disc->addSubview(waves);
    const auto title = std::make_shared<Label>();
    title->setText("Wi-Fi");
    const auto detail = std::make_shared<Label>();
    detail->setText("Harbor");
    detail->setTextColor(Color::secondaryLabel());
    contents.push_back({disc, title, detail});
    drops->add(0, 0, 2, [=](double scale, double height) {
        const double side = 44 * scale;
        disc->setFrame({14 * scale, (height - side) / 2, side, side});
        disc->layer()->setCornerRadius(side / 2);
        waves->setFrame({side * 0.22, side * 0.22, side * 0.56, side * 0.56});
        title->setFont(Font::systemFont(15 * scale, FontWeight::Semibold));
        detail->setFont(Font::systemFont(13 * scale, FontWeight::Regular));
        title->setFrame({70 * scale, height / 2 - 19 * scale, 80 * scale, 20 * scale});
        detail->setFrame({70 * scale, height / 2 + 1 * scale, 80 * scale, 18 * scale});
    });
    double column = 2;
    for (const auto *name : {"camera.fill", "bell.fill"}) {
        const auto symbol = makeSymbol(name, 26, Color::label());
        contents.push_back({symbol});
        drops->add(column++, 0, 1, [=](double scale, double height) {
            const double side = 30 * scale;
            symbol->setFrame({(height - side) / 2, (height - side) / 2, side, side});
        });
    }
    // The controls keep their own size, and are enlarged.
    drops->night_ = std::make_shared<Switch>();
    const auto night = std::make_shared<Label>();
    night->setText("Night");
    contents.push_back({night, drops->night_});
    drops->add(0, 1, 2, [night, control = drops->night_.get()](double scale, double height) {
        night->setFont(Font::systemFont(15 * scale, FontWeight::Semibold));
        night->setFrame({20 * scale, height / 2 - 11 * scale, 60 * scale, 22 * scale});
        const auto size = control->sizeThatFits({});
        control->setBounds({0, 0, size.width, size.height});
        control->setCenter({lengthOf(2) * scale - (14 + size.width / 2) * scale, height / 2});
        control->setTransform(lightmorph::Transform3D::scale(scale, scale));
    });
    drops->brightness_ = std::make_shared<Slider>();
    drops->brightness_->setValue(0.85f);
    const auto sun = makeSymbol("sun.max.fill", 20, Color::label());
    contents.push_back({sun, drops->brightness_});
    drops->add(2, 1, 2, [sun, control = drops->brightness_.get()](double scale, double height) {
        const double side = 22 * scale;
        sun->setFrame({16 * scale, (height - side) / 2, side, side});
        control->setBounds({0, 0, 90, 34});
        control->setCenter({(46 + 45) * scale, height / 2});
        control->setTransform(lightmorph::Transform3D::scale(scale, scale));
    });
    for (size_t i = 0; i < contents.size(); ++i) {
        const auto effect = GlassEffect::effectWithStyle(GlassEffectStyle::Regular);
        effect->setInteractive(true);
        const auto glass = std::make_shared<VisualEffectView>(effect);
        for (const auto &view : contents[i]) {
            glass->contentView()->addSubview(view);
        }
        drops->container_->contentView()->addSubview(glass);
        drops->pieces_[i].glass = glass;
    }
    return drops;
}

void Drops::show(double born, double parted, double scale) {
    setHidden(born <= 0);
    if (born <= 0) {
        return;
    }
    const auto size = bounds().size;
    container_->setFrame(bounds());
    if (scale != scale_) {
        scale_ = scale;
        // Those that are at their place have just let go of each other.
        container_->setEffect(GlassContainerEffect::effectWithSpacing(gap * 0.9 * scale));
    }
    const lightmorph::Point origin{
        (size.width - lengthOf(columns) * scale) / 2, (size.height - lengthOf(rows) * scale) / 2
    };
    for (size_t i = 0; i < pieces_.size(); ++i) {
        const auto &piece = pieces_[i];
        // One leaves after the other.
        const double from = 0.12 * double(i);
        const double part = track(parted, {{from, 0}, {from + 0.52, 1}});
        const double drop = unit * 1.25 * scale * born;
        const double height = std::lerp(drop, unit * scale, part);
        const double width = std::lerp(drop, lengthOf(piece.columns) * scale, part);
        const lightmorph::Point center{
            std::lerp(
                size.width / 2,
                origin.x + (piece.column * (unit + gap) + lengthOf(piece.columns) / 2) * scale,
                part
            ),
            std::lerp(size.height / 2, origin.y + (piece.row * (unit + gap) + unit / 2) * scale, part)
        };
        piece.glass->setFrame({center.x - width / 2, center.y - height / 2, width, height});
        piece.glass->setContinuousCornerRadius(height / 2);
        piece.layout(scale, height);
        const double seen = track(part, {{0.6, 0}, {1, 1}});
        for (const auto &view : piece.glass->contentView()->subviews()) {
            view->setAlpha(seen);
        }
    }
}
