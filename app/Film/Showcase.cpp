//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#include "Film/Showcase.h"
#include "KitGallery/Darwin/KitGallery/Components/TabBar/TabBarDemo.h"
#include "KitGallery/Darwin/KitGallery/Gallery/GalleryScene.h"
#include "KitGallery/Darwin/KitGallery/Gallery/Wallpaper/GalleryWallpaper.h"
#include "KitGallery/Darwin/KitGalleryIOS/Gallery/GalleryListViewController.h"
#include "Film/ClipView.h"
#include "Morphglass/Controllers/AlertController/AlertController.h"
#include "Morphglass/Controllers/InspectorController/InspectorController.h"
#include "Morphglass/Controllers/NavigationController/NavigationController.h"
#include "Morphglass/Controllers/Presentation/SheetPresentationController.h"
#include "Morphglass/Controllers/SearchController/SearchController.h"
#include "Morphglass/Controllers/TipPopoverController/TipPopoverController.h"
#include "Morphglass/Gestures/TapGestureRecognizer/TapGestureRecognizer.h"
#include "Morphglass/Interactions/PointerInteraction/PointerInteraction.h"
#include "Morphglass/Interactions/TargetedPreview/TargetedPreview.h"
#include "Morphglass/Menus/Action/Action.h"
#include "Morphglass/Menus/ContextMenuConfiguration/ContextMenuConfiguration.h"
#include "Morphglass/Menus/ContextMenuInteraction/ContextMenuInteraction.h"
#include "Morphglass/Menus/Menu/Menu.h"
#include "Morphglass/Tips/Tip.h"
#include "Morphglass/Views/BarButtonItem/BarButtonItem.h"
#include "Morphglass/Views/Button/Button.h"
#include "Morphglass/Views/ColorWell/ColorWell.h"
#include "Morphglass/Views/DatePicker/DatePicker.h"
#include "Morphglass/Views/Form/Form.h"
#include "Morphglass/Views/Gauge/Gauge.h"
#include "Morphglass/Views/ImageView/ImageView.h"
#include "Morphglass/Views/Label/Label.h"
#include "Morphglass/Views/MeshGradientView/MeshGradientView.h"
#include "Morphglass/Views/NavigationBar/NavigationBar.h"
#include "Morphglass/Views/NavigationItem/NavigationItem.h"
#include "Morphglass/Views/ProgressView/ProgressView.h"
#include "Morphglass/Views/ScrollView/ScrollView.h"
#include "Morphglass/Views/SearchBar/SearchBar.h"
#include "Morphglass/Views/SegmentedControl/SegmentedControl.h"
#include "Morphglass/Views/Slider/Slider.h"
#include "Morphglass/Views/Stepper/Stepper.h"
#include "Morphglass/Views/Switch/Switch.h"
#include "Morphglass/Views/Table/Table.h"
#include "Morphglass/Views/LiquidLens/LiquidLensView.h"
#include "Morphglass/Views/Toolbar/Toolbar.h"
#include "Morphglass/Views/VisualEffectView/VisualEffectView.h"
#include "Morphglass/VisualEffects/GlassEffect.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <numeric>
#include <optional>

using namespace morphglass;

