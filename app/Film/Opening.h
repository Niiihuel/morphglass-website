//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#pragma once
#include "Morphglass/Views/View/View.h"
#include <vector>

namespace morphglass {
class Label;
class LiquidLensView;
class SegmentedControl;
class Slider;
class Toolbar;
} // namespace morphglass
class ClipView;
class PhoneBody;
class PhoneFront;

struct Moment {
    double at;
    double value;
};

// The value at a moment, leaving one key and reaching the next without a jolt.
double track(double at, const std::vector<Moment> &keys);

// How the film begins: the library's name, a drop of glass that crosses it and grows until the screen is
// inside of it, what the library is, in a few words that the drop turns into the next ones, and controls.
class Opening final : public morphglass::View {
    public:
    static std::shared_ptr<Opening> create();

    // What there is at a moment. The place is the screen of the phone that the window turns out to be, at the
    // phone's scale, the dock where that screen has its toolbar, and away how much of the way there it has
    // gone.
    void
    show(double at, lightmorph::Rect place, lightmorph::Rect dock, double scale, double away, double lift);

    // The pane of glass that brings the next video.
    void sweep();

    const std::shared_ptr<morphglass::Slider> &slider() const {
        return slider_;
    }

    const std::shared_ptr<morphglass::SegmentedControl> &segments() const {
        return segments_;
    }

    private:
    void configure();

    // A line of words, letter by letter.
    struct Phrase {
        std::vector<std::shared_ptr<morphglass::Label>> letters;
        // The middle of each letter, from the middle of the line.
        std::vector<double> places;
        double width = 0;
    };

    // The words over the video, and the drop that melts them.
    void say(double at, double sliderScale, bool waits);

    // At a size, in the middle of the screen or somewhat above it.
    static void put(morphglass::View &view, lightmorph::Point center, double scale, double alpha);

    std::shared_ptr<morphglass::Label> name_;
    // Where the drop stops: the middle of a letter with a hole, in the name's own coordinates.
    lightmorph::Point hole_;
    // The phone around the video, while the video is not a phone's screen yet.
    std::shared_ptr<PhoneBody> phone_;
    std::shared_ptr<PhoneFront> front_;
    std::shared_ptr<morphglass::View> window_;
    std::shared_ptr<ClipView> clip_;
    std::shared_ptr<morphglass::View> shade_;
    std::vector<Phrase> phrases_;
    std::shared_ptr<morphglass::LiquidLensView> drop_;
    std::shared_ptr<morphglass::Slider> slider_;
    std::shared_ptr<morphglass::SegmentedControl> segments_;
    std::shared_ptr<morphglass::LiquidLensView> pane_;
    // It has the segments, and in the end what the phone's has.
    std::shared_ptr<morphglass::Toolbar> bar_;
    size_t barItems_ = 0;
};
