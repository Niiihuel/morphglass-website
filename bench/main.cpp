// Created by niihuel on 2026/12/27.
// Copyright (c) 2026 niihuel. All rights reserved.

// A window with one thing to measure: Bench <first|list|switches|segments|tap|still> [seconds]. The first of them says
// when its second frame begins, which is when the first one was handed over, and what screen it is on.
// MORPHGLASS_FRAME_LOG says the rest.

#include "Morphglass/Application/Window.h"
#include "Morphglass/Application/WindowScene.h"
#include "Morphglass/Controllers/ViewController.h"
#include "Morphglass/Events/EventDispatcher.h"
#include "Morphglass/Events/Timer/Timer.h"
#include "Morphglass/Views/Label/Label.h"
#include "Morphglass/Views/SegmentedControl/SegmentedControl.h"
#include "Morphglass/Views/Switch/Switch.h"
#include "Morphglass/Views/TableView/TableView.h"
#include "MorphglassSDLHost.h"
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace morphglass;

namespace {
class Row final : public TableViewCell {
    public:
    Row() : TableViewCell(TableViewCellStyle::Default) {
        icon->setFrame({16, 8, 28, 28});
        icon->setCornerConfiguration(CornerConfiguration::uniformCorners(CornerRadius::fixed(7)));
        title->setFont(Font::systemFont(17));
        title->setFrame({56, 3, 500, 21});
        detail->setFont(Font::systemFont(12));
        detail->setTextColor(Color::secondaryLabel());
        detail->setFrame({56, 24, 500, 16});
    }

    const std::shared_ptr<View> icon = std::make_shared<View>();
    const std::shared_ptr<Label> title = std::make_shared<Label>();
    const std::shared_ptr<Label> detail = std::make_shared<Label>();
};

class Screen final : public ViewController, public TableViewDataSource {
    public:
    Screen(std::string what, double seconds) : what_(std::move(what)), seconds_(seconds) {}

    std::function<void()> shown;
    std::function<void()> finished;

    void begin() {
        const auto scene = view()->window()->windowScene();
        if (what_ == "list" || what_ == "first") {
            link_ = scene->createUpdateLink([this](const UpdateInfo &) {
                if (++frames_ == 2) {
                    shown();
                }
                if (table_) {
                    table_->setContentOffset({0, double(frames_) * 4});
                }
            });
        }
        if (what_ == "switches") {
            // One after the other, so that there is always one that turns.
            every(0.08, [this] {
                const auto &next = switches_[turned_++ * 7 % switches_.size()];
                next->setOn(!next->isOn(), true);
            });
        } else if (what_ == "segments") {
            every(0.5, [this] { segments_->setSelectedSegmentIndex(++turned_ % 4, true); });
        } else if (what_ == "tap") {
            every(4, [this] { switches_[0]->setOn(!switches_[0]->isOn(), true); });
        }
        if (seconds_ > 0) {
            view()->window()->eventDispatcher()->addTimer(Timer::create(seconds_, false, [this](Timer &) { finished(); }));
        }
    }

    protected:
    void viewDidLoad() override {
        ViewController::viewDidLoad();
        view()->setBackgroundColor(Color::systemBackground());
        if (what_ == "list") {
            table_ = std::make_shared<TableView>(TableViewStyle::Plain);
            table_->registerCell("row", [] {
                auto row = std::make_shared<Row>();
                for (const std::shared_ptr<View> &part : {row->icon, std::shared_ptr<View>(row->title), std::shared_ptr<View>(row->detail)}) {
                    row->contentView()->addSubview(part);
                }
                return row;
            });
            table_->setRowHeight(44);
            table_->setDataSource(std::dynamic_pointer_cast<Screen>(shared_from_this()));
            view()->addSubview(table_);
        } else if (what_ == "segments") {
            segments_ = std::make_shared<SegmentedControl>();
            segments_->setSegments({{"Day"}, {"Week"}, {"Month"}, {"Year"}});
            segments_->setSelectedSegmentIndex(0);
            view()->addSubview(segments_);
        } else {
            for (int i = 0; i < (what_ == "switches" ? 40 : 1); ++i) {
                switches_.push_back(std::make_shared<Switch>());
                view()->addSubview(switches_.back());
            }
        }
    }

    void viewDidLayoutSubviews() override {
        const auto size = view()->bounds().size;
        if (table_) {
            table_->setFrame({0, 0, size.width, size.height});
        }
        if (segments_) {
            segments_->setFrame({size.width / 2 - 200, size.height / 2 - 16, 400, 32});
        }
        for (size_t i = 0; i < switches_.size(); ++i) {
            switches_[i]->setCenter({size.width / 9 * double(1 + i % 8), size.height / 6 * double(1 + i / 8)});
        }
    }

    size_t numberOfRowsInSection(TableView &, size_t) override {
        return 10000;
    }

    std::shared_ptr<TableViewCell> cellForRowAtIndexPath(TableView &table, const IndexPath &path) override {
        const Color colors[]{Color::systemRed(), Color::systemOrange(), Color::systemGreen(), Color::systemBlue()};
        const auto cell = std::static_pointer_cast<Row>(table.dequeueReusableCell("row", path));
        cell->icon->setBackgroundColor(colors[path.item % 4]);
        cell->title->setText("Row number " + std::to_string(path.item));
        cell->detail->setText("Detail of the element " + std::to_string(path.item));
        return cell;
    }

    private:
    void every(double interval, std::function<void()> block) {
        view()->window()->eventDispatcher()->addTimer(
            Timer::create(interval, true, [block = std::move(block)](Timer &) { block(); })
        );
    }

    const std::string what_;
    const double seconds_;
    std::shared_ptr<UpdateLink> link_;
    std::shared_ptr<TableView> table_;
    std::shared_ptr<SegmentedControl> segments_;
    std::vector<std::shared_ptr<Switch>> switches_;
    size_t frames_ = 0;
    size_t turned_ = 0;
};
} // namespace

int main(int argc, char **argv) {
    SDLHost::Options options;
    options.title = "Morphglass Bench";
    options.size = {1440, 900};
    options.appearanceOverride = UserInterfaceStyle::Light;
    std::shared_ptr<Screen> screen;
    const auto host = SDLHost::create(options, [&] {
        return screen = std::make_shared<Screen>(argc > 1 ? argv[1] : "list", argc > 2 ? std::atof(argv[2]) : 0);
    });
    if (!host) {
        return EXIT_FAILURE;
    }
    screen->finished = [&] { host->close(); };
    screen->shown = [&] {
        int width = 0, height = 0;
        SDL_GetWindowSizeInPixels(host->window(), &width, &height);
        const auto *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(host->window()));
        std::printf("shown %d %d %g\n", width, height, mode ? mode->refresh_rate : 0);
        std::fflush(stdout);
    };
    screen->begin();
    host->run();
}
