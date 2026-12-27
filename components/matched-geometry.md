title: Matched Geometry
api: Animation/MatchedGeometry.h
summary: Views in different places that are the same thing, and move as one.

## Usage

```cpp
auto small = std::make_shared<View>();
auto large = std::make_shared<View>();
auto player = MatchedGeometry::create({small, large});
player->show(1, Animation::smooth(0.45));
```

Only one of the views shows at a time. The change grows one out of the frame of the other, also when it is interrupted halfway.

::: guidelines
+ Use it when people should follow a thing from one place to another.
- Don't match two views that only look alike.
:::
