//
//  Created by ktiays on 2026/11/10.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

// KitGallery in the browser: the split-view gallery (a split view with the component list in
// its sidebar, collapsing to the list's navigation stack in a narrow window) rendered by Lightmorph's WebGPU
// backend into the page's canvas. `?component=<name>` selects the initial component page, and with `&embed`
// that page is all there is, as the website's documentation shows it. `?scene=film`,
// `?scene=counter`, the app its guide builds, `?scene=performance`, the charts of a panel, and
// `?scene=tile&component=<name>` are the website's too.

#include "KitGallery/Darwin/KitGallery/Gallery/GalleryScene.h"
#include "KitGallery/Darwin/KitGallery/Gallery/Tile/GalleryTile.h"
#include "KitGallery/Darwin/KitGalleryIOS/Gallery/GalleryListViewController.h"
#include "KitGallery/Darwin/KitGalleryIOS/Gallery/GalleryPages.h"
#include "Counter/CounterController.h"
#include "Film/ClipView.h"
#include "Film/FilmView.h"
#include "Performance/PerformanceController.h"
#include "Platform/Web/include/MorphglassCanvasHost.h"
#include "Source/Resources/Internal/ResourceLocation.h"
#include "Morphglass/Views/HomeGrabber/HomeGrabberView.h"
#include <emscripten/emscripten.h>
#include <optional>
#include <string>

namespace morphglass::detail {
std::span<const uint8_t> kitGalleryResourceArchive();
std::span<const uint8_t> siteResourceArchive();
} // namespace morphglass::detail

// clang-format off
// The value of a query parameter, or -1 without it.
EM_JS(int, gallery_parameter, (const char *name, char *out, int capacity), {
    var value = new URLSearchParams(globalThis.location ? globalThis.location.search : "").get(UTF8ToString(name));
    stringToUTF8(value || "", out, capacity);
    return value === null ? -1 : 0;
});
// clang-format on

namespace {
std::optional<std::string> parameter(const char *name) {
    char value[256] = {};
    return gallery_parameter(name, value, sizeof(value)) < 0 ? std::nullopt
                                                             : std::optional<std::string>(value);
}

std::optional<size_t> requestedComponent() {
    const std::string name = parameter("component").value_or("");
    for (size_t component = 0; component < galleryComponentCount(); ++component) {
        if (galleryComponentName(component) == name) {
            return component;
        }
    }
    return std::nullopt;
}

class SceneViewController final : public morphglass::ViewController {
    public:
    explicit SceneViewController(std::shared_ptr<morphglass::View> scene) : scene_(std::move(scene)) {}

    protected:
    void loadView() override {
        setView(scene_);
    }

    private:
    std::shared_ptr<morphglass::View> scene_;
};

// The page of one component without the gallery around it.
std::shared_ptr<morphglass::ViewController> makeEmbeddedPage(size_t component) {
    auto page = makeGalleryPage(component);
    auto navigation = std::make_shared<morphglass::NavigationController>();
    navigation->setViewControllers({page});
    // The title is that of the documentation's page. A bar that only repeats it takes room.
    page->view();
    const auto item = page->navigationItem();
    navigation->setNavigationBarHidden(
        item->leftBarButtonItems().empty() && item->rightBarButtonItems().empty() &&
        !item->searchController() && !item->titleView()
    );
    return navigation;
}
} // namespace

int main() {
    morphglass::detail::registerEmbeddedResource(
        "KitGallery.resources", morphglass::detail::kitGalleryResourceArchive()
    );
    morphglass::detail::registerEmbeddedResource("Site.resources", morphglass::detail::siteResourceArchive());
    static const auto host =
        morphglass::CanvasHost::start("#canvas", []() -> std::shared_ptr<morphglass::ViewController> {
            if (parameter("scene") == "film") {
                return makeFilmViewController();
            }
            if (parameter("scene") == "performance") {
                return makePerformanceViewController();
            }
            if (parameter("scene") == "counter") {
                auto navigation = std::make_shared<morphglass::NavigationController>();
                navigation->setViewControllers({std::make_shared<website::CounterController>()});
                return navigation;
            }
            if (const auto component = requestedComponent()) {
                if (parameter("scene") == "tile") {
                    return std::make_shared<SceneViewController>(makeGalleryTile(*component, true));
                }
                if (parameter("embed")) {
                    return makeEmbeddedPage(*component);
                }
            }
            return makeGallerySplitViewController(requestedComponent());
        });
#if MORPHGLASS_WEB_WEBGL
    if (parameter("scene") == "film") {
        host->setDeviceHandler([](lightmorph::webgl::Device &device) { registerClips(device); });
    }
#endif
    if (parameter("scene") || parameter("embed")) {
        host->homeGrabberView()->setHidden(true);
    }
    return 0;
}
