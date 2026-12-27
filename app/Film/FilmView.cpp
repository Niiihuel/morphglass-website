//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#include "Film/FilmView.h"
#include "KitGallery/Darwin/KitGallery/Gallery/Wallpaper/GalleryWallpaper.h"
#include "Film/ClipView.h"
#include "Film/Desk.h"
#include "Film/Devices.h"
#include "Film/Opening.h"
#include "Film/Showcase.h"
#include "Morphglass/Application/Window.h"
#include "Morphglass/Application/WindowScene.h"
#include "Morphglass/Controllers/InspectorController/InspectorController.h"
#include "Morphglass/Controllers/NavigationController/NavigationController.h"
#include "Morphglass/Testing/TouchDigitizer.h"
#include "Morphglass/Views/DatePicker/DatePicker.h"
#include "Morphglass/Views/BarButtonItem/BarButtonItem.h"
#include "Morphglass/Views/Button/Button.h"
#include "Morphglass/Views/SegmentedControl/SegmentedControl.h"
#include "Morphglass/Views/Slider/Slider.h"
#include "Morphglass/Views/Switch/Switch.h"
#include "Morphglass/Views/Table/Table.h"
#include "Morphglass/Views/TableView/TableView.h"
#include "Morphglass/Views/TimelineView/TimelineView.h"
#include "Morphglass/Views/Toolbar/Toolbar.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <emscripten/emscripten.h>
#include <functional>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using namespace morphglass;

// clang-format off
EM_JS(double, film_position, (), {
    return globalThis.morphglassFilm ?? Number(new URLSearchParams(location.search).get("at"));
});
// clang-format on

namespace {
// What a finger does.
struct Stroke {
    std::shared_ptr<View> view;
    // In the view's coordinates.
    lightmorph::Point from;
    lightmorph::Point to;
    double seconds = 0.14;
    // With the other button of a mouse.
    bool secondary = false;
    // It leaves with the speed that it has.
    bool flicks = false;
};

// A slider that the finger holds for a part of the film, and where it takes it.
struct Hold {
    std::function<std::shared_ptr<Slider>()> slider;
    double from = 0;
    double to = 0;
    std::vector<Moment> values;
};

// Where the pointer of the desktop is at a moment, if what it goes to is there.
struct Stop {
    double at = 0;
    std::function<std::optional<lightmorph::Point>()> place;
};

// Where the window is.
struct Pose {
    double scale = 1;
    lightmorph::Point center;
};

// Something that changes in the showcase: how the film wants it now, how it is, and what takes it there.
struct Deed {
    std::function<size_t()> wanted;
    std::function<size_t()> current;
    std::function<void(size_t)> set;
    // Without a stroke it is set.
    std::function<std::optional<Stroke>(size_t)> stroke = {};
};

lightmorph::Point middleOf(const View &view) {
    const auto bounds = view.bounds();
    return {bounds.origin.x + bounds.size.width / 2, bounds.origin.y + bounds.size.height / 2};
}

// What is laid out larger than the place that it is scaled to, which is no reason to keep off its edges.
class Pane final : public View {
    protected:
    ScreenEdge edgesPropagatingSafeAreaInsetsToSubviews() const override {
        return ScreenEdge::None;
    }
};

constexpr lightmorph::Size windowSize{1180, 760};
// Where the page is a phone's.
constexpr lightmorph::Size smallWindowSize{900, 720};
// Wider than this a screen is not a phone's.
constexpr double regularWidth = 640;
// What is open in the gallery when it appears, and what the film opens later.
constexpr size_t video = 0;
constexpr size_t button = 1;
// Under the pointer, and the one whose menu opens.
constexpr size_t dunes = 2;
// The gallery's part of the film begins here, and its moments count from it.
constexpr double gallery = 3;

// Where the camera has the phone while something visits it: at which side of a wide page, which shows all of
// it, and on a narrow one how near, and what part of the phone's height is in the middle.
struct Stand {
    double side;
    double near;
    double focus;
};

// The film waits here while the gallery has visitors, each in an act of its own: a sheet, an alert, wheels, a
// search that is a tab, one that is in a page, and a tip.
constexpr double visits = 7.9;
constexpr std::array<Stand, 6> stands{
    {{0.7, 1, 0.5}, {0.3, 1.36, 0.5}, {0.7, 1.3, 0.74}, {0.3, 1, 0.5}, {0.7, 1.3, 0.3}, {0.3, 1.3, 0.3}}
};

// The last act goes from a device to the next, which is on the other side of it. The page changes its words
// in the middle of each turn (landing.html).
constexpr double tour = 15;
constexpr std::array<std::pair<double, double>, 3> turns{{{0.15, 0.22}, {0.33, 0.4}, {0.74, 0.81}}};
// Between them the window of the last computer is a phone again.
constexpr std::pair homecoming{0.5, 0.58};

class FilmView final : public View {
    public:
    static std::shared_ptr<FilmView> create() {
        auto view = std::make_shared<FilmView>();
        view->configure();
        return view;
    }

    void advance(TimelineView::Date date) {
        const double now = std::chrono::duration<double>(date.time_since_epoch()).count();
        const double wanted = film_position();
        // Follows the page a little behind it, for a wheel's steps not to show.
        const double elapsed = started_ ? std::clamp(now - last_, 0.0, 0.1) : 1000;
        started_ = started_ ? started_ : now;
        last_ = now;
        const double next = wanted + (page_ - wanted) * std::exp(-elapsed * 9);
        const auto dock = dockOfToolbar();
        // How far the finger has the slider's thumb lifted, which shows once it is glass.
        const double lift = held_ && held_->hold == 0 ? std::min(1.0, (now - held_->since) / 0.3) : 0;
        if (std::abs(next - page_) > 0.0002 || dock != dock_ || lift != lift_) {
            lift_ = lift;
            page_ = next;
            at_ = page_ - std::clamp(page_ - visits, 0.0, double(stands.size()));
            dock_ = dock;
            show();
        }
        prepare(now - started_);
        playClips();
        showcase_->perform(now);
        scrollList();
        search();
        work(now);
    }

    // Where the phone's screen has its toolbar.
    lightmorph::Rect dockOfToolbar() const {
        const auto bar = showcase_->navigation()->toolbar();
        const auto corner = bar->convertPointToView({0, 0}, screen_).value_or(lightmorph::Point{});
        const auto size = bar->bounds().size;
        return {corner.x, corner.y, size.width, size.height};
    }

