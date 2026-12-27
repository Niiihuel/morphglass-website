title: Disclosure Group
api: Views/DisclosureGroup/DisclosureGroup.h Views/GroupBox/GroupBox.h
summary: Content that shows on demand, and boxes that group it.

## Usage

```cpp
auto details = std::make_shared<Label>();
details->setText("f/1.8, 1/250 s, ISO 100");
auto group = DisclosureGroup::create("Camera", details);
group->setExpansionHandler([](bool expanded) { static_cast<void>(expanded); });
group->setExpanded(true, true);
```

## Group box

```cpp
auto content = std::make_shared<Label>();
content->setText("8,412 steps");
auto box = GroupBox::create("Today", content);
```

::: guidelines
+ Say in the title what is inside, and keep it the same when it opens.
- Don't hide what most people need.
:::
