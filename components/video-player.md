title: Video Player
api: Views/PlayerView/PlayerView.h Media/MediaPlayer/MediaPlayer.h Controllers/PlayerViewController/PlayerViewController.h
summary: Shows a video with its controls, in a page or in the whole screen.

## Usage

```cpp
std::shared_ptr<MediaPlayer> player; // Yours, or FFmpegPlayer::open("clip.mkv") on the desktop.
auto video = PlayerView::create(player);
video->setFrame({0, 0, 640, 360});
view->addSubview(video);
```

The controls come with a tap or with the pointer, and leave by themselves while the video plays. Space plays and pauses, the arrows skip and change the volume, `F` fills the screen and `M` mutes.

## What plays

The view draws and controls; it doesn't decode. It talks to a `MediaPlayer`, a class that you implement over whatever decodes your video: its picture for now, its time, its speed, its volume, and its subtitles and languages if it has them.

On Linux and Windows there is one made, over FFmpeg. Build it with `-DMORPHGLASS_BUILD_FFMPEG=ON` and link `Morphglass::FFmpeg`.

## Controls

On the desktop the controls are a panel that floats over the video, bars at its edges, or only a button. On a phone they are the same buttons over the video, whatever the style.

```cpp
auto video = PlayerView::create();
video->setControlsStyle(PlayerControlsStyle::Floating);
video->setSpeeds({0.5, 1, 1.5, 2});
video->setFillsBounds(true);
```

To open a video in the whole screen without a page behind it, present a controller:

```cpp
std::shared_ptr<MediaPlayer> player;
controller->present(PlayerViewController::create(player), true);
```

::: guidelines
+ Leave room around the video, so that the way to the whole screen has somewhere to come from.
+ Put your own signs in `contentOverlayView`: they stay under the controls.
- Don't play with sound before anybody asks for it.
:::
