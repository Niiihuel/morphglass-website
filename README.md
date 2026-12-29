# Morphglass's website

The landing, the guides, and a page for every component of [Morphglass](https://github.com/Niiihuel/Morphglass) with a live preview, examples, guidelines and the reference. Everything that moves is the library itself, compiled to WebAssembly.

The library is a submodule. The number of components, their names, their sections, the version and the reference are read from it: nothing here repeats them.

```sh
git clone --recurse-submodules https://github.com/Niiihuel/morphglass-website.git
cd morphglass-website
python3 build.py --app --serve   # On http://127.0.0.1:8790. Needs CMake and Ninja; it fetches the rest
```

After that, `python3 build.py --serve` is enough for a change in the pages. The result, in `.build/Website`, is made of static files.

## A new version of the library

Every day, and when it is run by hand, `.github/workflows/publish.yml` looks for a newer release of the library. If there is one it moves the submodule, builds, photographs the components that have no picture, commits both and publishes. A component that has no page here gets a short one, with its preview and its reference, until somebody writes `components/<name>.md`.

By hand:

```sh
git -C Morphglass fetch --tags && git -C Morphglass checkout v0.0.3
python3 build.py --app --shots missing
```

## Where everything is

| What | Where |
| --- | --- |
| A component | `components/<name>.md`. `api` names its headers, from the library's `include/Morphglass`, and `gallery` its page in the gallery if it isn't the title |
| A guide | `docs/<name>.md`, in the order of `DOCS` in `build.py` |
| The landing | `landing.html` |
| The scenes of the landing, which the scroll plays | `app/Film` |
| The charts over the figures of the performance | `app/Performance` |
| The film of the introduction | `assets/film/film.mp4` and, in pieces for Safari and Chrome, `assets/film/film` |
| The look and the behavior | `assets/site.css` and `assets/site.js` |
| The page of the performance | `performance.py`, that draws `bench/results.json` |
| Where it is published | `wrangler.jsonc` and `app/_headers`, for Cloudflare |

The build fails if a link goes nowhere, or if the guide to the first screen isn't the code that runs beside it. Two more things are run by hand:

```sh
python3 check.py           # Compiles every example against the headers. Needs Clang
python3 build.py --shots   # Photographs everything again, for while it loads. Needs Chromium, Node and ImageMagick
```

`--shots switch film-2` photographs only those, `--shots tiles` the tiles, and `--shots missing` what has no picture.

## Measuring

The figures of the page of the performance are measured, on Linux, by a small program that uses the library. Close what else is working, plug the computer in, and leave the window in sight:

```sh
cmake -G Ninja -S bench -B .build/bench -DCMAKE_CXX_COMPILER=clang++ && ninja -C .build/bench Bench
python3 bench/measure.py .build/bench/Bench        # Or only: list switches segments launch rest
```

## Publishing

The site is on Cloudflare Pages, at https://morphglass.pages.dev. `npx wrangler pages deploy --branch main` publishes `.build/Website`. The workflow does it on every push to `main` once the repository has two secrets: `CLOUDFLARE_ACCOUNT_ID`, and `CLOUDFLARE_API_TOKEN` with the permissions of *Edit Cloudflare Workers*, or only *Cloudflare Pages: Edit*.

[MIT](LICENSE). What is of others is in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). This project has no relation with Apple.