namespace {
struct Card {
    // As the gallery names it.
    const char *name;
    // A photograph of the gallery, or else a mesh of these four colors, one for each corner.
    std::optional<GalleryWallpaper> photograph;
    std::array<uint32_t, 4> colors{};
};

// The first one is a video, with nothing over it.
constexpr std::array cards{
    Card{"Encoded Content", {}},
    Card{"Button", GalleryWallpaper::Flowers},
    Card{"Slider", GalleryWallpaper::Dunes},
    Card{"Toolbar", GalleryWallpaper::Coast},
    Card{"Switch", {}, {0xff9ecb, 0xff5fa2, 0xffd1e3, 0xff3d7f}},
    Card{"Segmented Control", GalleryWallpaper::Waves},
    Card{"Gauge", {}, {0x0b1030, 0x1c2a6b, 0x071023, 0x3b2f86}},
    Card{"Tab Bar", GalleryWallpaper::Sunset},
    Card{"Stepper", {}, {0x00b36b, 0x9be15d, 0x007a5e, 0x2fd6a3}},
    Card{"Visual Effect", GalleryWallpaper::Mountains},
    Card{"Color Well", {}, {0x12b5cb, 0x7ae7e0, 0x0b7fab, 0xc9fff4}},
    Card{"Progress View", {}, {0xe7ecff, 0xc9d4ff, 0xf6f8ff, 0xa9b8ff}},
    Card{"Text", {}, {0xd90429, 0xff4d6d, 0x7a0019, 0xff7b54}},
};

Color color(uint32_t value) {
    return {float(value >> 16 & 255) / 255, float(value >> 8 & 255) / 255, float(value & 255) / 255, 1};
}

Color between(uint32_t a, uint32_t b) {
    const auto x = [&](int shift) { return float((a >> shift & 255) + (b >> shift & 255)) / 510; };
    return {x(16), x(8), x(0), 1};
}

enum class Touching { Begins, Moves, Ends };

struct Sample {
    std::shared_ptr<View> view;
    lightmorph::Size size;
    // How much of a square cover's width it takes.
    double part;
    // What it does at each turn: a finger comes down on it, changes it, and leaves.
    std::function<void(size_t turn, Touching)> act;
};

// The first one of a kind among the views of a view.
template <typename Kind> std::shared_ptr<Kind> find(View &view) {
    for (const auto &child : view.subviews()) {
        if (const auto found = std::dynamic_pointer_cast<Kind>(child)) {
            return found;
        }
        if (const auto found = find<Kind>(*child)) {
            return found;
        }
    }
    return nullptr;
}

// Changes a control as a finger does, with its lens lifted meanwhile.
template <typename Kind>
std::function<void(size_t, Touching)>
moves(const std::shared_ptr<Kind> &control, std::function<void(Kind &, size_t)> change) {
    return [control = control.get(), change = std::move(change)](size_t turn, Touching touching) {
        if (touching == Touching::Moves) {
            change(*control, turn);
        } else if (const auto lens = find<LiquidLensView>(*control)) {
            // It rises over its card and not over the window, where the phone would not cut it.
            lens->setLiftedContainerView(control->superview());
            lens->setLifted(touching == Touching::Begins);
        }
    };
}

// A control in a view of its own, which a touch makes larger.
Sample pressed(
    const std::shared_ptr<Control> &control,
    lightmorph::Size size,
    double part,
    std::function<void(size_t)> change
) {
    auto place = std::make_shared<View>();
    control->setFrame({0, 0, size.width, size.height});
    place->addSubview(control);
    return {place, size, part, [control, change = std::move(change)](size_t turn, Touching touching) {
                if (touching == Touching::Moves) {
                    change(turn);
                    return;
                }
                const bool pressed = touching == Touching::Begins;
                control->setHighlighted(pressed);
                View::animate(0.25, [&] {
                    const double scale = pressed ? 1.12 : 1;
                    control->setTransform(lightmorph::Transform3D::scale(scale, scale));
                });
            }};
}

std::shared_ptr<BarButtonItem> makeItem(const char *symbol) {
    auto item = std::make_shared<BarButtonItem>();
    item->setImage(Image::systemNamed(symbol));
    return item;
}

// The buttons that a control is made of.
void collectButtons(View &view, std::vector<std::shared_ptr<View>> &found) {
    for (const auto &child : view.subviews()) {
        if (std::dynamic_pointer_cast<Button>(child)) {
            found.push_back(child);
        } else {
            collectButtons(*child, found);
        }
    }
}

// The component itself, at its own size.
Sample makeSample(size_t card) {
    const std::string_view name = cards[card].name;
    if (name == "Button") {
        auto button = std::make_shared<Button>();
        auto style = ButtonConfiguration::glass(ButtonConfiguration::Style::ClearGlass);
        style.setButtonSize(ButtonConfiguration::Size::Large);
        style.cornerRadius = ButtonConfiguration::capsule;
        style.title = "Button";
        style.foregroundColor = Color::label();
        button->setConfiguration(std::move(style));
        return pressed(button, {124, 54}, 0.66, [](size_t) {});
    }
    if (name == "Slider") {
        auto slider = std::make_shared<Slider>();
        slider->setValue(0.6f);
        return {slider, {150, 34}, 0.72, moves<Slider>(slider, [](Slider &slider, size_t turn) {
                    slider.setValue(std::array{0.86f, 0.24f, 0.6f}[turn % 3], true);
                })};
    }
    if (name == "Toolbar") {
        auto toolbar = std::make_shared<Toolbar>();
        std::vector<std::shared_ptr<BarButtonItem>> items;
        for (const auto symbol : {"heart", "square.and.arrow.up", "trash"}) {
            items.push_back(makeItem(symbol));
        }
        toolbar->setItems(items);
        // The heart fills and empties.
        return {
            toolbar,
            {170, 48},
            0.84,
            [toolbar = toolbar.get(), heart = items.front()](size_t turn, Touching touching) {
                if (touching != Touching::Moves) {
                    return;
                }
                heart->setImage(Image::systemNamed(turn % 2 ? "heart" : "heart.fill"));
                if (const auto button = toolbar->viewForItem(heart)) {
                    if (const auto symbol = find<ImageView>(*button)) {
                        symbol->addSymbolEffect(SymbolEffect::bounce());
                    }
                }
            }
        };
    }
    if (name == "Switch") {
        auto control = std::make_shared<Switch>();
        control->setOn(true);
        return {control, control->sizeThatFits({}), 0.52, moves<Switch>(control, [](Switch &control, size_t) {
                    control.setOn(!control.isOn(), true);
                })};
    }
    if (name == "Segmented Control") {
        auto segments = std::make_shared<SegmentedControl>();
        segments->setSegments({{"Day"}, {"Week"}, {"Month"}});
        segments->setSelectedSegmentIndex(1);
        return {segments, {200, 36}, 0.84, moves<SegmentedControl>(segments, [](auto &segments, size_t turn) {
                    segments.setSelectedSegmentIndex(std::array{2, 0, 1}[turn % 3], true);
                })};
    }
    if (name == "Gauge") {
        auto gauge = std::make_shared<Gauge>();
        gauge->setGaugeStyle(GaugeStyle::AccessoryCircular);
        gauge->setRange(0, 100);
        gauge->setValue(72);
        gauge->setCurrentValueText("72");
        gauge->setTintColors({Color::systemGreen(), Color::systemYellow(), Color::systemRed()});
        gauge->setOverrideUserInterfaceStyle(UserInterfaceStyle::Dark);
        return {gauge, gauge->sizeThatFits({}), 0.56, moves<Gauge>(gauge, [](Gauge &gauge, size_t turn) {
                    const double value = std::array{28, 91, 54, 72}[turn % 4];
                    gauge.setValue(value, true);
                    gauge.setCurrentValueText(std::to_string(int(value)));
                })};
    }
    if (name == "Tab Bar") {
        auto tabs = std::make_shared<TabBar>();
        auto items = makeDemoTabItems();
        items.back().badgeValue.reset();
        tabs->setItems(std::move(items));
        tabs->setSelectedIndex(0);
        return {tabs, {274, 62}, 0.9, moves<TabBar>(tabs, [](TabBar &tabs, size_t turn) {
                    tabs.setSelectedIndex((turn + 1) % tabs.items().size(), true);
                })};
    }
    if (name == "Stepper") {
        auto stepper = std::make_shared<Stepper>();
        stepper->setValue(2);
        return {
            stepper,
            stepper->sizeThatFits({}),
            0.62,
            [stepper = stepper.get()](size_t turn, Touching touching) {
                // One side, and then the other.
                std::vector<std::shared_ptr<View>> sides;
                collectButtons(*stepper, sides);
                if (touching != Touching::Moves && !sides.empty()) {
                    std::static_pointer_cast<Button>(sides[turn % sides.size()])
                        ->setHighlighted(touching == Touching::Begins);
                }
            }
        };
    }
    if (name == "Visual Effect") {
        auto glass =
            std::make_shared<VisualEffectView>(GlassEffect::effectWithStyle(GlassEffectStyle::Clear));
        glass->setCornerConfiguration(CornerConfiguration::corners(CornerRadius::fixed(28)));
        // A square, a pill and a circle.
        return {glass, {100, 100}, 0.56, [glass = glass.get()](size_t turn, Touching touching) {
                    if (touching == Touching::Moves) {
                        const auto center = glass->center();
                        const auto size = std::array{
                            lightmorph::Size{124, 62}, lightmorph::Size{92, 92}, lightmorph::Size{100, 100}
                        }[turn % 3];
                        View::animate(0.7, [&] {
                            glass->setBounds({0, 0, size.width, size.height});
                            glass->setCenter(center);
                            glass->setContinuousCornerRadius(turn % 3 == 2 ? 28 : size.height / 2);
                        });
                    }
                }};
    }
    if (name == "Color Well") {
        auto well = std::make_shared<ColorWell>();
        well->setSelectedColor(Color::systemPink());
        return pressed(well, well->sizeThatFits({}), 0.42, [well = well.get()](size_t turn) {
            well->setSelectedColor(
                std::array{Color::systemIndigo(), Color::systemOrange(), Color::systemPink()}[turn % 3]
            );
        });
    }
    if (name == "Progress View") {
        auto progress = std::make_shared<ProgressView>();
        progress->setProgress(0.62f);
        return {
            progress,
            {100, progress->sizeThatFits({100, 20}).height},
            0.68,
            moves<ProgressView>(progress, [](ProgressView &progress, size_t turn) {
                progress.setProgress(std::array{0.84f, 1.0f, 0.2f, 0.62f}[turn % 4], true);
            })
        };
    }
    if (name == "Encoded Content") {
        return {std::make_shared<View>(), {1, 1}, 1, {}};
    }
    auto text = std::make_shared<Label>();
    text->setText("Aa");
    text->setFont(Font::systemFont(150, FontWeight::Bold));
    text->setTextColor(Color::white());
    return {text, text->sizeThatFits({1000, 1000}), 0.6, [text = text.get()](size_t turn, Touching touching) {
                if (touching == Touching::Moves) {
                    const auto weight =
                        std::array{FontWeight::Light, FontWeight::Black, FontWeight::Bold}[turn % 3];
                    text->setFont(Font::systemFont(150, weight));
                }
            }};
}

// A picture of the gallery: a component, alive on its cover.
class Cover final : public View {
    public:
    static std::shared_ptr<Cover> create(size_t card, double radius) {
        auto view = std::make_shared<Cover>();
        view->card_ = card;
        view->setClipsToBounds(true);
        view->layer()->setCornerCurve(lightmorph::CornerCurve::Continuous);
        view->layer()->setCornerRadius(radius);
        if (const auto &photograph = cards[card].photograph) {
            auto picture = std::make_shared<GalleryWallpaperView>(*photograph);
            picture->setContentGravity(lightmorph::ContentGravity::ResizeAspectFill);
            // The film's scale is for its text. At it every one would be the large photograph, and with six
            // of those the renderer packs its texture again in each frame that something new comes into.
            TraitCollection own;
            own.displayScale = 1.5;
            picture->setTraitOverrides(own);
            if (*photograph == GalleryWallpaper::Flowers) {
                // The ground of the one for the night is black, as the page's, and the cover would lose its
                // edge.
                picture->setOverrideUserInterfaceStyle(UserInterfaceStyle::Light);
            }
            view->ground_ = picture;
        } else if (card == 0) {
            view->setBackgroundColor(Color::black());
            view->ground_ = std::make_shared<ClipView>();
        } else {
            // The same in either appearance.
            view->setOverrideUserInterfaceStyle(UserInterfaceStyle::Light);
            const auto &[a, b, c, d] = cards[card].colors;
            view->ground_ = MeshGradientView::create(
                3,
                3,
                {{0, 0}, {0.6, 0}, {1, 0}, {0, 0.4}, {0.42, 0.58}, {1, 0.62}, {0, 1}, {0.38, 1}, {1, 1}},
                {color(a),
                 between(a, b),
                 color(b),
                 between(a, c),
                 color(b),
                 between(b, d),
                 color(c),
                 between(c, d),
                 color(d)}
            );
        }
        view->addSubview(view->ground_);
        view->sample_ = makeSample(card);
        view->sample_.view->setUserInteractionEnabled(false);
        view->addSubview(view->sample_.view);
        return view;
    }

