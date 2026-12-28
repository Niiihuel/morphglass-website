//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#include "Film/ClipView.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <emscripten/emscripten.h>
#include <utility>
#if MORPHGLASS_WEB_WEBGL
#include "WebGL/Contents/ContentEncoder.h"
#include <GLES3/gl3.h>
#endif

using namespace morphglass;

// clang-format off
// How many frames of a video there have been, which starts it. Its picture counts until it plays: a phone
// that saves battery may not let it.
EM_JS(int, film_clip_frame, (int index), {
    const clips = globalThis.morphglassClips ??= [];
    const clip = clips[index] ??= (() => {
        const url = "../assets/film/" + ["sea", "sky", "garden", "night", "petals"][index];
        const made = {frame: 0};
        // Decoded away from the page's thread, which an image element would hold until it is a texture.
        fetch(url + ".webp").then(answer => answer.ok ? answer.blob() : Promise.reject()).then(createImageBitmap).then(picture => {
            made.picture = picture;
            ++made.frame;
        }).catch(() => {});
        if (index === 0 || index === 4) return made;
        made.video = document.createElement("video");
        // The large one is for the screens that can tell, and for what decodes it.
        const large = innerWidth * devicePixelRatio > 1700 &&
            made.video.canPlayType('video/mp4; codecs="av01.0.12M.10"') === "probably";
        Object.assign(made.video, {
            muted: true, loop: true, playsInline: true, preload: "auto"
        });
        const count = () => {
            ++made.frame;
            made.video.requestVideoFrameCallback?.(count);
            // One that nobody looks at rests.
            if (performance.now() - made.asked > 1000) {
                made.rests = true;
                made.video.pause();
            }
        };
        made.video.requestVideoFrameCallback?.(count);
        // Whole: Safari plays from an address only if its server gives parts of a file, and Cloudflare's does not.
        fetch(url + (large ? "-1440.mp4" : ".mp4")).then(answer => answer.ok ? answer.blob() : Promise.reject()).then(file => {
            made.video.src = URL.createObjectURL(file);
            return made.video.play();
        }).catch(() => {});
        return made;
    })();
    if (!clip.video) return clip.frame;
    clip.asked = performance.now();
    if (clip.rests) {
        clip.rests = false;
        clip.video.play().catch(() => {});
    }
    // Without the callback, the video's own time tells.
    return clip.video.requestVideoFrameCallback ? clip.frame : clip.frame + Math.floor(clip.video.currentTime * 30);
});

// Into the texture that is bound.
EM_JS(int, film_clip_upload, (int index), {
    const clip = globalThis.morphglassClips?.[index];
    const source = clip?.video?.readyState > 1 ? clip.video : clip?.picture;
    if (!source) return 0;
    GLctx.texImage2D(GLctx.TEXTURE_2D, 0, GLctx.RGBA8, GLctx.RGBA, GLctx.UNSIGNED_BYTE, source);
    return 1;
});
// clang-format on

namespace {
constexpr double fade = 0.7;
constexpr double slide = 0.95;
// The edge between two clips is this soft, a part of the width, and begins and ends as far outside.
constexpr double softness = 0.12;

struct Showing {
    size_t from = 0;
    size_t to = 0;
    // When the change was asked for.
    double since = -fade;
    Change change = Change::Melt;

    double part(double now) const {
        const double length = change == Change::Slide ? slide : change == Change::Cut ? 0.001 : fade;
        const double part = std::clamp((now - since) / length, 0.0, 1.0);
        return part * part * (3 - 2 * part);
    }
};

Showing showing;

double seconds() {
    return emscripten_get_now() / 1000;
}
} // namespace

void showClip(Clip clip, Change change) {
    // One that is on its way arrives first.
    if (size_t(clip) != showing.to && showing.part(seconds()) >= 1) {
        showing = {showing.to, size_t(clip), seconds(), change};
    }
}

std::optional<double> clipEdge() {
    const double part = showing.part(seconds());
    if (showing.change != Change::Slide || part >= 1) {
        return std::nullopt;
    }
    const double edge = std::lerp(-softness, 1 + softness, part);
    return showing.to > showing.from ? edge : 1 - edge;
}

void loadClip(Clip clip) {
    film_clip_frame(int(clip));
}

ClipView::ClipView() : EncodedContentView("film.clip") {
    setUserInteractionEnabled(false);
    setUpdateHandler([](EncodedContentView &view, const UpdateInfo &) {
        static_cast<ClipView &>(view).update(seconds());
    });
}

void ClipView::update(double now) {
    const auto size = bounds().size;
    if (size.width <= 0 || size.height <= 0) {
        return;
    }
    if (film_clip_frame(int(showing.to)) == 0) {
        // The other one stays until there is something to show.
        showing.since = now;
    }
    const double part = showing.part(now);
    Drawing next;
    next.aspect = float(size.width / size.height);
    next.from = float(part < 1 ? showing.from : showing.to);
    next.to = float(showing.to);
    next.part = float(part);
    next.frames[0] = float(film_clip_frame(int(next.from)));
    next.frames[1] = float(film_clip_frame(int(next.to)));
    if (next.from == float(Clip::Sea) || next.to == float(Clip::Sea)) {
        next.time = float(std::fmod(now, 3600));
    }
    next.side = showing.change != Change::Slide ? 0 : showing.to > showing.from ? 1 : -1;
    if (next != drawing_) {
        drawing_ = next;
        setParameters(next);
    }
}

