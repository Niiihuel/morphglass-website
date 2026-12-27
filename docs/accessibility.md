title: Accessibility
group: Guidelines
summary: What works today, what doesn't yet, and what to do meanwhile.

## What works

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

## What doesn't yet

Screen readers can't read an interface made with Morphglass on any platform, because views don't expose a name or a role. It is the next large piece of the [roadmap](https://github.com/Niiihuel/Morphglass/blob/main/Documentation/Roadmap.md), on AccessKit. The settings for reduced motion and reduced transparency aren't read either.

If your app has to work with a screen reader today, Morphglass isn't ready for it.

## Meanwhile

::: guidelines
+ Give every control a visible title, or a symbol everybody knows.
+ Check the contrast of text over glass with your brightest and darkest content.
+ Go through each task with only the keyboard.
- Don't rely on color, sound or motion alone.
:::