    // The screen holds the showcase.
    void openPhone(const std::shared_ptr<ViewController> &screen, const std::shared_ptr<Showcase> &showcase) {
        place_ = screen;
        showcase_ = showcase;
        showcase_->setSidebarHidden(true);
        device_ = std::make_shared<Pane>();
        for (const auto model : {phone::Model::iPhone, phone::Model::Android}) {
            bodies_[size_t(model)] = PhoneBody::create(model);
            device_->addSubview(bodies_[size_t(model)]);
        }
        // What the gallery presents comes over it, and stays inside of the screen.
        screen_ = std::make_shared<View>();
        screen_->setClipsToBounds(true);
        screen->setView(screen_);
        screen->addChild(showcase_);
        screen_->addSubview(showcase_->view());
        showcase_->didMoveToParent(screen);
        device_->addSubview(screen_);
        TraitCollection sharp;
        sharp.displayScale = 4;
        for (const auto model : {phone::Model::iPhone, phone::Model::Android}) {
            const auto front = PhoneFront::create(model);
            front->setTraitOverrides(sharp);
            device_->addSubview(front);
            fronts_[size_t(model)] = front;
        }
        for (auto &slice : slices_) {
            slice = std::make_shared<View>();
            addSubview(slice);
        }
        addSubview(desk_);
        addSubview(device_);
        addSubview(drops_);
        stretch(0, windowSize);
        // The screen of the phone is what the opening showed.
        addSubview(opening_);
        play();
    }

    // Gives the showcase the traits of its size.
    std::function<void(bool regular)> adapt;

    protected:
    void layoutSubviews() override {
        View::layoutSubviews();
        show();
    }

    private:
    void configure() {
        setClipsToBounds(true);
        setBackgroundColor(Color::secondarySystemBackground());
        photograph_ = std::make_shared<GalleryWallpaperView>(GalleryWallpaper::Sunset);
        photograph_->setOverrideUserInterfaceStyle(UserInterfaceStyle::Light);
        addSubview(photograph_);
        opening_ = Opening::create();
        desk_ = Desk::create();
        drops_ = Drops::create();
        drops_->brightness()->addAction([this](const auto &) { show(); }, ControlEvent::ValueChanged);
        drops_->night()->addAction([this](const auto &) { dress(); }, ControlEvent::ValueChanged);
        dress();
    }

    // The desktop has a night, whatever the page's appearance is.
    void dress() {
        const auto style = drops_->night()->isOn() ? UserInterfaceStyle::Dark : UserInterfaceStyle::Light;
        View::animate(0.6, [&] { drops_->setOverrideUserInterfaceStyle(style); });
        show();
    }

    // The phone grows into a window, a part of the way. What is in it adapts by itself.
    void stretch(double part, lightmorph::Size window) {
        const lightmorph::Size size{
            std::lerp(phone::screen.width, window.width, part),
            std::lerp(phone::screen.height, window.height, part)
        };
        const auto model = at_ >= half(turns[2]) ? phone::Model::Android : phone::Model::iPhone;
        if (size == screen_->bounds().size && model == model_) {
            return;
        }
        model_ = model;
        const double edge = std::lerp(phone::bezel, 0, part);
        const double corner = std::lerp(phone::corner, 28, part);
        device_->setBounds({0, 0, size.width + 2 * edge, size.height + 2 * edge});
        const auto &body = bodies_[size_t(model)];
        body->fit(size, corner, 1 - part);
        body->setCenter({edge + size.width / 2, edge + size.height / 2});
        // What the clock and the line at the bottom take, and the edge of a window.
        place_.lock()->setAdditionalSafeAreaInsets({std::lerp(60, 12, part), 0, std::lerp(28, 0, part), 0});
        screen_->setFrame({edge, edge, size.width, size.height});
        showcase_->view()->setFrame({0, 0, size.width, size.height});
        roundCorners(*screen_, corner);
        const double status = std::max(0.0, 1 - part * 5);
        for (size_t i = 0; i < fronts_.size(); ++i) {
            const bool here = i == size_t(model);
            bodies_[i]->setHidden(!here);
            fronts_[i]->setHidden(!here || status <= 0);
            fronts_[i]->setAlpha(status);
            fronts_[i]->fit(size);
            fronts_[i]->setCenter(body->center());
        }
        if (const bool regular = size.width > regularWidth; regular != regular_) {
            regular_ = regular;
            adapt(regular);
            screen_->layoutIfNeeded();
            // The bar that takes the other's place comes in sight.
            const auto bar = showcase_->tabBar();
            if (works_) {
                View::performWithoutAnimation([&] { bar->setAlpha(0); });
                View::animate(0.3, [&] { bar->setAlpha(1); });
            }
        }
    }

    // The pictures go to the device the first time they show, which takes longer than a frame. All of them do
    // behind the name, as the window and then as each page of the phone.
    void prepare(double since) {
        const size_t step = at_ > gallery || since > 1.8 ? prepared : size_t(since / 0.3);
        if (step != step_) {
            step_ = step;
            show();
        }
    }

    bool prepares() const {
        return step_ < prepared;
    }

