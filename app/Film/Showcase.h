//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#pragma once

#include "Morphglass/Controllers/TabBarController/TabBarController.h"
#include <functional>
#include <optional>
#include <string>

namespace morphglass {
class BarButtonItem;
class DatePicker;
class InspectorController;
class NavigationController;
class SegmentedControl;
class Slider;
class Switch;
class Table;
} // namespace morphglass

// What comes over the gallery for a while.
enum class Visit { None, Sheet, Alert, Picker, Tip };

// A piece of glass over a video, and the controls that change it in an inspector.
struct Studio {
    std::shared_ptr<morphglass::InspectorController> controller;
    std::shared_ptr<morphglass::Slider> size;
    std::shared_ptr<morphglass::Slider> corners;
    std::shared_ptr<morphglass::SegmentedControl> style;
    std::shared_ptr<morphglass::Switch> tint;
};

// What the toolbar of an open picture has.
std::vector<std::shared_ptr<morphglass::BarButtonItem>> makeViewerItems();

// What the website's film is about: a gallery whose pictures are the library's components, alive. It is one
// application for any width: in a phone it has a tab bar, and in a window a sidebar.
class Showcase final : public morphglass::TabBarController {
    public:
    std::shared_ptr<morphglass::NavigationController> navigation() const;

    // The picture of a component in the grid that shows, if it is there.
    std::shared_ptr<morphglass::View> cover(size_t card) const;

    // The components of the pictures that show do what they are for, one after the other.
    void perform(double now) const;

    // Presents it, or sends away the one that there is.
    void receive(Visit visit);

    Visit visitor() const;

    // Whether the sheet has its full height or half of it.
    void pullUp(bool up);

    // The wheels of the picker, once it came.
    const std::shared_ptr<morphglass::DatePicker> &wheels() const {
        return wheels_;
    }

    // Looks for something in the tab that shows: its bar has the words, and the pictures that have them in
    // their names stay.
    void search(const std::string &words, bool active);

    // Opens one as large as the screen.
    void open(size_t card, bool animated);

    // The menu of a picture, if it shows.
    void dismissMenu(size_t card) const;

    // The glass, once it was opened.
    const std::optional<Studio> &studio() const {
        return studio_;
    }

    // The list of everything, once it was shown.
    const std::shared_ptr<morphglass::Table> &table() const {
        return table_;
    }

    // Sorts it as a tap on the title of a column does.
    std::function<void(size_t column)> sortTable;

    protected:
    void viewDidLoad() override;

    void traitCollectionDidChange(const morphglass::TraitCollection &previous) override;

    private:
    friend class GridPage;

    std::shared_ptr<morphglass::ViewController> makeVisitor(Visit visit);

    Visit visitor_ = Visit::None;
    std::shared_ptr<morphglass::DatePicker> wheels_;
    std::optional<Studio> studio_;
    std::shared_ptr<morphglass::Table> table_;
};
