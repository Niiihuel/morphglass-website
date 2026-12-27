//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#include "Film/Opening.h"
#include "Film/ClipView.h"
#include "Film/Devices.h"
#include "Film/Showcase.h"
#include "KitGallery/Darwin/KitGallery/Gallery/GalleryScene.h"
#include "Morphglass/Views/Label/Label.h"
#include "Morphglass/Views/LiquidLens/LiquidLensView.h"
#include "Morphglass/Views/SegmentedControl/SegmentedControl.h"
#include "Morphglass/Views/BarButtonItem/BarButtonItem.h"
#include "Morphglass/Views/Slider/Slider.h"
#include "Morphglass/Views/Toolbar/Toolbar.h"
#include <algorithm>
#include <array>
#include <cmath>

using namespace morphglass;

double track(double at, const std::vector<Moment> &keys) {
    if (at <= keys.front().at) {
        return keys.front().value;
    }
    for (size_t i = 1; i < keys.size(); ++i) {
        if (at < keys[i].at) {
            const double t = (at - keys[i - 1].at) / (keys[i].at - keys[i - 1].at);
            return std::lerp(keys[i - 1].value, keys[i].value, t * t * (3 - 2 * t));
        }
    }
    return keys.back().value;
}

namespace {
// The drop, before it is enlarged.
constexpr double dropSize = 64;
constexpr const char *name = "Morphglass";
// The number is that of the gallery's version.
const std::array<std::string, 3> phrases{
    "Interfaces in C++20.", std::to_string(galleryComponentCount()) + " components.", "One glass."
};
// When the drop crosses the words: from the right, back, and once more to leave none.
constexpr double sweeps[][2]{{1.36, 1.52}, {1.6, 1.74}, {1.8, 1.92}};
constexpr lightmorph::Size sliderSize{300, 34};
// Each of the segments.
constexpr double segmentWidth = 98;
// The pane, before it is enlarged.
constexpr double paneScale = 3;

double widthOf(std::string text) {
    Label label;
    label.setText(std::move(text));
    label.setFont(Font::systemFont(100, FontWeight::Semibold));
    return label.sizeThatFits({4000, 400}).width;
}
} // namespace

std::shared_ptr<Opening> Opening::create() {
    auto view = std::make_shared<Opening>();
    view->configure();
    return view;
}

