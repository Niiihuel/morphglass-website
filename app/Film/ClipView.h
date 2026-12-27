//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#pragma once
#include "Morphglass/Views/EncodedContentView/EncodedContentView.h"
#include <optional>

// The videos of the website's film. Its segmented control has the first ones, in their order.
enum class Clip { Sea, Sky, Garden, Night, Petals };

// It melts in, or it slides in from the side where its segment is, or it is there at once.
enum class Change { Melt, Slide, Cut };

// Every clip view shows the same one, and all of them go to the next together.
void showClip(Clip clip, Change change);

// Where the edge of the one that slides in is, a part of the width.
std::optional<double> clipEdge();

// Asks for a video before it has to show.
void loadClip(Clip clip);

// A video that the glass over it bends as any other content: its frames go from the browser's decoder to a
// texture of the renderer's device, and the library draws it. It fills the view, cropped. The sea is a
// photograph, which goes by, and the petals are a picture.
class ClipView final : public morphglass::EncodedContentView {
    public:
    ClipView();

    private:
    void update(double now);

    // What the last drawing was made with.
    struct Drawing {
        float aspect = 0;
        float from = 0;
        float to = 0;
        float part = 0;
        // Of each video.
        float frames[2]{};
        // For what moves by itself.
        float time = 0;
        // Where the next one comes from: the left, the right, or nowhere.
        float side = 0;
        bool operator==(const Drawing &) const = default;
    };

    Drawing drawing_;
};

#if MORPHGLASS_WEB_WEBGL
namespace lightmorph::webgl {
class Device;
}

// Lets the device draw the clips.
void registerClips(lightmorph::webgl::Device &device);
#endif
