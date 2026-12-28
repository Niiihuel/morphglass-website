title: Accessibility
group: Guidelines
summary: What the library does by itself, what you add, and what hasn't been tried.

## What works

- **Screen readers.** They read and operate the controls: their names, values and states, and what a swipe or a menu would do.
- **Settings.** With less motion nothing travels or grows, with less transparency the glass hides what is behind it, and with more contrast it shows less of it.
- **Text size.** The text styles follow the size in the traits, up to the accessibility sizes.
- **Contrast.** Dynamic colors know when high contrast is on, and can answer with another color.
- **Keyboard.** Focus moves with Tab, and controls respond to the keys people expect.
- **Direction.** Layouts, bars and gestures mirror in right-to-left languages.

```cpp
const auto line = Color::dynamic([](const TraitCollection &traits) {
    return traits.accessibilityContrast == AccessibilityContrast::High ? Color::label() : Color::separator();
});
view->setBackgroundColor(line);
```

## Your own views

The controls of the library say what they are. A view that you draw doesn't, until you tell what it is called and what it does.

```cpp
auto star = std::make_shared<View>();
star->setAccessibilityLabel("Favorite");
star->setAccessibilityHint("Keeps this photo at the top");
star->setAccessibilityTraits(AccessibilityTraits::Button);
view->addSubview(star);
```

## What hasn't been tried

Orca on Linux and TalkBack in Android's emulator were run beside the gallery, and what they say was read. On Windows, macOS and iOS a program did what Narrator and VoiceOver do, but the readers themselves were not run. Nobody who depends on one has used it yet: if you do, [tell us what fails](https://github.com/Niiihuel/Morphglass/issues).

## Before you ship

::: guidelines
+ Give every control a visible title, or a symbol everybody knows. One with only a symbol needs a label.
+ Check the contrast of text over glass with your brightest and darkest content.
+ Go through each task with only the keyboard.
- Don't rely on color, sound or motion alone.
:::