    size_t card() const {
        return card_;
    }

    // Each one has its own moment, for the eye to go from one to the next.
    void perform(double now) {
        constexpr double period = 3.2;
        const double time = now / period + double(card_) * 0.382;
        const double since = (time - std::floor(time)) * period;
        const size_t step = size_t(std::floor(time)) * 3 + (since < 0.22 ? 0 : since < 0.95 ? 1 : 2);
        if (step == step_ || !sample_.act) {
            return;
        }
        // One that was out of sight begins with a touch.
        if (step_ + 1 == step || step % 3 == 0) {
            step_ = step;
            sample_.act(turn_, Touching(step % 3));
            turn_ += step % 3 == 2;
        }
    }

    // The edge of the screen would cut one that is nearer to it than this.
    bool fits(double room) const {
        return room >= reach_;
    }

    void show(bool shows) {
        if (shows != sample_.view->alpha() > 0) {
            View::animate(0.25, [&] { sample_.view->setAlpha(shows ? 1 : 0); });
        }
    }

    // Whatever holds it lets go.
    void rest() {
        if (step_ % 3 != 2 && sample_.act) {
            step_ += 2 - step_ % 3;
            sample_.act(turn_++, Touching::Ends);
        }
    }

    protected:
    void layoutSubviews() override {
        View::layoutSubviews();
        const auto size = bounds().size;
        ground_->setFrame(bounds());
        const auto &[view, natural, part, act] = sample_;
        view->setBounds({0, 0, natural.width, natural.height});
        view->setCenter({size.width / 2, size.height / 2});
        const double scale = std::min(size.width, size.height * 1.5) * part / natural.width;
        reach_ = natural.height * scale / 2;
        view->setTransform(lightmorph::Transform3D::scale(scale, scale));
    }