    // In the order in which they have to come undone. What needs another thing first waits for it.
    void play() {
        const auto navigation = [this] { return showcase_->navigation(); };
        const auto tab = [this] {
            const auto &tabs = showcase_->tabs();
            return size_t(std::ranges::find(tabs, showcase_->selectedTab()) - tabs.begin());
        };
        const auto opened = [navigation] { return navigation()->viewControllers().size() > 1; };
        // The search makes it small too.
        const auto minimized = [=, this] {
            return !regular_ && tab() != search_ && showcase_->tabBar()->isMinimized();
        };
        // Its lens jumps to another segment, and what is behind it changes.
        const auto &segments = opening_->segments();
        deeds_.push_back(
            {[this]() -> size_t { return at_ < 3.3    ? 0
                                         : at_ < 3.56 ? 1
                                                      : 2; },
             [segments] { return segments->selectedSegmentIndex().value_or(0); },
             [segments](size_t index) { segments->setSelectedSegmentIndex(index); },
             [segments, this](size_t index) -> std::optional<Stroke> {
                 if (at_ < 3.1 || at_ > 3.9) {
                     return std::nullopt;
                 }
                 const auto place = segments->segmentFrames()[index];
                 const lightmorph::Point middle{
                     place.origin.x + place.size.width / 2, place.origin.y + place.size.height / 2
                 };
                 return Stroke{segments, middle, middle};
             }}
        );
        const auto during = [this](double from, double to) {
            return at_ >= gallery + from && at_ < gallery + to;
        };

        // What comes over the gallery. A finger pulls the sheet up, turns the wheels and presses the alert.
        deeds_.push_back(
            {[=, this]() -> size_t {
                 // They come to the first tab, which a jump in the page may find in the middle of a change.
                 if (showcase_->visitor() == Visit::None &&
                     (prepares() || tab() != 0 || opened() || navigation()->isTransitioning())) {
                     return size_t(Visit::None);
                 }
                 return size_t(
                     visiting(0, 0.12, 0.66)   ? Visit::Sheet
                     : visiting(1, 0.12, 0.56) ? Visit::Alert
                     : visiting(2, 0.1, 0.68)  ? Visit::Picker
                     : visiting(5, 0.12, 0.6)  ? Visit::Tip
                     : at_ >= tour + 0.6       ? Visit::Picker
                                               : Visit::None
                 );
             },
             [this] { return size_t(showcase_->visitor()); },
             [this](size_t visit) {
                 turns_ = 0;
                 pulled_ = false;
                 showcase_->receive(Visit(visit));
             },
             [this](size_t) -> std::optional<Stroke> {
                 if (showcase_->visitor() != Visit::Alert || !visiting(1, 0.5, 0.7)) {
                     return std::nullopt;
                 }
                 // On Cancel, which is at the left.
                 const auto alert = showcase_->presentedViewController()->view();
                 const auto size = alert->bounds().size;
                 const lightmorph::Point cancel{size.width * 0.27, size.height - 38};
                 return Stroke{alert, cancel, cancel};
             }}
        );
        deeds_.push_back(
            {[this]() -> size_t { return showcase_->visitor() == Visit::Sheet && visiting(0, 0.32, 0.66); },
             [this]() -> size_t { return pulled_; },
             [this](size_t up) {
                 pulled_ = up;
                 if (showcase_->visitor() == Visit::Sheet) {
                     showcase_->pullUp(up);
                 }
             }}
        );
        deeds_.push_back(
            {[this]() -> size_t {
                 return showcase_->visitor() != Visit::Picker ? turns_
                        : visiting(2, 0.2, 0.32)              ? 1
                        : visiting(2, 0.32, 0.44)             ? 2
                        : visiting(2, 0.44, 0.7)              ? 3
                        : at_ >= tour + 0.9                   ? 3
                        : at_ >= tour + 0.82                  ? 2
                        : at_ >= tour + 0.66                  ? 1
                                                              : 0;
             },
             [this] { return turns_; },
             [](size_t) {},
             [this](size_t turn) -> std::optional<Stroke> {
                 // The month, the day and the year.
                 const size_t wheel = std::max(turn, turns_) - 1;
                 const double way = turn > turns_ ? -90 : 90;
                 turns_ = turn;
                 const auto &wheels = showcase_->wheels();
                 const auto size = wheels->bounds().size;
                 const double x = size.width * std::array{0.3, 0.58, 0.82}[wheel];
                 return Stroke{
                     .view = wheels,
                     .from = {x, size.height / 2 - way / 2},
                     .to = {x, size.height / 2 + way / 2},
                     .seconds = 0.11,
                     .flicks = true
                 };
             }}
        );

        // The menu of the picture that is open. A tap opens it, and one outside of it closes it.
        deeds_.push_back(
            {[=, this] { return during(4.5, 4.74) && opened_ == 2 && !navigation()->isTransitioning(); },
             [this] { return menuShows_; },
             [](size_t) {},
             [=, this](size_t shows) -> std::optional<Stroke> {
                 menuShows_ = shows;
                 const auto page = navigation()->topViewController();
                 const auto items = page->toolbarItems();
                 const auto button = items.empty() ? nullptr : items.back()->view();
                 if (!button) {
                     return std::nullopt;
                 }
                 const auto view = shows ? button : page->view();
                 const auto middle = middleOf(*view);
                 const lightmorph::Point place{middle.x, shows ? middle.y : middle.y * 0.5};
                 return Stroke{view, place, place};
             }}
        );
        // The menu of a picture in the grid, which a pointer opens with its other button.
        deeds_.push_back(
            {[=, this] {
                 return regular_ && during(6.36, 6.68) && tab() == 0 && !opened() &&
                        !navigation()->isTransitioning();
             },
             [this] { return pictureMenuShows_; },
             [this](size_t shows) {
                 // Only the pointer opens it.
                 if (!shows) {
                     pictureMenuShows_ = false;
                     showcase_->dismissMenu(dunes);
                 }
             },
             [this](size_t shows) -> std::optional<Stroke> {
                 const auto cover = shows ? showcase_->cover(dunes) : nullptr;
                 if (!cover) {
                     return std::nullopt;
                 }
                 pictureMenuShows_ = true;
                 return Stroke{cover, middleOf(*cover), middleOf(*cover), 0.14, true};
             }}
        );
        // The controls of the glass that is open. They have no place without it.
        const auto works = [=, this] {
            return opened_ == 3 && opened() && showcase_->studio() && !navigation()->isTransitioning();
        };
        deeds_.push_back(
            {[=, this] { return works() ? during(7.02, 8) : inspects_; },
             [this] { return inspects_; },
             [this](size_t shows) {
                 inspects_ = shows;
                 inspected_ = last_;
                 showcase_->studio()->controller->setInspectorPresented(shows);
             }}
        );
        deeds_.push_back(
            {[=, this]() -> size_t { return works()               ? during(7.66, 8)
                                            : showcase_->studio() ? clear()
                                                                  : 0; },
             [this] { return showcase_->studio() ? clear() : 0; },
             [this](size_t clear) {
                 const auto &style = showcase_->studio()->style;
                 style->setSelectedSegmentIndex(clear);
                 style->sendActionsForControlEvents(ControlEvent::ValueChanged);
             },
             [this](size_t clear) -> std::optional<Stroke> {
                 const auto &style = showcase_->studio()->style;
                 const auto place = style->segmentFrames()[clear];
                 const lightmorph::Point middle{
                     place.origin.x + place.size.width / 2, place.origin.y + place.size.height / 2
                 };
                 return Stroke{style, middle, middle};
             }}
        );
        deeds_.push_back(
            {[=, this]() -> size_t {
                 return works()               ? during(7.74, 8)
                        : showcase_->studio() ? showcase_->studio()->tint->isOn()
                                              : 0;
             },
             [this]() -> size_t { return showcase_->studio() ? showcase_->studio()->tint->isOn() : 0; },
             [this](size_t on) {
                 const auto &tint = showcase_->studio()->tint;
                 tint->setOn(on, true);
                 tint->sendActionsForControlEvents(ControlEvent::ValueChanged);
             },
             [this](size_t) -> std::optional<Stroke> {
                 const auto &tint = showcase_->studio()->tint;
                 return Stroke{tint, middleOf(*tint), middleOf(*tint)};
             }}
        );
        // The night of the desktop, with its own switch, as soon as the finger leaves the brightness.
        deeds_.push_back(
            {[=] { return during(9.86, 20); },
             [this]() -> size_t { return drops_->night()->isOn(); },
             [this](size_t on) {
                 drops_->night()->setOn(on);
                 dress();
             },
             [=, this](size_t) -> std::optional<Stroke> {
                 const auto &night = drops_->night();
                 return during(9.6, 10.4) ? std::optional(Stroke{night, middleOf(*night), middleOf(*night)})
                                          : std::nullopt;
             }}
        );
        // The gallery begins with the video open, and later a finger opens a picture, and a pointer the
        // video again, which has room for a piece of glass now.
        deeds_.push_back(
            {[=, this]() -> size_t {
                 if (navigation()->isTransitioning() || tab() != 0 || minimized()) {
                     return opened_;
                 }
                 return prepares()                      ? 0
                        : during(-gallery, 1.74)        ? 1
                        : during(4.2, 4.86)             ? 2
                        : regular_ && during(6.86, 7.9) ? 3
                                                        : 0;
             },
             [this] { return opened_; },
             [=, this](size_t opens) {
                 if (opened()) {
                     navigation()->popViewController(true);
                     opened_ = 0;
                 } else if (opens) {
                     inspects_ = false;
                     showcase_->open(opens == 2 ? button : video, during(1, 20));
                     opened_ = opens;
                 }
             },
             [=, this](size_t opens) -> std::optional<Stroke> {
                 const auto cover =
                     opens >= 2 && !opened() ? showcase_->cover(opens == 2 ? button : video) : nullptr;
                 const auto place =
                     cover ? cover->convertPointToView(middleOf(*cover), window()) : std::nullopt;
                 if (!place || place->x < 0 || place->x > window()->bounds().size.width) {
                     return std::nullopt;
                 }
                 opened_ = opens;
                 inspects_ = false;
                 return Stroke{cover, middleOf(*cover), middleOf(*cover)};
             }}
        );
        // The grid scrolls, and the bar minimizes. Only a person's scroll does that.
        deeds_.push_back(
            {[=] { return during(3.4, 3.78) && tab() == 0 && !opened(); },
             minimized,
             [](size_t) {},
             [this](size_t down) -> std::optional<Stroke> {
                 // Where the camera sees the phone, however near it is.
                 const auto at = [](double height) {
                     return lightmorph::Point{phone::screen.width / 2, phone::screen.height * height};
                 };
                 return down ? Stroke{screen_, at(0.8), at(0.4), 0.5}
                             : Stroke{screen_, at(0.76), at(0.9), 0.25};
             }}
        );
        // The lens jumps to the next tabs, and all the way back.
        deeds_.push_back(
            {[=, this]() -> size_t {
                 if (opened() || minimized() || navigation()->isTransitioning()) {
                     return tab();
                 }
                 return prepares()                      ? step_ % 3
                        : visiting(3, 0.08, 0.7)        ? search_
                        : visiting(4, -0.12, 0.8)       ? 1
                        : during(2.3, 2.46)             ? 1
                        : during(2.46, 2.62)            ? 2
                        : regular_ && during(7.96, 9.1) ? 3
                        : at_ < half(turns[0])          ? 0
                        : machine() == Machine::Windows ? 1
                                                        : 0;
             },
             tab,
             [this](size_t index) { showcase_->setSelectedTab(showcase_->tabs()[index]); },
             [this](size_t index) -> std::optional<Stroke> {
                 if (regular_ || showcase_->selectedTab() == showcase_->tabs()[search_]) {
                     return std::nullopt;
                 }
                 const auto &items = showcase_->tabBar()->itemViews();
                 const auto item = index == search_ ? items.back() : items[index];
                 // The camera may be too near to see the bar.
                 const auto place = item->convertPointToView(middleOf(*item), window());
                 if (!place || !window()->pointInside(*place)) {
                     return std::nullopt;
                 }
                 return Stroke{item, middleOf(*item), middleOf(*item)};
             }}
        );
        // The title of a column sorts the list.
        const auto column = [this]() -> size_t {
            const auto &table = showcase_->table();
            return table && table->sort() ? table->sort()->column : 0;
        };
        deeds_.push_back(
            {[=, this]() -> size_t {
                 return tab() != 3 || navigation()->isTransitioning() ? column() : during(8.62, 9.1);
             },
             column,
             [this](size_t column) { showcase_->sortTable(column); },
             [=, this](size_t index) -> std::optional<Stroke> {
                 const auto &table = showcase_->table();
                 const auto title = table->columnFrames()[index];
                 const lightmorph::Point middle{
                     title.origin.x + 40, table->safeAreaInsets().top + title.origin.y + title.size.height / 2
                 };
                 return Stroke{table, middle, middle};
             }}
        );
        deeds_.push_back(
            {[=, this] { return regular_ && during(5.27, 20); },
             [this] { return regular_ && !showcase_->isSidebarHidden(); },
             [this](size_t shown) { showcase_->setSidebarHidden(!shown, true); }}
        );

        const auto studio = [this](std::shared_ptr<Slider> Studio::*slider) {
            return [this, slider]() -> std::shared_ptr<Slider> {
                const auto &studio = showcase_->studio();
                // Once it has come.
                const bool there = opened_ == 3 && inspects_ && last_ - inspected_ > 0.6;
                return there && studio ? (*studio).*slider : nullptr;
            };
        };
        holds_ = {
            // Its thumb is glass from the drop that it was until it goes.
            {[this] { return opening_->slider(); }, 1.9, 2.95, {{2.16, 0.2}, {2.5, 0.82}, {2.74, 0.45}}},
            {studio(&Studio::size), 10.22, 10.42, {{10.24, 0.35}, {10.4, 0.85}}},
            {studio(&Studio::corners), 10.48, 10.62, {{10.5, 1}, {10.6, 0.2}}},
            {[this] { return drops_->brightness(); },
             12.54,
             12.8,
             {{12.56, 0.85}, {12.68, 0.3}, {12.78, 0.85}}}
        };
        travel();
    }

