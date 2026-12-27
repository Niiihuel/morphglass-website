//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#pragma once
#include "Morphglass/Views/View/View.h"
#include <array>
#include <functional>
#include <vector>

namespace morphglass {
class ImageView;
class Label;
class Slider;
class Switch;
class VisualEffectView;
} // namespace morphglass
class ClipView;
class MachineBody;
enum class Machine;

// What is behind the windows: a video, which turns out to be on the screen of a computer.
class Desk final : public morphglass::View {
    public:
    static std::shared_ptr<Desk> create();

    // The video takes the whole view, or for a part the computer's screen, which is at a place. It is as dark
    // as `dim`.
    void show(lightmorph::Rect place, double part, double dim, Machine machine);

    // Where the screen is now.
    lightmorph::Rect screen() const {
        return screen_;
    }

    // And where the lid around it is.
    lightmorph::Rect lid() const {
        return lid_;
    }

    private:
    // By the machine.
    std::array<std::shared_ptr<MachineBody>, 3> bodies_;
    std::array<std::shared_ptr<morphglass::View>, 3> bars_;
    std::shared_ptr<morphglass::View> window_;
    std::shared_ptr<ClipView> clip_;
    std::shared_ptr<morphglass::View> shade_;
    std::shared_ptr<morphglass::View> notch_;
    lightmorph::Rect screen_;
    lightmorph::Rect lid_;
};

// A drop that parts into pieces, each with a control of the desktop.
class Drops final : public morphglass::View {
    public:
    static std::shared_ptr<Drops> create();

    // How large the drop is, how far its pieces have gone from it, and how large all of them are.
    void show(double born, double parted, double scale);

    const std::shared_ptr<morphglass::Slider> &brightness() const {
        return brightness_;
    }

    const std::shared_ptr<morphglass::Switch> &night() const {
        return night_;
    }

    private:
    struct Piece {
        std::shared_ptr<morphglass::VisualEffectView> glass;
        // In places of a grid.
        double column = 0;
        double row = 0;
        double columns = 1;
        // What is in it, for a scale.
        std::function<void(double scale, double height)> layout;
    };

    void add(double column, double row, double columns, std::function<void(double, double)> layout);

    std::shared_ptr<morphglass::VisualEffectView> container_;
    double scale_ = 0;
    std::vector<Piece> pieces_;
    std::shared_ptr<morphglass::Slider> brightness_;
    std::shared_ptr<morphglass::Switch> night_;
};
