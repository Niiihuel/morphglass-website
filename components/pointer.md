title: Pointer
api: Interactions/PointerInteraction/PointerInteraction.h Interactions/PointerInteraction/PointerStyle.h Interactions/PointerInteraction/PointerEffect.h Interactions/PointerInteraction/PointerShape.h
summary: Changes the pointer over a view, and the view under the pointer.

## Usage

Controls have their effect already. For a view of your own, add the interaction and say which style each region has.

```cpp
class Lifts final : public PointerInteractionDelegate {
    public:
    std::optional<PointerStyle>
    styleForRegion(PointerInteraction &interaction, const std::shared_ptr<PointerRegion> &) override {
        const auto view = interaction.view();
        if (!view) {
            return std::nullopt;
        }
        return PointerStyle::styleWithEffect(PointerLiftEffect::effectWithPreview(TargetedPreview(view)));
    }
};

const auto lifts = std::make_shared<Lifts>();
auto tile = std::make_shared<View>();
tile->addInteraction(std::make_shared<PointerInteraction>(lifts));
```

| Effect | Suits |
| --- | --- |
| `PointerHighlightEffect` | Small targets without a background, such as bar buttons |
| `PointerLiftEffect` | Icons and tiles of medium size |
| `PointerHoverEffect` | Large areas, such as cards |

## A shape

```cpp
const auto beam = PointerStyle::styleWithShape(PointerShape::beamWithPreferredLength(22, Axis::Vertical));
```

::: guidelines
+ Make the region larger than what is drawn, so the pointer catches it early.
- Don't hide information that is only visible with a pointer. Touch has no hover.
:::
