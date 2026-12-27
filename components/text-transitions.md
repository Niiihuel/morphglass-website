title: Text Transitions
api: Text/ContentTransition.h Views/Label/Label.h
summary: Numbers that roll to their new value, and texts that fade into one another.

## Usage

Set the transition once, and change the text within an animation.

```cpp
auto score = std::make_shared<Label>();
score->setContentTransition(ContentTransition::numericText());
score->setText("41");
PropertyAnimator::run(Animation::snappy(), [score] { score->setText("42"); });
```

Pass `true` to `numericText` for a value that counts down: the digits roll the other way.

::: guidelines
+ Use figures of equal width, so the digits that stay don't move.
- Don't roll a number that changes several times a second. Nobody can read it.
:::