    // The way of the pointer over the window.
    void travel() {
        const auto stage = [this](double x, double y) {
            return [this, x, y]() -> std::optional<lightmorph::Point> {
                return convertPointToView({bounds().size.width * x, bounds().size.height * y}, window());
            };
        };
        const auto cover = [this](size_t card, double x = 0, double y = 0) {
            return [this, card, x, y]() -> std::optional<lightmorph::Point> {
                const auto view = showcase_->cover(card);
                auto place = view ? view->convertPointToView(middleOf(*view), window()) : std::nullopt;
                return place ? std::optional(lightmorph::Point{place->x + x, place->y + y}) : std::nullopt;
            };
        };
        const auto thumb = [this](size_t hold) {
            return [this, hold]() -> std::optional<lightmorph::Point> {
                const auto slider = holds_[hold].slider();
                return slider ? slider->convertPointToView(thumbOf(*slider, slider->value()), window())
                              : std::nullopt;
            };
        };
        const auto control = [this](auto Studio::*field, double x) {
            return [this, field, x]() -> std::optional<lightmorph::Point> {
                const auto &studio = showcase_->studio();
                if (!studio || opened_ != 3) {
                    return std::nullopt;
                }
                const auto &view = *((*studio).*field);
                const auto bounds = view.bounds();
                return view.convertPointToView({bounds.size.width * x, bounds.size.height / 2}, window());
            };
        };
        const auto title = [this]() -> std::optional<lightmorph::Point> {
            const auto &table = showcase_->table();
            if (!table || !table->window()) {
                return std::nullopt;
            }
            const auto place = table->columnFrames()[1];
            return table->convertPointToView(
                {place.origin.x + 40, table->safeAreaInsets().top + place.size.height / 2}, window()
            );
        };
        stops_ = {
            {9.02, stage(0.8, 1.04)},
            {9.14, cover(button)},
            {9.22, cover(button)},
            {9.32, cover(dunes)},
            {9.44, cover(dunes)},
            {9.5, cover(dunes, 90, 40)},
            {9.62, cover(dunes, 90, 150)},
            {9.8, cover(video)},
            {9.92, cover(video)},
            {10.18, thumb(1)},
            {10.44, thumb(1)},
            {10.48, thumb(2)},
            {10.62, thumb(2)},
            {10.65, control(&Studio::style, 0.75)},
            {10.7, control(&Studio::style, 0.75)},
            {10.73, control(&Studio::tint, 0.5)},
            {10.9, control(&Studio::tint, 0.5)},
            {11.2, stage(0.62, 0.4)},
            {11.5, stage(0.62, 0.4)},
            {11.6, title},
            {11.76, title},
            {11.9, stage(0.7, 1.04)}
        };
    }