void Opening::configure() {
    setBackgroundColor(Color::secondarySystemBackground());
    // Everything here is drawn larger than it is laid out.
    TraitCollection sharp;
    sharp.displayScale = 4;
    // Over the videos, in either appearance.
    TraitCollection dark = sharp;
    dark.userInterfaceStyle = UserInterfaceStyle::Dark;

    name_ = std::make_shared<Label>();
    name_->setText(name);
    name_->setFont(Font::systemFont(100, FontWeight::Semibold));
    name_->setTextColor(Color::label());
    name_->setTraitOverrides(sharp);
    const auto size = name_->sizeThatFits({4000, 400});
    name_->setBounds({0, 0, size.width, size.height});
    // The first "o", whose middle is somewhat below the line's.
    const double before = widthOf("M");
    hole_ = {(before + widthOf("Mo")) / 2, size.height * 0.56};
    addSubview(name_);

    phone_ = PhoneBody::create(phone::Model::iPhone);
    addSubview(phone_);
    window_ = std::make_shared<View>();
    window_->setClipsToBounds(true);
    window_->setBackgroundColor(Color::black());
    clip_ = std::make_shared<ClipView>();
    clip_->setDrawableSize(lightmorph::Size{2560, 1440});
    window_->addSubview(clip_);
    shade_ = std::make_shared<View>();
    shade_->setBackgroundColor(Color::black());
    window_->addSubview(shade_);
    addSubview(window_);
    front_ = PhoneFront::create(phone::Model::iPhone);
    front_->setTraitOverrides(dark);
    addSubview(front_);

    for (const auto &text : phrases) {
        auto &phrase = phrases_.emplace_back();
        phrase.width = widthOf(text);
        for (size_t i = 0; i < text.size(); ++i) {
            if (text[i] == ' ') {
                continue;
            }
            auto letter = std::make_shared<Label>();
            letter->setText(text.substr(i, 1));
            letter->setFont(Font::systemFont(100, FontWeight::Semibold));
            letter->setTextColor(Color::white());
            letter->setTraitOverrides(sharp);
            const auto room = letter->sizeThatFits({400, 400});
            letter->setBounds({0, 0, room.width, room.height});
            // With the space that the font leaves between these two.
            phrase.places.push_back(widthOf(text.substr(0, i + 1)) - room.width / 2 - phrase.width / 2);
            addSubview(letter);
            phrase.letters.push_back(std::move(letter));
        }
    }

    drop_ = std::make_shared<LiquidLensView>();
    drop_->setBounds({0, 0, dropSize, dropSize});
    drop_->setLensGeometry({dropSize / 2, dropSize / 2}, {dropSize, dropSize}, {dropSize, dropSize});
    drop_->setWarpsContentBelow(true);
    drop_->setUserInteractionEnabled(false);
    addSubview(drop_);

    slider_ = std::make_shared<Slider>();
    slider_->setBounds({0, 0, sliderSize.width, sliderSize.height});
    slider_->setMinimumTrackTintColor(Color::white());
    slider_->setValue(0.2f);
    segments_ = std::make_shared<SegmentedControl>();
    segments_->setSegments({{"Sea"}, {"Sky"}, {"Garden"}});
    for (size_t i = 0; i < segments_->numberOfSegments(); ++i) {
        segments_->setWidth(segmentWidth, i);
    }
    segments_->setSelectedSegmentIndex(0);
    pane_ = std::make_shared<LiquidLensView>();
    pane_->setWarpsContentBelow(true);
    pane_->setUserInteractionEnabled(false);
    pane_->setHidden(true);
    addSubview(pane_);
    bar_ = std::make_shared<Toolbar>();
    for (const auto &control : std::initializer_list<std::shared_ptr<View>>{slider_, bar_}) {
        control->setTraitOverrides(dark);
        addSubview(control);
    }
}

void Opening::put(View &view, lightmorph::Point center, double scale, double alpha) {
    view.setHidden(alpha <= 0);
    view.setAlpha(alpha);
    view.setCenter(center);
    view.setTransform(lightmorph::Transform3D::scale(scale, scale));
}

void Opening::say(double at, double sliderScale, bool waits) {
    const auto size = bounds().size;
    const bool narrow = size.width < 700;
    const double scale = size.width * (narrow ? 0.88 : 0.72) / phrases_.front().width;
    const double line = phrases_.front().letters.front()->bounds().size.height * scale;
    const double wide = line * 2.2;
    const lightmorph::Point middle{size.width / 2, size.height * 0.46};
    const double reach = phrases_.front().width * scale / 2 + wide * 0.6;
    double x = middle.x + track(
                              at,
                              {{1.2, reach + wide},
                               {1.32, reach},
                               {sweeps[0][0], reach},
                               {sweeps[0][1], -reach},
                               {sweeps[1][0], -reach},
                               {sweeps[1][1], reach},
                               {sweeps[2][0], reach},
                               {sweeps[2][1], -reach}}
                          );
    // A letter melts while the drop is over it.
    const auto passed = [&](size_t sweep, double place) {
        if (at <= sweeps[sweep][0] || at >= sweeps[sweep][1]) {
            return at >= sweeps[sweep][1] ? 1.0 : 0.0;
        }
        const double behind = (place - x) * (sweep % 2 ? -1 : 1) / (wide * 0.36) + 0.5;
        return track(behind, {{0, 0}, {1, 1}});
    };
    for (size_t i = 0; i < phrases_.size(); ++i) {
        const auto &phrase = phrases_[i];
        for (size_t j = 0; j < phrase.letters.size(); ++j) {
            const double place = middle.x + phrase.places[j] * scale;
            // The first ones come one after the other.
            const double turn = 0.08 * double(j) / double(phrase.letters.size());
            const double comes =
                i == 0 ? track(at, {{1.02 + turn, 0}, {1.12 + turn, 1}}) : passed(i - 1, place);
            const double goes = passed(i, place);
            put(*phrase.letters[j],
                {place, middle.y + line * 0.2 * (i == 0 ? 1 - comes : 0)},
                scale * std::lerp(0.6, 1.0, comes * (1 - goes)),
                comes * (1 - goes));
        }
    }

    // Until here it is the drop that made the screen's way in.
    if (at < 1.04) {
        return;
    }
    // In the end it is the thumb of the slider that comes.
    const auto bounds = slider_->bounds();
    const auto thumb =
        slider_->thumbRectForBounds(bounds, slider_->trackRectForBounds(bounds), slider_->value());
    const double lands = track(at, {{1.9, 0}, {2, 1}});
    x = std::lerp(
        x,
        size.width / 2 + (thumb.origin.x + thumb.size.width / 2 - bounds.size.width / 2) * sliderScale,
        lands
    );
    const double y = std::lerp(middle.y, size.height * 0.42, lands);
    drop_->setLifted(true);
    put(*drop_,
        {x, y},
        std::lerp(wide, thumb.size.width * sliderScale, lands) / dropSize,
        // It stays until the thumb is glass too.
        waits && at < 2.1 ? track(at, {{1.2, 0}, {1.22, 1}}) : track(at, {{2, 1}, {2.03, 0}}));
}

