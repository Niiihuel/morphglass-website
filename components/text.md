title: Text
api: Views/Label/Label.h Text/AttributedString/AttributedString.h Text/Font/Font.h
summary: Labels, fonts that follow the reader's text size, and strings with attributes.

## Usage

```cpp
auto title = std::make_shared<Label>();
title->setText("Good Morning");
title->setFont(Font::preferredFont(FontTextStyle::LargeTitle));
title->setAdjustsFontForContentSizeCategory(true);
title->setNumberOfLines(0);
```

Zero lines means as many as it takes.

## Attributes

```cpp
TextAttributes strong;
strong.font = Font::systemFont(17, FontWeight::Semibold);
TextAttributes plain;
plain.font = Font::systemFont(17);
plain.foregroundColor = Color::secondaryLabel();

AttributedString text("Ana ", strong);
text.append("added a photo", plain);

auto label = std::make_shared<Label>();
label->setAttributedText(text);
```

::: guidelines
+ Use the text styles instead of sizes. They keep the hierarchy at every text size.
+ Use `Color::label()` and its secondary and tertiary versions, which adapt to the appearance.
- Don't truncate what people need. Wrap it.
:::