    // The library draws the pointer, which takes the shape of what it is over.
    void hover(double now) {
        const auto scene = window()->windowScene();
        const bool shows = regular_ && at_ >= stops_.front().at && at_ < stops_.back().at;
        if (scene->drawsPointer() != shows) {
            if (!shows) {
                scene->dispatchHover({.location = pointer_, .exited = true, .timestamp = now});
            }
            scene->setDrawsPointer(shows);
            pointer_ = {-1, -1};
        }
        if (!shows || stroke_ || held_) {
            return;
        }
        const auto next = std::ranges::find_if(stops_, [this](const Stop &stop) { return stop.at > at_; });
        const auto last = std::prev(next);
        const auto to = next->place();
        const auto from = last->place();
        if (!to && !from) {
            return;
        }
        const double part = track(at_, {{last->at, 0}, {next->at, 1}});
        const auto a = from.value_or(to.value_or(lightmorph::Point{}));
        const auto b = to.value_or(a);
        const lightmorph::Point place{std::lerp(a.x, b.x, part), std::lerp(a.y, b.y, part)};
        if (place != pointer_) {
            pointer_ = place;
            scene->dispatchHover({.location = place, .timestamp = now});
        }
    }

    // Whether it is that part of the act of a visitor.
    bool visiting(size_t visit, double from, double to) const {
        const double act = page_ - std::ceil(visits) - double(visit);
        return act >= from && act < to;
    }

    // What the finger would type.
    void search() {
        const auto typed = [this](size_t visit, std::string words, double from, double to) {
            const double part = track(page_ - std::ceil(visits) - double(visit), {{from, 0}, {to, 1}});
            return words.substr(0, size_t(std::lround(part * double(words.size()))));
        };
        const auto selected = showcase_->selectedTab();
        if (selected == showcase_->tabs()[search_]) {
            showcase_->search(typed(3, "bar", 0.26, 0.44), visiting(3, 0.08, 0.7));
        } else if (selected == showcase_->tabs()[1]) {
            const bool active = visiting(4, 0.12, 0.66);
            showcase_->search(active ? typed(4, "st", 0.26, 0.44) : "", active);
        }
    }

    bool clear() const {
        return showcase_->studio()->style->selectedSegmentIndex() == 1;
    }

    // One finger works the showcase, with the touches that the window would get from a hand: a lens lifts,
    // goes and lands, a page scrolls and a cover opens.
    void work(double now) {
        if (stroke_) {
            const double part = std::min(1.0, (now - strokeBegan_) / stroke_->seconds);
            const double eased = stroke_->flicks ? part : part * part * (3 - 2 * part);
            const lightmorph::Point at{
                std::lerp(stroke_->from.x, stroke_->to.x, eased),
                std::lerp(stroke_->from.y, stroke_->to.y, eased)
            };
            const auto &view = stroke_->view;
            if (part >= 1) {
                touch(PointerPhase::Ended, *view, at, now);
                stroke_.reset();
                strokeEnded_ = now;
            } else if (stroke_->from != stroke_->to) {
                touch(PointerPhase::Moved, *view, at, now);
            }
            return;
        }
        if (!window() || (now - strokeEnded_ < 0.45 && !prepares())) {
            return;
        }
        hold(now);
        hover(now);
        // One comes or goes at a time.
        const auto passing = [this] {
            const auto visitor = showcase_->presentedViewController();
            return visitor && visitor->isTransitioning();
        };
        if (held_ || passing()) {
            return;
        }
        // What was so when the page opened needs no finger.
        const bool first = !std::exchange(works_, true);
        for (const auto &deed : deeds_) {
            const size_t wanted = deed.wanted();
            if (wanted == deed.current()) {
                continue;
            }
            stroke_ = first || prepares() || !deed.stroke ? std::nullopt : deed.stroke(wanted);
            if (stroke_) {
                strokeBegan_ = now;
                secondary_ = stroke_->secondary;
                touch(PointerPhase::Began, *stroke_->view, stroke_->from, now);
                return;
            }
            deed.set(wanted);
            // Meanwhile the gallery takes no other page.
            if (passing()) {
                return;
            }
        }
    }

    static lightmorph::Point thumbOf(const Slider &slider, float value) {
        const auto bounds = slider.bounds();
        const auto place = slider.thumbRectForBounds(bounds, slider.trackRectForBounds(bounds), value);
        return {place.origin.x + place.size.width / 2, place.origin.y + place.size.height / 2};
    }

    double widthOf(const View &view) const {
        const auto width = view.bounds().size.width;
        return view.convertPointToView({width, 0}, window())->x -
               view.convertPointToView({0, 0}, window())->x;
    }

    // While its scene lasts the finger has the thumb of a slider, and goes where the page's scroll takes it.
    void hold(double now) {
        for (size_t i = 0; i < holds_.size(); ++i) {
            const auto &[get, from, to, values] = holds_[i];
            const auto slider = get();
            const bool held = held_ && held_->hold == i;
            if (!slider) {
                if (held) {
                    held_.reset();
                }
                continue;
            }
            const float wanted = float(track(at_, values));
            const float last = held ? held_->value : slider->value();
            // A hand has its own speed, and does not let go before it gets there.
            // It takes the thumb first, and moves it when it is lifted.
            const bool lifts = held && now - held_->since < 0.35;
            const float value = lifts ? last : std::clamp(wanted, last - 0.05f, last + 0.05f);
            const bool holds = (at_ >= from && at_ < to) || (held && std::abs(wanted - value) > 0.001f);
            if (!held && (!holds || held_)) {
                if (std::abs(last - wanted) > 0.001f) {
                    slider->setValue(wanted);
                    slider->sendActionsForControlEvents(ControlEvent::ValueChanged);
                }
                continue;
            }
            if (!held) {
                secondary_ = false;
                held_ = Held{i, thumbOf(*slider, last), last, last, now, widthOf(*slider)};
                touch(PointerPhase::Began, *slider, held_->start, now);
                continue;
            }
            // The value follows the finger along the whole track.
            const double length = slider->trackRectForBounds(slider->bounds()).size.width;
            // A slider that took another size since the finger came has it take the thumb again.
            const double wide = widthOf(*slider);
            if (value != held_->value && wide != held_->wide) {
                held_->wide = wide;
                held_->start = thumbOf(*slider, held_->value);
                held_->first = held_->value;
                touch(PointerPhase::Ended, *slider, held_->start, now);
                touch(PointerPhase::Began, *slider, held_->start, now);
            }
            const lightmorph::Point place{held_->start.x + (value - held_->first) * length, held_->start.y};
            if (!holds || value != held_->value) {
                touch(holds ? PointerPhase::Moved : PointerPhase::Ended, *slider, place, now);
            }
            held_->value = value;
            if (!holds) {
                held_.reset();
                strokeEnded_ = now;
            }
        }
    }

