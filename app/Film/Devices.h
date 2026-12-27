//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#pragma once
#include "Morphglass/Views/View/View.h"
#include <vector>

// A phone with the measures of an iPhone 17, which react-mockframe took (THIRD_PARTY_NOTICES.md), drawn with
// views: it stays sharp however near the camera is, and stretches on its way to be a window.
namespace phone {
constexpr lightmorph::Size screen{402, 874};
constexpr double corner = 68.5;
// Around the screen: the metal, and the black of the glass.
constexpr double bezel = 15.6;

enum class Model { iPhone, Android };
} // namespace phone

// The computers. They have the same screen.
enum class Machine { Mac, Windows, Linux };

// A laptop, with the measures of a MacBook Pro of the same source.
namespace laptop {
constexpr lightmorph::Size screen{960, 624};
// With its base, and from the top of the lid to its feet.
constexpr lightmorph::Size whole{1207, 728};
constexpr double corner = 11.9;
// Over the screen.
constexpr double bezel = 17.5;
} // namespace laptop

// Rounds a view as the phone is.
void roundCorners(morphglass::View &view, double radius);

// What is behind the screen and around it.
class PhoneBody final : public morphglass::View {
    public:
    static std::shared_ptr<PhoneBody> create(phone::Model model);

    // Around a screen of a size. It is a phone for a part, and the rest of it a window, without an edge.
    void fit(lightmorph::Size screen, double corner, double part);

    private:
    phone::Model model_ = phone::Model::iPhone;
    std::vector<std::shared_ptr<morphglass::View>> bands_;
    std::vector<std::shared_ptr<morphglass::View>> buttons_;
};

// The lid of a laptop, its base and its feet, or a monitor and its foot, around a screen that is drawn over
// it.
class MachineBody final : public morphglass::View {
    public:
    static std::shared_ptr<MachineBody> create(Machine machine);

    // Its origin is the screen's.
    void fit(lightmorph::Size screen);

    // What is around a screen of a size, without the base or the foot.
    lightmorph::Rect lid(lightmorph::Size screen) const;

    private:
    Machine machine_ = Machine::Mac;
    std::vector<std::shared_ptr<morphglass::View>> bands_;
    std::shared_ptr<morphglass::View> hinge_;
    std::shared_ptr<morphglass::View> base_;
    std::shared_ptr<morphglass::View> scoop_;
    std::vector<std::shared_ptr<morphglass::View>> feet_;
};

// What the system of a computer has on its screen, whose size it has: a bar with a clock.
std::shared_ptr<morphglass::View> makeSystemBar(Machine machine);

// What is over the screen: the camera, the clock, the signal and the battery, and the line at the bottom.
class PhoneFront final : public morphglass::View {
    public:
    static std::shared_ptr<PhoneFront> create(phone::Model model);

    void fit(lightmorph::Size screen);

    private:
    phone::Model model_ = phone::Model::iPhone;
    std::shared_ptr<morphglass::View> island_;
    std::shared_ptr<morphglass::View> clock_;
    std::shared_ptr<morphglass::View> state_;
    std::shared_ptr<morphglass::View> line_;
};