    private:
    size_t card_ = 0;
    std::shared_ptr<View> ground_;
    Sample sample_;
    // From the middle of the card to the end of what it shows.
    double reach_ = 0;
    size_t step_ = 2;
    size_t turn_ = 0;
};

// One of the grid's, which takes the place of two when it is wide.
struct Piece {
    size_t card;
    bool wide = false;
};

// What can be done with a picture.
std::shared_ptr<Menu> makeMenu() {
    std::vector<std::shared_ptr<MenuElement>> choices;
    for (const auto &[title, image] :
         {std::pair{"Copy the Code", "doc.on.doc"},
          {"Favorite", "star"},
          {"Share", "square.and.arrow.up"},
          {"Documentation", "book"}}) {
        choices.push_back(Action::create(title, Image::systemNamed(image), {}, [](Action &) {}));
    }
    return Menu::create({}, nullptr, {}, {}, std::move(choices));
}

} // namespace

std::vector<std::shared_ptr<BarButtonItem>> makeViewerItems() {
    const auto more = makeItem("ellipsis");
    more->setMenu(makeMenu());
    return {
        makeItem("square.and.arrow.up"),
        BarButtonItem::flexibleSpace(),
        makeItem("heart"),
        makeItem("info.circle"),
        makeItem("slider.horizontal.3"),
        BarButtonItem::flexibleSpace(),
        more
    };
}

namespace {
// A piece of glass over a video.
class GlassPage final : public ViewController {
    public:
    // The sides and the corners are parts of what they can be.
    double side = 0.35;
    double corners = 1;
    bool clear = false;
    bool tinted = false;

    void update() {
        const auto effect =
            GlassEffect::effectWithStyle(clear ? GlassEffectStyle::Clear : GlassEffectStyle::Regular);
        if (tinted) {
            effect->setTintColor(Color::systemOrange().withAlphaComponent(0.4f));
        }
        glass_->setEffect(effect);
        place();
    }

    void place() {
        // In the middle of what the sidebar and the bar leave free.
        const auto size = view()->bounds().size;
        const auto safe = view()->safeAreaInsets();
        const double width = size.width - safe.left - safe.right;
        const double height = size.height - safe.top - safe.bottom;
        const double length = std::lerp(90, std::min(width, height) * 0.9, side);
        glass_->setFrame(
            {safe.left + (width - length) / 2, safe.top + (height - length) / 2, length, length}
        );
        glass_->setContinuousCornerRadius(std::lerp(0.08, 0.5, corners) * length);
    }

    protected:
    void viewDidLoad() override {
        view()->setBackgroundColor(Color::black());
        view()->setClipsToBounds(true);
        clip_ = std::make_shared<ClipView>();
        view()->addSubview(clip_);
        glass_ = std::make_shared<VisualEffectView>(GlassEffect::effectWithStyle(GlassEffectStyle::Regular));
        view()->addSubview(glass_);
        update();
    }

    void viewDidLayoutSubviews() override {
        View::performWithoutAnimation([&] {
            clip_->setFrame(view()->bounds());
            place();
        });
    }

    private:
    std::shared_ptr<ClipView> clip_;
    std::shared_ptr<VisualEffectView> glass_;
};

class InspectorPage final : public ViewController {
    public:
    explicit InspectorPage(std::vector<FormSection> sections) : sections_(std::move(sections)) {}

    protected:
    void loadView() override {
        setView(Form::create(std::move(sections_)));
    }