    void touch(PointerPhase phase, const View &view, lightmorph::Point point, double now) {
        const auto place = view.convertPointToView(point, window());
        if (!place) {
            return;
        }
        PointerEvent event{1, phase, *place, now};
        if (window()->windowScene()->drawsPointer()) {
            pointer_ = *place;
            event.kind = PointerKind::Mouse;
            event.buttons = uint32_t(secondary_ ? EventButtonMask::Secondary : EventButtonMask::Primary);
        }
        window()->sendEvent(digitizer_.frame(event));
    }

    // The camera: the opening, the phone that was around it, nearer to its bar, back until it is whole, and
    // it grows into a window.
    void show() {
        const auto size = bounds().size;
        if (size.width <= 0 || size.height <= 0 || !device_) {
            return;
        }
        const double p = at_ - gallery;
        const bool narrow = size.width < 700;
        photograph_->setFrame(bounds());
        const double evening = track(p, {{4.88, 0}, {5.12, 1}});
        const double desk = track(at_, {{11.86, 0}, {12.06, 1}});
        photograph_->setAlpha(evening);
        photograph_->setHidden(evening <= 0 || desk >= 1);

        const double home = track(at_, {{tour + homecoming.first, 0}, {tour + homecoming.second, 1}});
        const double grown = step_ == 0 ? 1 : home > 0 ? 1 - home : track(p, {{4.92, 0}, {5.24, 1}});
        const auto window = narrow ? smallWindowSize : windowSize;
        stretch(grown, window);
        // The phone with its frame.
        constexpr lightmorph::Size whole{
            phone::screen.width + 2 * phone::bezel, phone::screen.height + 2 * phone::bezel
        };
        const double near = narrow ? size.width * 0.94 / whole.width
                                   : std::min(size.width * 0.6 / whole.width, size.height * 0.6 / 310);
        // So wide that the menu of its toolbar, which keeps its own size, leaves the other end free.
        const double far = narrow ? near * 0.96 : size.height * 0.86 / whole.height;
        const double last =
            std::min(size.width * (narrow ? 0.92 : 0.82) / window.width, size.height * (narrow ? 0.56 : 0.54) / window.height);
        double scale = std::exp(track(
            p,
            {{1.86, std::log(far)},
             {2.22, std::log(near)},
             {2.96, std::log(near * (narrow ? 1.06 : 1.1))},
             {3.32, std::log(far)}}
        ));
        scale = std::lerp(scale, last, grown);
        const double x =
            narrow ? 0.5
                   : track(p, {{1.86, 0.7}, {2.22, 0.5}, {2.96, 0.5}, {3.32, 0.7}, {4.92, 0.7}, {5.24, 0.5}});
        const double low = narrow ? 0.57 : track(p, {{1.86, 0.95}, {2.22, 0.62}, {2.96, 0.64}, {3.32, 0.95}});
        lightmorph::Point center{
            size.width * x,
            std::lerp(
                size.height * low - whole.height * scale / 2, size.height * (narrow ? 0.3 : 0.345), grown
            )
        };
        if (at_ == visits) {
            // To the next stand once each of them left.
            const double act = page_ - std::ceil(visits);
            const auto way = [act, narrow](double Stand::*field, double first, double last) {
                std::vector<Moment> keys{{visits - std::ceil(visits), first}};
                for (size_t i = 0; i < stands.size(); ++i) {
                    const Stand stand = narrow ? stands[i] : Stand{stands[i].side, 1, 0.5};
                    keys.push_back({double(i) + 0.08, stand.*field});
                    keys.push_back({double(i) + 0.76, stand.*field});
                }
                keys.push_back({visits - std::ceil(visits) + double(stands.size()), last});
                return track(act, keys);
            };
            const double low = narrow ? 0.34 : 0.5;
            const double focus =
                way(&Stand::focus,
                    0.5 + (size.height * low - center.y) / (whole.height * scale),
                    0.5 + (size.height * low - center.y) / (whole.height * scale));
            scale *= way(&Stand::near, 1, 1);
            center = {
                narrow ? center.x : size.width * way(&Stand::side, x, x),
                size.height * low - (focus - 0.5) * whole.height * scale
            };
        }
        if (grown >= 1 && step_ >= prepared) {
            const auto pose = poseOf(size, window, {scale, center}, narrow);
            scale = pose.scale;
            center = pose.center;
        } else if (home > 0) {
            // From the last computer to the hand.
            const auto from = poseOf(size, window, {scale, center}, narrow);
            const double part = home;
            scale = std::lerp(from.scale, size.height * (narrow ? 0.54 : 0.82) / whole.height, part);
            // To the middle at last, for the wall.
            const double x = narrow ? 0.5 : track(at_, {{tour + 0.86, 0.7}, {tour + 0.97, 0.5}});
            center = {
                std::lerp(from.center.x, size.width * x, part),
                std::lerp(from.center.y, size.height * (narrow ? 0.33 : 0.5), part)
            };
        }
        const double here = track(at_, {{11.86, 1}, {12, 0}, {14.24, 0}, {14.36, 1}});
        showDesk(size, desk * (1 - track(home, {{0, 0}, {0.6, 1}})), narrow);

        const auto evenings = at_ < 12.1 || home > 0.5        ? UserInterfaceStyle::Unspecified
                              : machine() == Machine::Windows ? UserInterfaceStyle::Light
                              : machine() == Machine::Linux   ? UserInterfaceStyle::Dark
                              : drops_->night()->isOn()       ? UserInterfaceStyle::Dark
                                                              : UserInterfaceStyle::Light;
        if (evenings != device_->overrideUserInterfaceStyle()) {
            device_->setOverrideUserInterfaceStyle(evenings);
        }
        // The clock is over the video, which is dark, and then over the gallery.
        const auto style = p < 1.76 ? UserInterfaceStyle::Dark : UserInterfaceStyle::Unspecified;
        if (style != fronts_[0]->overrideUserInterfaceStyle()) {
            fronts_[0]->setOverrideUserInterfaceStyle(style);
        }

        // The video leaves the edges of the window and turns out to be the screen of a phone.
        const double away = track(p, {{1, 0}, {1.4, 1}});
        const lightmorph::Size held{phone::screen.width * scale, phone::screen.height * scale};
        opening_->setFrame(bounds());
        opening_->show(
            at_,
            {center.x - held.width / 2, center.y - held.height / 2, held.width, held.height},
            dock_,
            scale,
            away,
            lift_
        );
        opening_->setHidden(p >= 1.5);
        device_->setHidden((away < 1 && !prepares()) || here <= 0);
        device_->setAlpha(here);
        device_->setCenter(center);
        turn(size, scale, center, narrow);
    }