void Opening::sweep() {
    const auto edge = clipEdge();
    pane_->setHidden(!edge || window_->isHidden());
    if (!edge) {
        return;
    }
    const auto size = bounds().size;
    const lightmorph::Size pane{
        std::clamp(size.width * 0.16, 96.0, 260.0) / paneScale, size.height * 1.3 / paneScale
    };
    if (pane != pane_->bounds().size) {
        pane_->setBounds({0, 0, pane.width, pane.height});
        pane_->setLensGeometry({pane.width / 2, pane.height / 2}, pane, pane);
    }
    pane_->setLifted(true, false);
    put(*pane_, {size.width * *edge, size.height / 2}, paneScale, 1);
}

void Opening::show(
    double at, lightmorph::Rect place, lightmorph::Rect dock, double phoneScale, double away, double lift
) {
    const auto size = bounds().size;
    const bool narrow = size.width < 700;
    const lightmorph::Point middle{size.width / 2, size.height * 0.42};

    // The name, and the camera that goes into its "o".
    const auto letters = name_->bounds().size;
    const double fits = size.width * (narrow ? 0.88 : 0.7) / letters.width;
    const double scale = fits * std::exp(track(at, {{0.56, 0}, {1.02, std::log(7)}}));
    const lightmorph::Point fromMiddle{hole_.x - letters.width / 2, hole_.y - letters.height / 2};
    // The hole goes to the middle of the screen while the camera goes in.
    const double into = track(at, {{0.5, 0}, {0.86, 1}});
    const lightmorph::Point hole{
        std::lerp(middle.x + fromMiddle.x * fits, size.width / 2, into),
        std::lerp(middle.y + fromMiddle.y * fits, size.height / 2, into)
    };
    put(*name_, {hole.x - fromMiddle.x * scale, hole.y - fromMiddle.y * scale}, scale, at < 1.04 ? 1 : 0);

    // The drop comes from the right, over the letters, and stops at the hole.
    const double drop = letters.height * fits * 1.15;
    const double grown = track(at, {{0.6, 0}, {1.04, 1}});
    const double side = std::hypot(size.width, size.height) * 1.12;
    const double wide = std::exp(std::lerp(std::log(drop), std::log(side), grown));
    const double born = track(at, {{0.1, 0}, {0.22, 1}});
    const double x =
        std::lerp(middle.x + letters.width * fits * 0.5, hole.x, track(at, {{0.12, 0}, {0.56, 1}}));
    const double y = hole.y;
    // It turns to glass as the thumb of a control does under a finger.
    if (window()) {
        drop_->setLifted(born > 0);
    }
    put(*drop_, {x, y}, wide * born / dropSize, track(born, {{0, 0}, {0.3, 1}}));

    // What the drop shows comes out of the hole, and is all there is once the drop is larger than the screen.
    const double seen = wide * track(at, {{0.52, 0}, {0.74, 1}});
    lightmorph::Rect video{0, 0, size.width, size.height};
    double corner = 0;
    if (away > 0) {
        const auto mix = [away](double a, double b) { return std::lerp(a, b, away); };
        video = {
            mix(0, place.origin.x),
            mix(0, place.origin.y),
            mix(size.width, place.size.width),
            mix(size.height, place.size.height)
        };
        corner = phone::corner * phoneScale * std::min(1.0, away * 3);
    } else if (at < 1.04) {
        video = {x - seen / 2, y - seen / 2, seen, seen};
        corner = seen / 2;
    }
    window_->setFrame(video);
    roundCorners(*window_, corner);
    // It stays where it is while the drop uncovers it.
    clip_->setFrame(
        away > 0 ? lightmorph::Rect{0, 0, video.size.width, video.size.height}
                 : lightmorph::Rect{-video.origin.x, -video.origin.y, size.width, size.height}
    );
    shade_->setFrame({0, 0, video.size.width, video.size.height});
    // The phone gets its edge on the way, and at the end of it what it has over the screen.
    const lightmorph::Point center{
        video.origin.x + video.size.width / 2, video.origin.y + video.size.height / 2
    };
    phone_->fit({video.size.width / phoneScale, video.size.height / phoneScale}, corner / phoneScale, 1);
    put(*phone_, center, phoneScale, away > 0 && away < 1 ? 1 : 0);
    front_->fit(phone::screen);
    put(*front_, center, phoneScale, away < 1 ? track(away, {{0.72, 0}, {0.98, 1}}) : 0);
    // For the words over it.
    shade_->setAlpha(track(at, {{0.9, 0}, {1.1, 0.42}, {1.86, 0.42}, {2.04, 0.12}, {2.9, 0.12}, {3.1, 0}}));
    // The gallery gets ready behind it.
    setBackgroundColor(away > 0 ? Color::clear() : Color::secondarySystemBackground());
    // The phone's own screen takes over.
    window_->setAlpha(track(at, {{4.4, 1}, {4.5, 0}}));
    window_->setHidden(seen <= 0 || window_->alpha() <= 0);

    // As large as the screen lets it be.
    // The finger has the thumb before it shows, so that it is never seen white. Its glass does not fade, and
    // is a point meanwhile; at the end it goes back to one.
    const bool waits = at < 2 || lift < 1;
    const double comes = waits ? 0.01 : track(at, {{2, 0.96}, {2.12, 1}, {2.84, 1}, {2.95, 0.01}});
    const double full = std::min(size.width * (narrow ? 0.86 : 0.62) / sliderSize.width, 3.6);
    const double large = full * comes;
    const double shows = waits ? 0 : track(at, {{2, 0}, {2.05, 1}, {2.86, 1}, {2.95, 0}});
    put(*slider_, middle, large, at > 1.88 && at < 2.96 ? std::max(0.015, shows) : 0);
    say(at, full, waits);

    // The segments are in a bar. When the video turns out to be a phone's screen, its glass parts into the
    // bar that the phone has.
    if (const size_t items = at < 3 ? 0 : at < 3.94 ? 1 : 2; items != barItems_) {
        barItems_ = items;
        std::vector<std::shared_ptr<BarButtonItem>> shown;
        if (items == 1) {
            const auto item = std::make_shared<BarButtonItem>();
            item->setCustomView(segments_);
            shown = {BarButtonItem::flexibleSpace(), item, BarButtonItem::flexibleSpace()};
        } else if (items == 2) {
            shown = makeViewerItems();
        }
        bar_->setItems(std::move(shown), true);
    }
    bar_->setBounds({0, 0, dock.size.width, dock.size.height});
    const double near = std::min(size.width * (narrow ? 0.92 : 0.6) / (3 * segmentWidth), 2.9);
    const lightmorph::Point docked{
        place.origin.x + (dock.origin.x + dock.size.width / 2) * phoneScale,
        place.origin.y + (dock.origin.y + dock.size.height / 2) * phoneScale
    };
    put(*bar_,
        {std::lerp(size.width / 2, docked.x, away),
         std::lerp(size.height * (narrow ? 0.42 : 0.5), docked.y, away)},
        std::lerp(near, phoneScale, away),
        at < 3 ? 0 : window_->alpha());
}