    // On the glass of a sheet the rows are a fill that lets it through, and on its own page they are opaque.
    void viewDidLayoutSubviews() override {
        ViewController::viewDidLayoutSubviews();
        const bool glass =
            traitCollection().userInterfaceRenderingMode == UserInterfaceRenderingMode::Materials;
        const auto form = std::static_pointer_cast<Form>(view());
        for (const auto &row : form->indexPathsForVisibleRows()) {
            const auto cell = form->cellForRowAtIndexPath(row);
            if (!cell || (cell->backgroundConfiguration() &&
                          bool(cell->backgroundConfiguration()->backgroundColorTransformer) == glass)) {
                continue;
            }
            auto background = BackgroundConfiguration::listGroupedCell();
            if (glass) {
                background.backgroundColorTransformer = [](const Color &color) {
                    return color.withAlphaComponent(0.5f);
                };
            }
            cell->setBackgroundConfiguration(std::move(background));
        }
    }

    private:
    std::vector<FormSection> sections_;
};

// The wheels are on the glass itself.
class WheelsPage final : public ViewController {
    public:
    explicit WheelsPage(std::shared_ptr<DatePicker> wheels) : wheels_(std::move(wheels)) {}

    protected:
    void viewDidLoad() override {
        ViewController::viewDidLoad();
        view()->addSubview(wheels_);
    }

    void viewDidLayoutSubviews() override {
        ViewController::viewDidLayoutSubviews();
        const auto size = view()->bounds().size;
        const double top = view()->safeAreaInsets().top;
        const double height = wheels_->sizeThatFits(size).height;
        wheels_->setFrame({16, top, size.width - 32, height});
    }

    private:
    std::shared_ptr<DatePicker> wheels_;
};

Studio makeStudio() {
    const auto page = std::make_shared<GlassPage>();
    Studio studio;
    const auto slider = [&page](double value, double GlassPage::*field) {
        auto control = std::make_shared<Slider>();
        control->setValue(float(value));
        control->addAction(
            [page = page.get(), field](const std::shared_ptr<Control> &sender) {
                page->*field = std::static_pointer_cast<Slider>(sender)->value();
                page->place();
            },
            ControlEvent::ValueChanged
        );
        return control;
    };
    studio.size = slider(page->side, &GlassPage::side);
    studio.corners = slider(page->corners, &GlassPage::corners);
    studio.style = std::make_shared<SegmentedControl>();
    studio.style->setSegments({{"Regular"}, {"Clear"}});
    studio.style->setSelectedSegmentIndex(0);
    studio.style->addAction(
        [page = page.get()](const std::shared_ptr<Control> &sender) {
            page->clear = std::static_pointer_cast<SegmentedControl>(sender)->selectedSegmentIndex() == 1;
            page->update();
        },
        ControlEvent::ValueChanged
    );
    studio.tint = std::make_shared<Switch>();
    studio.tint->addAction(
        [page = page.get()](const std::shared_ptr<Control> &sender) {
            page->tinted = std::static_pointer_cast<Switch>(sender)->isOn();
            page->update();
        },
        ControlEvent::ValueChanged
    );
    studio.controller = std::make_shared<InspectorController>(
        page,
        std::make_shared<InspectorPage>(std::vector<FormSection>{
            {"Size", {FormRow::content(studio.size)}, ""},
            {"Corners", {FormRow::content(studio.corners)}, ""},
            {"Glass", {FormRow::content(studio.style), FormRow::labeled("Tint", studio.tint)}, ""}
        })
    );
    const auto item = studio.controller->navigationItem();
    item->setLargeTitleDisplayMode(LargeTitleDisplayMode::Never);
    return studio;
}

// Everything in the gallery, which is much more than what fits.
class ListPage final : public ViewController {
    public:
    ListPage() {
        setTitle("10,000 Items");
        navigationItem()->setLargeTitleDisplayMode(LargeTitleDisplayMode::Never);
        order_.resize(count);
        std::iota(order_.begin(), order_.end(), 0);
    }

    protected:
    void loadView() override {
        const auto column = [this](std::string title, std::function<std::string(size_t)> value) {
            return TableColumn{
                .title = std::move(title),
                .value = [this, value = std::move(value)](size_t row) { return value(order_[row]); },
                .isSortable = true
            };
        };
        std::vector<TableColumn> columns{
            column("No.", [](size_t item) { return std::to_string(item + 1); }),
            column("Name", nameOf),
            column("Kind", [](size_t item) { return item % 7 == 3 ? "Video" : "Photograph"; }),
            column("Size", [](size_t item) {
                const size_t tenths = 12 + mix(item, 3) % 380;
                return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + " MB";
            })
        };
        columns[0].width = 84;
        columns[3].width = 100;
        columns[3].alignment = TextAlignment::Right;
        table_ = Table::create(std::move(columns), count);
        table_->setSort(TableSort{0, true});
        table_->setSortHandler([this](const TableSort &sort) { arrange(sort); });
        // All of its text is new in each frame of the way down, and is never seen from near.
        TraitCollection own;
        own.displayScale = 2;
        table_->setTraitOverrides(own);
        setView(table_);
    }

    private:
    static constexpr size_t count = 10000;

    void arrange(const TableSort &sort) {
        std::ranges::stable_sort(order_, [&](size_t a, size_t b) {
            const size_t first = sort.isAscending ? a : b;
            const size_t second = sort.isAscending ? b : a;
            switch (sort.column) {
                case 1:
                    return nameOf(first) < nameOf(second);
                case 2:
                    return (first % 7 != 3) < (second % 7 != 3);
                case 3:
                    return mix(first, 3) % 380 < mix(second, 3) % 380;
                default:
                    return first < second;
            }
        });
    }

