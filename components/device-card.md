title: Device Card
api: Controllers/DeviceCardController/DeviceCardController.h
summary: Comes up when a device is near, to connect it or to see its batteries.

## Usage

```cpp
auto card = DeviceCardController::create({
    .name = "Headphones",
    .picture = std::make_shared<ImageView>(Image::systemNamed("speaker.wave.3.fill")),
    .message = "They are on and near.",
    .actionTitle = "Connect",
    .action = [] {}
});
controller->present(card, true);
```

A drag down, a tap outside or its button close it. Morphglass doesn't look for devices: your app does, and presents the card.

## Batteries

`setCard` changes the card while it is open. What is new fades in, what stays moves to its place, and the card takes the height that it needs: from asking to connect to the level of each battery, for example.

```cpp
const auto part = [](const char *symbol, const char *name, double level) {
    return DevicePart{
        .picture = std::make_shared<ImageView>(Image::systemNamed(symbol)), .name = name, .batteryLevel = level
    };
};
auto card = DeviceCardController::create({.name = "Earbuds"});
controller->present(card, true);

card->setCard({
    .name = "Earbuds",
    .parts = {part("speaker.fill", "Left", 0.8), part("speaker.fill", "Right", 0.75)},
    .actionTitle = "Done",
    .action = [] {}
});
```

::: guidelines
+ Show the picture of the very device that is near, so that nobody connects another one.
+ Keep the same picture view between two cards: it stays in its place.
- Don't bring it up again for a device that was just dismissed.
:::
