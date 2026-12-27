title: Introduction
group: Get Started
summary: What Morphglass is, what it does for you, and what it leaves to you.

Morphglass is a C++20 library to build interfaces with the programming model of Apple's UIKit: views, view controllers, a responder chain, gestures that arbitrate with one another, spring animations, traits, and materials of blur and glass. It draws everything itself, so an app looks and behaves the same on every platform.

It is based on [UiUi](https://github.com/ktiays/UiUi) by ktiays, and draws through [Lightmorph](https://github.com/Niiihuel/Lightmorph), a layer renderer for Metal, Vulkan, WebGPU and WebGL 2. It is not affiliated with Apple.

## What is in it

- **{{count}} pages of components.** Buttons and switches, lists and tables, sheets, menus, search, tabs, sidebars, drag and drop.
- **Liquid Glass.** Panels that refract what is behind them, merge when they come close, and lift a lens under the finger.
- **Motion.** Springs that take over from one another without a jump, held by a finger or let go.
- **Text and input.** Selection, input methods, clipboard, undo and find, on Linux and the web.

## The previews are the library

Every preview on this site is the library itself, compiled to WebAssembly. Click them, drag them, scroll them. There are no pictures of components, except until they start.

## The names

In code the namespace is `morphglass`, the headers are under `Morphglass/`, and the CMake target is `Morphglass::Morphglass`. The types that come from the renderer, as `Rect` and `Size`, are in `lightmorph`.

The examples on this site assume `using namespace morphglass;`, and that there is a `view` and the `controller` that shows it. All of them are compiled against the headers.

## Where to go next

- [Installation](../installation/) adds the library to a CMake project.
- [Your First Screen](../first-screen/) opens a window with a list and a button.
- [Liquid Glass](../liquid-glass/) says when to use glass, and when not to.
- [Components](../../components/) has them all, live.
