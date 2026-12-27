title: Platforms
group: Get Started
summary: Where Morphglass runs today, how it was tried, and what is missing.

## Status

| Platform | Renderer | State |
| --- | --- | --- |
| Linux | Vulkan | The whole gallery and its tests run on Wayland. Not tried on X11 or GNOME |
| Web | WebGPU, WebGL 2 | The whole gallery runs in Chromium. This site is it |
| Android | Vulkan | Runs in an emulator. Not tried on a device |
| macOS | Metal | Builds, and its tests pass in continuous integration |
| iOS | Metal | Builds, and the gallery opens in the simulator |
| Windows | Vulkan | The core builds and its tests pass. There is no window, text or images yet |

## On the web

The canvas host picks the scene up from the page. WebGPU is used when the browser has it, and WebGL 2 otherwise.

```sh
./script/run_web.sh                   # Builds, serves and watches
./script/run_web.sh --backend webgl   # WebGL 2 only
```

The page can tell the scene what it needs to know with globals that can change at any time.

| Global | What it is |
| --- | --- |
| `morphglassAppearance` | `"light"` or `"dark"`. The browser's, if it is missing |
| `morphglassSafeAreaInsets` | The parts of the canvas the device covers |
| `morphglassDisplayCornerRadius` | The radius of the display's corners |

## What is missing

- **Accessibility.** Screen readers don't see the interface yet, on any platform. It is planned on AccessKit.
- **Haptics.** Apple's platforms and Android have them. Linux and the web don't.
- **Fonts by name.** On Linux and the web, use the system font.
- **Mixed directions.** On the web, a line that mixes left-to-right and right-to-left text keeps its runs in logical order.