    // The same for an item each time.
    static size_t mix(size_t item, size_t salt) {
        size_t value = (item + 1) * 2654435761u + salt * 40503u;
        value ^= value >> 13;
        return value % 1000003;
    }

    static std::string nameOf(size_t item) {
        constexpr std::array things{
            "Dune", "Harbor", "Meadow", "Glacier", "Lagoon", "Canyon", "Orchard", "Reef", "Ridge", "Tulip"
        };
        constexpr std::array moments{
            "at Dawn",
            "at Noon",
            "at Dusk",
            "by Night",
            "in the Fog",
            "in the Rain",
            "in Spring",
            "from Above",
            "from the Boat"
        };
        return std::string(things[mix(item, 1) % things.size()]) + " " +
               moments[mix(item, 2) % moments.size()];
    }

    std::vector<size_t> order_;
    std::shared_ptr<Table> table_;

    public:
    // Loads the page.
    std::shared_ptr<Table> table() {
        view();
        return table_;
    }

    void sortBy(size_t column) {
        const TableSort sort{column, true};
        arrange(sort);
        table_->setSort(sort);
        table_->reloadData(count);
    }
};
} // namespace

// A picture as large as the screen, with a toolbar over it.
class ViewerPage final : public ViewController {
    public:
    ViewerPage(size_t card, std::weak_ptr<Showcase> showcase) : card_(card), showcase_(std::move(showcase)) {
        navigationItem()->setLargeTitleDisplayMode(LargeTitleDisplayMode::Never);
        setToolbarItems(makeViewerItems());
    }

    protected:
    void viewDidLoad() override {
        view()->setBackgroundColor(Color::black());
        cover_ = Cover::create(card_, 0);
        view()->addSubview(cover_);
    }

    void viewWillAppear(bool animated) override {
        ViewController::viewWillAppear(animated);
        showBars(true, animated);
    }

    void viewWillDisappear(bool animated) override {
        ViewController::viewWillDisappear(animated);
        showBars(false, animated);
    }

    void viewDidLayoutSubviews() override {
        // At once, and not from nothing in the animation of the bars.
        View::performWithoutAnimation([&] {
            cover_->setFrame(view()->bounds());
            cover_->layoutIfNeeded();
        });
    }

    private:
    // Its toolbar takes the place of the tab bar.
    void showBars(bool shows, bool animated) {
        if (const auto navigation = navigationController()) {
            navigation->setToolbarHidden(!shows, animated);
        }
        if (const auto showcase = showcase_.lock()) {
            showcase->setTabBarHidden(shows, animated);
        }
    }

    size_t card_;
    std::weak_ptr<Showcase> showcase_;
    std::shared_ptr<Cover> cover_;
};

