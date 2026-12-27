title: Animators
api: Animation/PropertyAnimator.h Animation/Animation.h Animation/Spring.h Interactions/PhaseAnimator/PhaseAnimator.h Interactions/KeyframeAnimator/KeyframeAnimator.h Animation/KeyframeTrack.h
summary: Animations that can be held, reversed, split in phases or written as keyframes.

## Usage

```cpp
auto card = std::make_shared<View>();
View::animateSpring(0.5, 0.2, 0, 0, {}, [card] {
    card->setCenter({200, 120});
    card->setAlpha(1);
});
```

A new animation of the same property starts from where the view is, with the speed it has.

## Held by a finger

```cpp
auto panel = std::make_shared<View>();
auto opening = PropertyAnimator::create(Animation::smooth(0.6), [panel] { panel->setCenter({200, 400}); });
opening->setFractionComplete(0.4); // While the finger drags.
opening->continueAnimation();      // When it lets go.
```

## Phases

```cpp
auto dot = std::make_shared<View>();
dot->addInteraction(PhaseAnimator::create(3, [](View &view, size_t phase) {
    view.setTransform(lightmorph::Transform3D::scale(1 + 0.2 * phase, 1 + 0.2 * phase));
}));
```

::: guidelines
+ Animate with springs what people can grab. They pick the speed of the finger up.
+ Move less when the system asks for reduced motion.
- Don't make people wait for an animation. Let the next tap interrupt it.
:::