#if MORPHGLASS_WEB_WEBGL
namespace {
constexpr const char *vertexSource = R"(#version 300 es
out vec2 at;
void main() {
    at = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.0;
    gl_Position = vec4(at * 2.0 - 1.0, 0.0, 1.0);
})";

// Crops the video to the view's proportions, about its middle.
constexpr const char *fragmentSource = R"(#version 300 es
precision highp float;
in vec2 at;
out vec4 color;
uniform sampler2D from, to;
uniform float aspect, part, time, side, softness;
// Whether each of them is the photograph.
uniform bvec2 still;
vec3 clip(sampler2D image, bool goesBy) {
    vec2 size = vec2(textureSize(image, 0));
    float ratio = aspect * size.y / size.x;
    vec2 place = (at - 0.5) * vec2(min(ratio, 1.0), min(1.0 / ratio, 1.0));
    if (goesBy) {
        // As it does under a station, and with the sway of water.
        place = place * 0.8 + 0.095 * vec2(sin(time * 0.11), cos(time * 0.083));
        vec2 wave = place * vec2(size.x / size.y, 1.0);
        place += 0.0016 * sin(wave.yx * vec2(31.0, 27.0) + time * vec2(0.9, 1.1)) +
            0.0011 * sin((wave.x + wave.y) * vec2(47.0, -53.0) + time * vec2(1.3, 1.6));
    }
    return texture(image, 0.5 + place).rgb;
}
void main() {
    // How far it is from the side where the next one comes in.
    float far = side > 0.0 ? at.x : 1.0 - at.x;
    float shown = side == 0.0 ? part
        : smoothstep(-0.5, 0.5, (mix(-softness, 1.0 + softness, part) - far) / softness);
    color = vec4(mix(clip(from, still.x), clip(to, still.y), shown), 1.0);
})";

struct Projector {
    GLuint program = 0;
    GLuint vertices = 0;
    std::array<GLuint, 5> textures{};
    // The frame that each texture has.
    std::array<float, 5> frames{-1, -1, -1, -1, -1};
    GLint aspect = 0;
    GLint part = 0;
    GLint time = 0;
    GLint side = 0;
    GLint still = 0;

    Projector() {
        program = glCreateProgram();
        for (const auto &[type, source] :
             {std::pair{GL_VERTEX_SHADER, vertexSource}, {GL_FRAGMENT_SHADER, fragmentSource}}) {
            const GLuint shader = glCreateShader(GLenum(type));
            glShaderSource(shader, 1, &source, nullptr);
            glCompileShader(shader);
            glAttachShader(program, shader);
            glDeleteShader(shader);
        }
        glLinkProgram(program);
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "from"), 0);
        glUniform1i(glGetUniformLocation(program, "to"), 1);
        aspect = glGetUniformLocation(program, "aspect");
        part = glGetUniformLocation(program, "part");
        time = glGetUniformLocation(program, "time");
        side = glGetUniformLocation(program, "side");
        still = glGetUniformLocation(program, "still");
        glUniform1f(glGetUniformLocation(program, "softness"), GLfloat(softness));
        glUseProgram(0);
        glGenVertexArrays(1, &vertices);
        glGenTextures(GLsizei(textures.size()), textures.data());
    }

    // Whether there is a picture to draw.
    bool bind(GLenum unit, size_t clip, float frame) {
        glActiveTexture(unit);
        glBindTexture(GL_TEXTURE_2D, textures[clip]);
        glBindSampler(unit - GL_TEXTURE0, 0);
        if (frames[clip] == frame) {
            return true;
        }
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        if (film_clip_upload(int(clip))) {
            frames[clip] = frame;
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        return frames[clip] >= 0;
    }
};
} // namespace

void registerClips(lightmorph::webgl::Device &device) {
    const auto projector = std::make_shared<Projector>();
    lightmorph::webgl::registerContentEncoder(
        device, "film.clip", {[projector](const lightmorph::webgl::ContentEncoderArguments &arguments) {
            // Aspect, both clips, how much of the second, the frame of each, the time and the side.
            std::array<float, 8> values{};
            if (arguments.parameters->size() < sizeof(values)) {
                return;
            }
            std::memcpy(values.data(), arguments.parameters->data(), sizeof(values));
            const auto &[aspect, from, to, part, first, second, time, side] = values;
            const bool ready = projector->bind(GL_TEXTURE0, size_t(from), first);
            if (!projector->bind(GL_TEXTURE1, size_t(to), second) || !ready) {
                return;
            }
            glUseProgram(projector->program);
            glBindVertexArray(projector->vertices);
            glDisable(GL_BLEND);
            glUniform1f(projector->aspect, aspect);
            glUniform1f(projector->part, part);
            glUniform1f(projector->time, time);
            glUniform1f(projector->side, side);
            glUniform2i(projector->still, from == float(Clip::Sea), to == float(Clip::Sea));
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }}
    );
}
#endif