// Pictures in as many columns as fit. They rise under a pointer, and a right click or a long press opens
// their menu.
class GridPage final : public ViewController,
                       public PointerInteractionDelegate,
                       public ContextMenuInteractionDelegate {
    public:
    GridPage(const char *title, std::vector<Piece> pieces, std::weak_ptr<Showcase> showcase)
        : pieces_(std::move(pieces)), showcase_(std::move(showcase)) {
        setTitle(title);
    }

    std::shared_ptr<View> cover(size_t card) const {
        const auto found = std::ranges::find(covers_, card, [](const auto &cover) { return cover->card(); });
        return found == covers_.end() ? nullptr : *found;
    }

    // Those without the words in their names leave, and the others close up.
    void filter(const std::string &words) {
        if (words == words_) {
            return;
        }
        words_ = words;
        View::animate(0.45, [&] {
            view()->setNeedsLayout();
            view()->layoutIfNeeded();
            for (const auto &cover : covers_) {
                const bool stays = matches(*cover);
                cover->setAlpha(stays ? 1 : 0);
                const double scale = stays ? 1 : 0.8;
                cover->setTransform(lightmorph::Transform3D::scale(scale, scale));
            }
        });
    }

    void perform(double now) {
        const auto showcase = showcase_.lock();
        const bool covered = !view()->window() || !showcase || showcase->presentedViewController();
        const double top = scrollView_->contentOffset().y;
        const double bottom = top + scrollView_->bounds().size.height;
        for (const auto &cover : covers_) {
            const double middle = cover->center().y;
            const bool fits = cover->fits(std::min(middle - top, bottom - middle));
            cover->show(fits);
            if (!covered && matches(*cover) && fits) {
                cover->perform(now);
            } else {
                cover->rest();
            }
        }
    }

    void open(size_t card, bool animated) {
        std::shared_ptr<ViewController> page;
        // Where there is room for them, the video opens with a piece of glass over it, and what changes it.
        if (const auto showcase = showcase_.lock();
            showcase && card == 0 &&
            traitCollection().horizontalSizeClass == UserInterfaceSizeClass::Regular) {
            showcase->studio_ = makeStudio();
            page = showcase->studio_->controller;
        } else {
            page = std::make_shared<ViewerPage>(card, showcase_);
        }
        const auto self = std::weak_ptr(std::static_pointer_cast<GridPage>(shared_from_this()));
        page->setPreferredTransition(ZoomTransition{[self, card](ViewController &) {
            const auto grid = self.lock();
            return grid ? grid->cover(card) : nullptr;
        }});
        navigationController()->pushViewController(page, animated);
    }

    std::optional<PointerStyle>
    styleForRegion(PointerInteraction &interaction, const std::shared_ptr<PointerRegion> &) override {
        return PointerStyle::styleWithEffect(
            PointerLiftEffect::effectWithPreview(TargetedPreview(interaction.view()))
        );
    }

    std::shared_ptr<ContextMenuConfiguration>
    configurationForMenuAtLocation(ContextMenuInteraction &, lightmorph::Point) override {
        return ContextMenuConfiguration::create("picture", [](const auto &) { return makeMenu(); });
    }

    protected:
    void viewDidLoad() override {
        view()->setBackgroundColor(Color::systemBackground());
        scrollView_ = std::make_shared<ScrollView>();
        scrollView_->setAlwaysBounceVertical(true);
        view()->addSubview(scrollView_);
        const auto self = std::static_pointer_cast<GridPage>(shared_from_this());
        for (const auto &piece : pieces_) {
            const auto cover = Cover::create(piece.card, 20);
            auto tap = std::make_shared<TapGestureRecognizer>();
            tap->addTarget(self, &GridPage::tapped);
            cover->addGestureRecognizer(tap);
            cover->addInteraction(std::make_shared<PointerInteraction>(self));
            cover->addInteraction(std::make_shared<ContextMenuInteraction>(self));
            scrollView_->addSubview(cover);
            covers_.push_back(cover);
        }
    }

    void viewDidLayoutSubviews() override {
        const auto bounds = view()->bounds();
        const auto safe = view()->safeAreaInsets();
        scrollView_->setFrame(bounds);
        const double left = safe.left + margin;
        const double inner = std::max(1.0, bounds.size.width - left - safe.right - margin);
        const size_t columns = std::max<size_t>(2, size_t((inner + gap) / (180 + gap)));
        const double side = (inner - gap * double(columns - 1)) / double(columns);
        // Each one goes to the first place that has room for it.
        std::vector<bool> taken;
        size_t rows = 0;
        for (size_t i = 0; i < covers_.size(); ++i) {
            if (!matches(*covers_[i])) {
                continue;
            }
            const size_t span = pieces_[i].wide ? 2 : 1;
            size_t place = 0;
            for (;; ++place) {
                taken.resize(std::max(taken.size(), place + 2));
                if (place % columns + span <= columns && !taken[place] && (span == 1 || !taken[place + 1])) {
                    break;
                }
            }
            std::fill_n(taken.begin() + std::ptrdiff_t(place), span, true);
            rows = std::max(rows, place / columns + 1);
            // It may be risen under a pointer.
            const double width = double(span) * (side + gap) - gap;
            covers_[i]->setBounds({0, 0, width, side});
            covers_[i]->setCenter(
                {left + double(place % columns) * (side + gap) + width / 2,
                 4 + double(place / columns) * (side + gap) + side / 2}
            );
        }
        scrollView_->setContentSize({bounds.size.width, 4 + double(rows) * (side + gap) + margin});
    }

    private:
    static constexpr double margin = 16;
    static constexpr double gap = 10;

    bool matches(const Cover &cover) const {
        std::string name = cards[cover.card()].name;
        std::ranges::transform(name, name.begin(), [](unsigned char letter) { return std::tolower(letter); });
        return name.find(words_) != std::string::npos;
    }

    void tapped(TapGestureRecognizer &tap) {
        open(std::static_pointer_cast<Cover>(tap.view())->card(), true);
    }

    std::string words_;
    std::vector<Piece> pieces_;
    std::weak_ptr<Showcase> showcase_;
    std::shared_ptr<ScrollView> scrollView_;
    std::vector<std::shared_ptr<Cover>> covers_;
};

std::shared_ptr<NavigationController> Showcase::navigation() const {
    return std::static_pointer_cast<NavigationController>(selectedViewController());
}

std::shared_ptr<View> Showcase::cover(size_t card) const {
    const auto grid = std::dynamic_pointer_cast<GridPage>(navigation()->viewControllers().front());
    return grid ? grid->cover(card) : nullptr;
}

void Showcase::perform(double now) const {
    if (const auto grid = std::dynamic_pointer_cast<GridPage>(navigation()->viewControllers().front())) {
        grid->perform(now);
    }
}

std::shared_ptr<ViewController> Showcase::makeVisitor(Visit visit) {
    if (visit == Visit::Alert) {
        const auto alert = AlertController::create(
            "Delete “Dunes”?",
            "The photograph will be deleted from all of your devices.",
            AlertController::Style::Alert
        );
        alert->addAction(AlertAction::create("Cancel", AlertAction::Style::Cancel));
        alert->addAction(AlertAction::create("Delete", AlertAction::Style::Destructive));
        return alert;
    }
    if (visit == Visit::Tip) {
        const auto tip = Tip::create(
            "picture",
            {.title = "Hold a Picture",
             .message = "There is more that you can do with it in its menu.",
             .image = Image::systemNamed("hand.tap")}
        );
        return TipPopoverController::create(tip, cover(1));
    }
    std::shared_ptr<ViewController> page;
    if (visit == Visit::Picker) {
        wheels_ = std::make_shared<DatePicker>();
        wheels_->setMode(DatePickerMode::Date);
        wheels_->setPreferredStyle(DatePickerStyle::Wheels);
        page = std::make_shared<WheelsPage>(wheels_);
    } else {
        page = std::make_shared<InspectorPage>(std::vector<FormSection>{
            {"",
             {FormRow::labeled("Taken", "Today, 6:42 PM"),
              FormRow::labeled("Size", "24.2 MB"),
              FormRow::labeled("Dimensions", "5,568 × 3,712")},
             ""},
            {"Sharing",
             {FormRow::toggle("Show in Gallery", true, [](bool) {}),
              FormRow::toggle("Keep the Original", false, [](bool) {}),
              FormRow::link("Album", "Deserts", [] {})},
             ""},
            {"", {FormRow::button("Delete Photograph", [] {}, true)}, ""}
        });
    }
    page->setTitle(visit == Visit::Picker ? "Show From" : "Dunes");
    const auto navigation = std::make_shared<NavigationController>();
    navigation->setViewControllers({page});
    navigation->setModalPresentationStyle(PresentationStyle::PageSheet);
    const auto sheet = navigation->sheetPresentationController();
    using Detent = SheetPresentationController::Detent;
    if (visit == Visit::Picker) {
        sheet->setDetents({Detent::custom("wheels", [](const auto &) { return 296; })});
    } else {
        sheet->setDetents({Detent::medium(), Detent::large()});
        sheet->setPrefersGrabberVisible(true);
    }
    return navigation;
}