    static double half(const std::pair<double, double> &turn) {
        return tour + (turn.first + turn.second) / 2;
    }

    // The computer of the last acts.
    Machine machine() const {
        return at_ < half(turns[0]) ? Machine::Mac : at_ < half(turns[1]) ? Machine::Windows : Machine::Linux;
    }

    // Turns the device. Halfway its side is all that there is to see, and then comes the next one.
    void turn(lightmorph::Size size, double scale, lightmorph::Point center, bool narrow) {
        using lightmorph::Transform3D;
        double angle = 0;
        for (const auto &[from, to] : turns) {
            angle += track(at_, {{tour + from, 0}, {tour + to, std::numbers::pi}});
        }
        angle = std::fmod(angle, std::numbers::pi);
        const auto still = Transform3D::scale(scale, scale);
        for (const auto &slice : slices_) {
            slice->setHidden(angle == 0);
        }
        desk_->setTransform(Transform3D::identity);
        device_->setTransform(still);
        if (angle == 0) {
            return;
        }
        const bool computer = at_ < tour + homecoming.first;
        const auto frame = [center, scale](lightmorph::Size size) {
            return lightmorph::Rect{
                center.x - size.width * scale / 2,
                center.y - size.height * scale / 2,
                size.width * scale,
                size.height * scale
            };
        };
        const auto whole = computer ? desk_->lid() : frame(bodies_[size_t(model_)]->bounds().size);
        const auto screen = computer ? desk_->screen() : whole;
        const lightmorph::Point axis{
            screen.origin.x + screen.size.width / 2, screen.origin.y + screen.size.height / 2
        };
        const double depth = whole.size.width * (computer ? 0.022 : 0.11);
        // Around the axis of the device, wherever the view is, and as the eye sees it.
        const auto around = [&](const Transform3D &own, lightmorph::Point center, double angle) {
            Transform3D eye;
            eye.m34 = -1 / (whole.size.width * (computer ? 2.2 : 3.4));
            const double x = center.x - axis.x;
            const double y = center.y - axis.y;
            return own.concatenated(Transform3D::translation(x, y))
                .concatenated(Transform3D::rotation(angle, 0, 1, 0))
                .concatenated(eye)
                .concatenated(Transform3D::translation(-x, -y));
        };
        const auto forward = Transform3D::translation(0, 0, depth / 2);
        const double face = angle < std::numbers::pi / 2 ? angle : angle - std::numbers::pi;
        device_->setTransform(around(still.concatenated(forward), center, face));
        if (computer) {
            desk_->setTransform(around(forward, {size.width / 2, size.height / 2}, face));
        }
        // Of its metal, which catches the light in the middle.
        const bool dark = computer ? machine() != Machine::Mac : model_ == phone::Model::Android;
        const double corner = computer ? 12 : (whole.size.width / 2) * 0.36;
        const lightmorph::Point middle{
            whole.origin.x + whole.size.width / 2, whole.origin.y + whole.size.height / 2
        };
        for (size_t i = 0; i < slices_.size(); ++i) {
            const double part = double(i) / double(slices_.size());
            const auto tone = float((dark ? 0.2 : 0.56) + 0.32 * std::sin(part * std::numbers::pi));
            slices_[i]->setBackgroundColor(Color(tone, tone, tone * 1.01f));
            slices_[i]->setBounds({0, 0, whole.size.width, whole.size.height});
            slices_[i]->setCenter(middle);
            roundCorners(*slices_[i], corner);
            slices_[i]->setTransform(
                around(Transform3D::translation(0, 0, depth * (part - 0.5)), middle, face)
            );
        }
    }

    // The camera goes to one side of the window and to the other, for the words beside it. Then the window
    // goes away below, and it is on the laptop at last.
    Pose poseOf(lightmorph::Size size, lightmorph::Size window, Pose first, bool narrow) const {
        const double beside = std::min(size.height * 0.7 / window.height, size.width * 0.54 / window.width);
        // From the edge of the page to the middle of the window.
        const double inset = size.width * 0.025 + window.width * beside / 2;
        // On a phone, its right side with the words below.
        const double close = std::min(0.62, size.height * 0.5 / window.height);
        const Pose right{
            close,
            {size.width - 10 - window.width * close / 2,
             std::max(window.height * close / 2 + 40, 0.3 * size.height)}
        };
        const auto place = laptopPlace(size, narrow);
        const double screens =
            std::min(place.size.width * 0.8 / window.width, place.size.height * 0.82 / window.height);
        // Between the bar of its system and the other edge.
        const double middle = machine() == Machine::Windows ? 0.466 : 0.52;
        const std::array poses{
            first,
            narrow ? right : Pose{beside, {size.width - inset, size.height * 0.52}},
            narrow ? right : Pose{beside, {inset, size.height * 0.52}},
            narrow ? right : first,
            Pose{first.scale * 0.8, {size.width / 2, size.height * 1.1}},
            Pose{
                screens * track(at_, {{14.24, 0.8}, {14.42, 1}}),
                {place.origin.x + place.size.width / 2, place.origin.y + place.size.height * middle}
            }
        };
        const double at = at_ >= 13 ? 5
                                    : track(
                                          at_,
                                          {{8.84, 0},
                                           {9.08, 1},
                                           {9.82, 1},
                                           {10.08, 2},
                                           {10.88, 2},
                                           {11.1, 3},
                                           {11.86, 3},
                                           {12.06, 4}}
                                      );
        const auto &from = poses[size_t(at)];
        const auto &to = poses[std::min(size_t(at) + 1, poses.size() - 1)];
        const double part = at - std::floor(at);
        return {
            std::lerp(from.scale, to.scale, part),
            {std::lerp(from.center.x, to.center.x, part), std::lerp(from.center.y, to.center.y, part)}
        };
    }

    // The middle of what the words below leave free on a wide page, under its bar (assets/site.css).
    static double aboveWords(lightmorph::Size size) {
        return (size.height - 184) / 2;
    }

