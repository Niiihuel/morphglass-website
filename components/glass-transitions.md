title: Glass Transitions
api: Views/VisualEffectView/VisualEffectView.h Animation/MatchedGeometry.h
summary: Glass that comes in, leaves, joins and becomes other glass.

## Showing and hiding

`setGlassHidden` animates the material itself. Within a container, the shape grows out of its neighbor.

```cpp
auto extra = std::make_shared<VisualEffectView>(GlassEffect::effectWithStyle(GlassEffectStyle::Regular));
extra->setGlassHidden(true, GlassEffectTransition::MatchedGeometry, Animation::bouncy());
```

| Transition | What happens |
| --- | --- |
| `MatchedGeometry` | The glass flows out of the glass next to it |
| `Materialize` | The material and its content fade in place |
| `Identity` | Nothing: it is there, or it is not |

## One shape around several views

```cpp
auto first = std::make_shared<VisualEffectView>(GlassEffect::effectWithStyle(GlassEffectStyle::Regular));
auto second = std::make_shared<VisualEffectView>(GlassEffect::effectWithStyle(GlassEffectStyle::Regular));
first->setGlassUnionIdentifier("tools");
second->setGlassUnionIdentifier("tools");
```

::: guidelines
+ Let new controls come out of the one that was pressed. It says where they came from.
- Don't animate glass that nobody asked to move.
:::