void Showcase::receive(Visit visit) {
    if (presentedViewController()) {
        dismiss(true);
    } else if (visit != Visit::None) {
        visitor_ = visit;
        present(makeVisitor(visit), true);
    }
}

void Showcase::pullUp(bool up) {
    using Sheet = SheetPresentationController;
    const auto sheet = presentedViewController()->sheetPresentationController();
    sheet->animateChanges([&] {
        sheet->setSelectedDetentIdentifier(up ? Sheet::largeDetentIdentifier : Sheet::mediumDetentIdentifier);
    });
}

Visit Showcase::visitor() const {
    return presentedViewController() ? visitor_ : Visit::None;
}

void Showcase::search(const std::string &words, bool active) {
    const auto grid = std::dynamic_pointer_cast<GridPage>(navigation()->viewControllers().front());
    const auto search = grid ? grid->navigationItem()->searchController() : nullptr;
    if (!search) {
        return;
    }
    if (search->isActive() != active && !search->isTransitioning()) {
        search->setActive(active);
    }
    if (search->searchBar()->text() != words) {
        search->searchBar()->setText(words);
    }
    grid->filter(words);
}

void Showcase::dismissMenu(size_t card) const {
    if (const auto picture = cover(card)) {
        for (const auto &interaction : picture->interactions()) {
            if (const auto menu = std::dynamic_pointer_cast<ContextMenuInteraction>(interaction)) {
                menu->dismissMenu();
            }
        }
    }
}

void Showcase::traitCollectionDidChange(const TraitCollection &previous) {
    TabBarController::traitCollectionDidChange(previous);
    if (const auto list = tab("Everything")) {
        // A phone's bar has no room for it.
        list->setHidden(traitCollection().horizontalSizeClass != UserInterfaceSizeClass::Regular);
    }
}

void Showcase::open(size_t card, bool animated) {
    std::static_pointer_cast<GridPage>(navigation()->viewControllers().front())->open(card, animated);
}

void Showcase::viewDidLoad() {
    TabBarController::viewDidLoad();
    setDefinesPresentationContext(true);
    const auto weak = std::weak_ptr(std::static_pointer_cast<Showcase>(shared_from_this()));
    const auto page = [weak](const char *title, std::vector<Piece> pieces, bool searches) {
        const auto navigation = std::make_shared<NavigationController>();
        navigation->navigationBar()->setPrefersLargeTitles(true);
        const auto grid = std::make_shared<GridPage>(title, std::move(pieces), weak);
        if (searches) {
            const auto search = SearchController::create();
            search->searchBar()->setPlaceholder("Components");
            search->setObscuresBackgroundDuringPresentation(false);
            grid->navigationItem()->setSearchController(search);
        }
        navigation->setViewControllers({grid});
        return navigation;
    };
    const auto tab =
        [page](const char *title, const char *symbol, std::vector<Piece> pieces, bool searches = false) {
            return std::make_shared<Tab>(
                title,
                Image::systemNamed(symbol),
                title,
                [page, title, pieces = std::move(pieces), searches](Tab &) {
                    return page(title, pieces, searches);
                }
            );
        };
    const auto search = std::make_shared<SearchTab>([page](Tab &) {
        return page("Search", {{1}, {3}, {7, true}, {4}, {8}, {2, true}, {9}, {10}, {5, true}}, true);
    });
    // Its circle turns into the field.
    search->setAutomaticallyActivatesSearch(true);
    const auto everything =
        std::make_shared<Tab>("Everything", Image::systemNamed("list.bullet"), "Everything", [weak](Tab &) {
            const auto list = std::make_shared<ListPage>();
            if (const auto self = weak.lock()) {
                self->table_ = list->table();
                self->sortTable = [list = list.get()](size_t column) { list->sortBy(column); };
            }
            const auto navigation = std::make_shared<NavigationController>();
            navigation->setViewControllers({list});
            return navigation;
        });
    everything->setHidden(true);
    setTabs(
        {tab("Gallery",
             "square.grid.2x2.fill",
             {{0, true},
              {1},
              {4},
              {2, true},
              {9},
              {5},
              {3, true},
              {8},
              {6},
              {7, true},
              {10},
              {12},
              {11, true}}),
         tab("Controls", "slider.horizontal.3", {{5, true}, {4}, {8}, {10}, {1}, {2, true}, {3, true}}, true),
         tab("Motion", "sparkles", {{7, true}, {6}, {11}, {9, true}, {0}, {12}, {3, true}}),
         everything,
         search}
    );
    setMode(TabBarControllerMode::TabSidebar);
    setTabBarMinimizeBehavior(TabBarMinimizeBehavior::OnScrollDown);
}