    // The place of the computer's screen: over the words, and beside them at last.
    lightmorph::Rect laptopPlace(lightmorph::Size size, bool narrow) const {
        const double aside = narrow ? 0 : track(at_, {{tour - 0.12, 0}, {tour + 0.05, 1}});
        const double scale = std::min(
            size.width * (narrow ? 0.96 : std::lerp(0.8, 0.56, aside)) / laptop::whole.width,
            std::min(size.height * 0.62, size.height - (narrow ? 0 : std::lerp(330, 0, aside))) /
                laptop::whole.height
        );
        const double middle = narrow ? 0.36 : std::lerp(aboveWords(size) / size.height, 0.5, aside);
        const double top = size.height * middle - laptop::whole.height * scale / 2;
        return {
            size.width * std::lerp(0.5, 0.7, aside) - laptop::screen.width * scale / 2,
            top + laptop::bezel * scale,
            laptop::screen.width * scale,
            laptop::screen.height * scale
        };
    }

    // The video that is behind everything, and the next one before it is needed.
    void playClips() {
        const auto chosen = opening_->segments()->selectedSegmentIndex().value_or(0);
        showClip(
            at_ < 11.85                     ? Clip(chosen)
            : machine() == Machine::Windows ? Clip::Petals
            : machine() == Machine::Linux   ? Clip::Sky
            : drops_->night()->isOn()       ? Clip::Night
                                            : Clip::Sky,
            at_ > 3 && at_ < 4 ? Change::Slide
            : at_ > tour       ? Change::Cut
                               : Change::Melt
        );
        opening_->sweep();
        if (at_ > 0.9) {
            loadClip(
                at_ < 2            ? Clip::Sky
                : at_ < 3          ? Clip::Garden
                : at_ > tour + 0.1 ? Clip::Sky
                : at_ > tour - 0.6 ? Clip::Petals
                : at_ > 12         ? Clip::Night
                                   : Clip(chosen)
            );
        }
    }

    // The list goes from its first row to the last.
    void scrollList() {
        const auto &table = showcase_->table();
        if (!table || !table->window()) {
            return;
        }
        const auto &rows = table->tableView();
        const auto insets = rows->adjustedContentInset();
        const double last = rows->contentSize().height + insets.bottom_ - rows->bounds().size.height;
        const double y = std::lerp(-insets.top_, last, track(at_, {{11.16, 0}, {11.54, 1}}));
        if (std::abs(rows->contentOffset().y - y) > 0.5) {
            rows->setContentOffset({0, y});
        }
    }

    // What is behind the window.
    void showDesk(lightmorph::Size size, double alpha, bool narrow) {
        desk_->setHidden(alpha <= 0);
        desk_->setAlpha(alpha);
        // Not its frame: it may be turned.
        desk_->setBounds(bounds());
        desk_->setCenter({size.width / 2, size.height / 2});
        if (alpha > 0) {
            desk_->show(
                laptopPlace(size, narrow),
                track(at_, {{13.96, 0}, {14.28, 1}}),
                std::max(0.0, 0.85 - drops_->brightness()->value()) * 0.9,
                machine()
            );
        }
        drops_->setFrame({0, 0, size.width, narrow ? size.height * 0.72 : aboveWords(size) * 2});
        drops_->show(
            track(at_, {{12, 0}, {12.12, 1}, {13.86, 1}, {13.96, 0}}),
            track(at_, {{12.16, 0}, {12.56, 1}, {13.64, 1}, {13.86, 0}}),
            std::min({size.width * (narrow ? 0.88 : 0.5) / 330, size.height * 0.4 / 162, 2.4})
        );
    }

    std::shared_ptr<Opening> opening_;
    std::shared_ptr<Desk> desk_;
    std::shared_ptr<Drops> drops_;
    std::shared_ptr<GalleryWallpaperView> photograph_;
    std::shared_ptr<Showcase> showcase_;
    // The phone or window: what is around the screen, the showcase's view and what a phone has over it.
    std::shared_ptr<View> device_;
    // By the model.
    std::array<std::shared_ptr<PhoneBody>, 2> bodies_;
    std::weak_ptr<ViewController> place_;
    std::shared_ptr<View> screen_;
    std::array<std::shared_ptr<PhoneFront>, 2> fronts_;
    phone::Model model_ = phone::Model::iPhone;
    // The thickness of a device while it turns, from its back to its front.
    std::array<std::shared_ptr<View>, 14> slices_;
    bool regular_ = false;
    // What the gallery is getting ready.
    static constexpr size_t prepared = 6;
    size_t step_ = 0;
    std::vector<Deed> deeds_;
    testing::TouchDigitizer digitizer_;
    std::optional<Stroke> stroke_;
    bool secondary_ = false;
    std::vector<Hold> holds_;

    // The slider that the finger holds, and where.
    struct Held {
        size_t hold = 0;
        // Where it took it, and with what value.
        lightmorph::Point start;
        float first = 0;
        float value = 0;
        double since = 0;
        // How wide the slider was in the window.
        double wide = 0;
    };

    std::optional<Held> held_;
    double lift_ = 0;
    std::vector<Stop> stops_;
    lightmorph::Point pointer_;
    double strokeBegan_ = 0;
    double strokeEnded_ = 0;
    bool works_ = false;
    bool menuShows_ = false;
    bool pictureMenuShows_ = false;
    bool inspects_ = false;
    double inspected_ = 0;
    // Nothing, what the film begins with, what the finger opens later, or the glass.
    size_t opened_ = 0;
    // How many of the wheels the finger turned, and whether it pulled the sheet up.
    size_t turns_ = 0;
    bool pulled_ = false;
    // The tab that is a search.
    static constexpr size_t search_ = 4;
    // Where the page is, and the film without its visitors.
    double page_ = 0;
    double at_ = 0;
    lightmorph::Rect dock_;
    double started_ = 0;
    double last_ = 0;
};

class FilmViewController final : public ViewController {
    protected:
    void loadView() override {
        const auto film = FilmView::create();
        const auto screen = std::make_shared<ViewController>();
        addChild(screen);
        film->adapt = [this, screen = screen.get()](bool regular) {
            TraitCollection traits;
            // The camera goes near it.
            traits.displayScale = 3;
            traits.userInterfaceIdiom = regular ? UserInterfaceIdiom::Pad : UserInterfaceIdiom::Phone;
            traits.horizontalSizeClass =
                regular ? UserInterfaceSizeClass::Regular : UserInterfaceSizeClass::Compact;
            setOverrideTraitCollection(
                traits, std::static_pointer_cast<ViewController>(screen->shared_from_this())
            );
        };
        film->adapt(false);
        film->openPhone(screen, std::make_shared<Showcase>());
        screen->didMoveToParent(std::static_pointer_cast<ViewController>(shared_from_this()));
        setView(
            TimelineView::create(
                TimelineSchedule::animation(), film, [film = film.get()](TimelineView::Date date) {
                    film->advance(date);
                }
            )
        );
    }
};
} // namespace

std::shared_ptr<ViewController> makeFilmViewController() {
    return std::make_shared<FilmViewController>();
}
