title: Platforms
group: Get Started
summary: Where Morphglass runs today, how it was tried, and what is missing.

## Status

| Platform | Renderer | State |
| --- | --- | --- |
| Linux | Vulkan | The whole gallery and its tests run on Wayland. On X11 only the video player was tried, and nothing on GNOME |
| Web | WebGPU, WebGL 2 | The whole gallery runs in Chromium. This site is it |
| Android | Vulkan | The gallery runs in an emulator. Not tried on a device |
| macOS | Metal | Builds, and its tests pass in continuous integration |
| iOS | Metal | Builds, and the gallery opens in the simulator |
| Windows | Vulkan | The gallery and its tests run on Windows Server with a software driver, and with Wine. Not tried on a computer with a graphics card |
| tvOS | Metal | Builds, and the gallery opens in the simulator. Not tried with a remote or on an Apple TV |
| Android TV | Vulkan | The gallery runs in an emulator of Android 14, with the keys of a remote. The one of Android 16 closes it as it opens |
| Linux on a television | Vulkan | The gallery runs, with the keyboard as the remote |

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

- **Accessibility.** Screen readers read and operate the interface on every platform, but no one who uses them every day has tried it. See [Accessibility](../accessibility/).
- **Haptics.** Apple's platforms and Android have them. Linux and the web don't.
- **Fonts by name.** On Linux and the web, use the system font.
- **Mixed directions.** On the web, a line that mixes left-to-right and right-to-left text keeps its runs in logical order.
