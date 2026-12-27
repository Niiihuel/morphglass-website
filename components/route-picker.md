title: Route Picker
api: Controllers/RoutePickerController/RoutePickerController.h
summary: Chooses where sound plays, with a volume for each output.

## Usage

```cpp
std::vector<AudioRoute> routes{
    {.name = "This Computer", .image = Image::systemNamed("speaker.fill"), .batteryLevel = std::nullopt, .volume = 0.6},
    {.name = "Headphones", .image = Image::systemNamed("speaker.wave.3.fill"), .batteryLevel = 0.8, .volume = 0.4},
};
auto picker = RoutePickerController::create(routes, 0);
picker->setNowPlaying(Image::systemNamed("music.note.list"), "Blue Hour", "Northern Lights");
picker->setPlaying(true);
picker->setSourceView(view);
picker->setSelectionHandler([](size_t index) { static_cast<void>(index); });
picker->setVolumeHandler([](size_t index, double volume) { static_cast<void>(index + volume); });
controller->present(picker, true);
```

The controller doesn't look for devices. Your app lists them and calls `setRoutes` when they change.

::: guidelines
+ Update the list while it is open, as devices come and go.
+ Move the sound first and confirm after: people hear that it worked.
- Don't list outputs that can't be used right now.
:::
