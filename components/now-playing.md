title: Now Playing
api: Views/NowPlayingView/NowPlayingView.h Media/MediaPlayer/MediaPlayer.h
summary: The song that plays, on a card of clear glass, as a locked phone shows it.

## Usage

```cpp
std::shared_ptr<MediaPlayer> player;
auto card = NowPlayingView::create(player);
card->setNowPlaying(Image::systemNamed("music.note.list"), "Low Tide", "The Harbor Lights");
card->setTrackHandler([](bool next) { static_cast<void>(next); });
card->setFavoriteHandler([](bool favorite) { static_cast<void>(favorite); });

const auto size = card->sizeThatFits({360, 0});
card->setFrame({16, 16, 360, size.height});
view->addSubview(card);
```

It is as tall as `sizeThatFits` says. A title that doesn't fit goes by slowly, and the time, the buttons and the waves follow the player.

## The picture

Give the card a view behind it and the picture fills that view when it is touched, with its edges going on around it. The handler runs within the animation, so whatever else is there can make room.

```cpp
auto card = NowPlayingView::create();
auto behind = std::make_shared<View>();
view->addSubview(behind);
view->addSubview(card);
card->setArtworkContainer(behind);
card->setArtworkExpansionHandler([](bool expanded) { static_cast<void>(expanded); });
```

## What is spoken

For a podcast or a book, buttons that skip some seconds take the place of the double arrows.

```cpp
auto card = NowPlayingView::create();
card->setSkipInterval(15);
card->setShowsVolume(true);
```

::: guidelines
+ Put it over a photograph or a color: clear glass needs something behind it.
+ Set a [route picker](../route-picker/) when the sound can go somewhere else.
- Don't show a star that does nothing: without a handler there isn't one.
:::
