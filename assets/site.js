// Created by niihuel on 2026/12/26.
// Copyright (c) 2026 niihuel. All rights reserved.
"use strict";

const root = document.documentElement;
const base = new URL(root.dataset.root, location.href);
const still = matchMedia("(prefers-reduced-motion: reduce)");
const system = matchMedia("(prefers-color-scheme: dark)");
const appearance = () => root.dataset.theme || "light";

// Appearance. The scenes in the page follow it (Platform/Web/include/MorphglassCanvasHost.h).

function dressScenes() {
    for (const frame of document.querySelectorAll(".stage iframe")) {
        frame.contentWindow.morphglassAppearance = frame.parentElement.dataset.appearance || appearance();
        // One that rests looks at it once something wakes it.
        frame.contentWindow.dispatchEvent(new Event("resize"));
    }
}

let look = "light";
try {
    look = localStorage.getItem("theme") || look;
} catch (_) {
    // It is light.
}
function dress() {
    const dark = look === "dark" || (look === "auto" && system.matches);
    dark ? root.dataset.theme = "dark" : delete root.dataset.theme;
    // The bar's has two sides, and tells which one shows. The footer's has the choice.
    for (const input of document.querySelectorAll(".appearance input")) {
        input.checked = input.value === (input.name === "side" ? appearance() : look);
    }
    dressScenes();
}
for (const looks of document.querySelectorAll(".appearance")) {
    looks.hidden = false;
    looks.addEventListener("change", event => {
        look = event.target.value;
        try {
            localStorage.setItem("theme", look);
        } catch (_) {
            // It lasts for this page.
        }
        dress();
    });
}
dress();
system.addEventListener("change", dress);

// The bar. A pointer unfolds its menus by being over a link, and the keyboard with the button beside it.

const bar = document.querySelector(".bar"), narrow = matchMedia("(max-width: 860px)");
let folding;
function unfold(item) {
    clearTimeout(folding);
    for (const each of bar.querySelectorAll("li.open")) {
        if (each !== item) each.classList.remove("open");
    }
    item?.classList.add("open");
    bar.classList.toggle("unfolded", Boolean(item));
    bar.style.setProperty("--fly", `${item?.querySelector(".fly").offsetHeight ?? 0}px`);
    bar.querySelectorAll(".unfold").forEach(button => button.setAttribute("aria-expanded", button.parentElement === item));
    more.setAttribute("aria-expanded", false);
}
for (const item of bar.querySelectorAll("nav > ul > li")) {
    item.addEventListener("pointerenter", event => {
        if (event.pointerType !== "mouse" || narrow.matches) return;
        clearTimeout(folding);
        folding = setTimeout(() => unfold(item.querySelector(".fly") && item), bar.matches(".unfolded") ? 40 : 120);
    });
    item.querySelector(".unfold")?.addEventListener("click", () => unfold(item.matches(".open") ? null : item));
}
bar.addEventListener("pointerleave", () => {
    if (narrow.matches) return;
    clearTimeout(folding);
    folding = setTimeout(unfold, 160, null);
});
bar.addEventListener("focusout", event => {
    if (event.relatedTarget && !bar.contains(event.relatedTarget)) unfold(null);
});
const more = bar.querySelector(".more");
more.addEventListener("click", () => {
    const open = !bar.matches(".unfolded");
    unfold(null);
    bar.classList.toggle("unfolded", open);
    bar.style.setProperty("--fly", open ? "100vh" : "0px");
    more.setAttribute("aria-expanded", open);
});
document.querySelector(".curtain").addEventListener("click", () => unfold(null));
addEventListener("keydown", event => event.key === "Escape" && unfold(null));
narrow.addEventListener("change", () => unfold(null));

// Scenes: a stage shows a picture of what it is about to run, and runs it when it comes on screen.

function run(stage) {
    if (stage.querySelector("iframe") || navigator.connection?.saveData) {
        return;
    }
    const frame = document.createElement("iframe");
    frame.title = stage.dataset.title;
    frame.src = `${stage.dataset.src}&appearance=${stage.dataset.appearance || appearance()}`;
    stage.append(frame);
}

function stop(stage) {
    stage.classList.remove("live");
    stage.querySelector("iframe")?.remove();
}

addEventListener("message", event => {
    if (event.origin !== location.origin || !event.data?.morphglass) {
        return;
    }
    const frame = [...document.querySelectorAll(".stage iframe")].find(each => each.contentWindow === event.source);
    if (!frame) {
        return;
    }
    const stage = frame.parentElement;
    if (event.data.morphglass === "failed") {
        // The picture stays.
        stop(stage);
        if (stage.closest(".film")) cut();
        const caption = stage.parentElement.querySelector("figcaption span");
        if (caption) {
            caption.textContent = "A picture: this browser has neither WebGPU nor WebGL 2.";
        }
        return;
    }
    stage.classList.add("live");
    dressScenes();
    if (stage === plot) {
        frame.tabIndex = -1;
        draw();
    }
    if (stage.closest(".film")) {
        frame.tabIndex = -1;
        dispatchEvent(new Event("scroll"));
    }
});

const seen = new IntersectionObserver(entries => {
    for (const entry of entries) {
        if (entry.isIntersecting) {
            seen.unobserve(entry.target);
            run(entry.target);
        }
    }
}, {rootMargin: "120px"});

// A finger on a scene plays with it, and can't scroll the page. There it runs when asked, and one at a time.
const touch = matchMedia("(hover: none)").matches;
function offer(stage) {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "action start";
    button.textContent = "Try it";
    button.addEventListener("click", () => {
        document.querySelectorAll(".stage:not(.film .stage)").forEach(other => {
            if (other.querySelector("iframe")) {
                stop(other);
                offer(other);
            }
        });
        button.remove();
        run(stage);
    });
    stage.append(button);
}

addEventListener("load", () => {
    for (const stage of document.querySelectorAll(".stage:not(.film .stage)")) {
        touch ? offer(stage) : seen.observe(stage);
    }
});

// The landing's film: the scroll plays it, and the library draws it (app/Film).

const film = document.querySelector(".film");
const between = (from, to, value) => {
    const part = Math.max(0, Math.min(1, (value - from) / (to - from)));
    return part * part * (3 - 2 * part);
};

function roll() {
    const shots = [...film.querySelectorAll(".act, .wall")];
    let at = 0;
    shots.forEach((shot, index) => {
        const {top, height} = shot.getBoundingClientRect(), passed = -top / height;
        shot.style.setProperty("--at", Math.max(-1, Math.min(1, passed)).toFixed(4));
        if (passed >= 0) at = Math.min(shots.length - 1, index + Math.min(1, passed));
    });
    // The name of the device that the last act shows (tour, in app/Film/FilmView.cpp).
    const tour = film.querySelector(".tour"), names = [...tour.querySelectorAll(".names span")];
    const now = names.findLastIndex(name => at - shots.indexOf(tour) >= name.dataset.from);
    names.forEach((name, index) => name.className = index === Math.max(0, now) ? "on" : index < now ? "gone" : "");
    const frame = film.querySelector("iframe");
    if (frame) frame.contentWindow.morphglassFilm = at;
    pullBack(shots.at(-1));
    const past = scrollY - (roll.last ?? 0);
    if (past) bar.classList.toggle("away", past > 0 && scrollY > 80 && film.getBoundingClientRect().bottom > innerHeight / 2);
    roll.last = scrollY;
}

// The camera goes back from the last shot, which turns out to be one of the tiles of the wall.
function pullBack(wall) {
    const stage = film.querySelector(".stage"), tiles = film.querySelector(".tiles"), tile = tiles.querySelector(".last-shot");
    const {top, height} = wall.getBoundingClientRect();
    const back = between(0, .72, -top / (height - innerHeight));
    const width = stage.clientWidth, tall = stage.clientHeight;
    // With this the tile takes the whole window.
    const near = Math.min(width / tile.offsetWidth, tall / tile.offsetHeight);
    const scale = near ** (1 - back), far = (near - scale) / (near - 1);
    const x = tile.offsetLeft + tile.offsetWidth / 2 - tiles.offsetWidth / 2;
    const y = tile.offsetTop + tile.offsetHeight / 2 - tiles.offsetHeight / 2;
    tiles.style.transform = `translate(${x * (far - scale)}px, ${y * (far - scale)}px) scale(${scale})`;
    stage.style.transform = back ? `translate(${x * far}px, ${y * far}px) scale(${scale / near})` : "";
    // There, the picture of the tile takes over, and it is one more of the wall.
    stage.style.opacity = 1 - between(.94, 1, back);
    const cropped = between(0, .3, back);
    stage.style.clipPath = back ? `inset(${(tall - tile.offsetHeight * near) / 2 * cropped}px ${
        (width - tile.offsetWidth * near) / 2 * cropped}px round ${14 * near * cropped}px)` : "";
}

// Without a scene to play, its shots are pictures.
function cut() {
    film.classList.remove("rolling");
    bar.classList.remove("away");
    film.querySelector(".tiles").style.transform = "";
    removeEventListener("scroll", roll);
    removeEventListener("resize", roll);
}

if (film && !still.matches && !navigator.connection?.saveData) {
    film.classList.add("rolling");
    run(film.querySelector(".stage"));
    addEventListener("scroll", roll, {passive: true});
    addEventListener("resize", roll);
    roll();
}

// Documentation

document.addEventListener("click", async event => {
    const button = event.target.closest(".copy");
    if (!button) {
        return;
    }
    await navigator.clipboard.writeText(button.parentElement.querySelector("code").textContent);
    button.classList.add("done");
    button.setAttribute("aria-label", "Copied");
    setTimeout(() => {
        button.classList.remove("done");
        button.setAttribute("aria-label", "Copy");
    }, 1600);
});

const sidebar = document.querySelector(".sidebar"), menu = document.querySelector(".menu");
if (sidebar) {
    const chosen = sidebar.querySelector("[aria-current]");
    if (chosen) {
        const list = sidebar.firstElementChild;
        list.scrollTop = chosen.offsetTop - list.clientHeight / 2;
    }
    const filter = sidebar.querySelector(".filter");
    if (filter) {
        const field = filter.querySelector("input"), groups = [...sidebar.querySelectorAll("details")];
        let opened, last = "";
        filter.hidden = false;
        field.addEventListener("input", () => {
            const text = field.value.trim().toLowerCase();
            if (!last) opened = groups.map(group => group.open);
            last = text;
            groups.forEach((group, index) => {
                const items = [...group.querySelectorAll("li")];
                items.forEach(item => item.hidden = !item.textContent.toLowerCase().includes(text));
                group.hidden = items.every(item => item.hidden);
                group.open = text ? true : opened[index];
            });
        });
        field.addEventListener("keydown", event => {
            const first = event.key === "Enter" && field.value.trim() && sidebar.querySelector("li:not([hidden]) a");
            if (first) first.click();
        });
    }
    const show = open => {
        sidebar.classList.toggle("open", open);
        menu.setAttribute("aria-expanded", open);
    };
    menu.addEventListener("click", () => show(!sidebar.classList.contains("open")));
    addEventListener("keydown", event => event.key === "Escape" && show(false));
    document.getElementById("main").addEventListener("pointerdown", () => show(false));
}

const contents = [...document.querySelectorAll(".toc a")];
if (contents.length) {
    const headings = contents.map(link => document.getElementById(link.hash.slice(1)));
    const mark = () => {
        const past = headings.findLastIndex(heading => heading.getBoundingClientRect().top < 140);
        contents.forEach((link, index) => link.classList.toggle("here", index === Math.max(0, past)));
    };
    addEventListener("scroll", mark, {passive: true});
    mark();
}

// Search

const palette = document.querySelector(".palette"), field = palette.querySelector("input"), results = palette.querySelector(".results");
let pages, selected = 0;

async function openPalette() {
    palette.showModal();
    field.select();
    pages ??= await fetch(new URL("assets/search.json", base)).then(response => response.json());
    find();
}

// How well a page answers: its title first, then its types and headings, then its summary.
function score(page, word) {
    const title = page.title.toLowerCase();
    if (title.startsWith(word)) return title === word ? 100 : 60;
    if (title.includes(word)) return 40;
    if (page.types.some(type => type.toLowerCase().includes(word))) return 30;
    if (page.headings.some(heading => heading.toLowerCase().includes(word))) return 15;
    return page.summary.toLowerCase().includes(word) || page.group.toLowerCase().includes(word) ? 8 : 0;
}

function find() {
    const words = field.value.trim().toLowerCase().split(/\s+/).filter(Boolean);
    const found = pages
        .map(page => {
            const scores = words.map(word => score(page, word));
            return {page, score: scores.includes(0) ? 0 : scores.reduce((sum, each) => sum + each, 1)};
        })
        .filter(each => each.score)
        .sort((a, b) => b.score - a.score)
        .slice(0, 12);
    results.replaceChildren(...found.map(({page}) => {
        const link = document.createElement("a");
        link.href = new URL(page.url, base);
        link.setAttribute("role", "option");
        link.tabIndex = -1;
        for (const [name, text] of [["span", page.title], ["span", page.group], ["small", page.summary]]) {
            link.appendChild(document.createElement(name)).textContent = text;
        }
        return link;
    }));
    if (!found.length) {
        const nothing = results.appendChild(document.createElement("p"));
        nothing.textContent = `Nothing matches “${field.value.trim()}”. Try the name of a component or of a class.`;
    }
    select(0);
}

function select(index) {
    const links = results.querySelectorAll("a");
    selected = Math.max(0, Math.min(links.length - 1, index));
    links.forEach((link, each) => link.setAttribute("aria-selected", each === selected));
    links[selected]?.scrollIntoView({block: "nearest"});
}

document.querySelector(".find").addEventListener("click", openPalette);
field.addEventListener("input", () => pages && find());
palette.addEventListener("click", event => event.target === palette && palette.close());
palette.addEventListener("keydown", event => {
    if (event.key === "ArrowDown" || event.key === "ArrowUp") {
        event.preventDefault();
        select(selected + (event.key === "ArrowDown" ? 1 : -1));
    } else if (event.key === "Enter") {
        event.preventDefault();
        results.querySelectorAll("a")[selected]?.click();
    }
});
addEventListener("keydown", event => {
    const typing = /^(input|textarea|select)$/i.test(event.target.tagName);
    if ((event.key === "/" && !typing) || (event.key.toLowerCase() === "k" && (event.metaKey || event.ctrlKey))) {
        event.preventDefault();
        openPalette();
    }
});

// The bars of the performance grow once they are seen.

const grown = new IntersectionObserver(entries => {
    for (const {target, isIntersecting} of entries) {
        if (isIntersecting) {
            target.closest(".panel").classList.remove("waiting");
            grown.unobserve(target);
        }
    }
}, {threshold: .3});
const cards = [...document.querySelectorAll(".panel .charts")];
for (const card of cards) {
    card.parentElement.classList.add("waiting");
    grown.observe(card);
}

// The library draws its own figures where there is a pointer: one scene (app/Performance) that goes to the panel in the middle of
// the window. The page's drawing stays under it, for who reads it aloud and for where there is no scene.

const plot = document.createElement("div");
let plotted = null;
function place(drawing) {
    const {left, top, width, height} = drawing.getBoundingClientRect();
    const around = plot.parentElement.getBoundingClientRect();
    Object.assign(plot.style, {left: `${left - around.left}px`, top: `${top - around.top}px`, width: `${width}px`, height: `${height}px`});
}

function draw() {
    const middle = innerHeight / 2;
    const away = card => {
        const {top, bottom} = card.getBoundingClientRect();
        return Math.max(top - middle, middle - bottom, 0);
    };
    const card = cards.reduce((nearest, each) => away(each) < away(nearest) ? each : nearest);
    const drawing = [...card.querySelectorAll(".drawing")].find(each => each.offsetParent);
    // None while the tables show.
    if (!drawing) return;
    place(drawing);
    const frame = plot.querySelector("iframe");
    if (!plot.matches(".live") || !frame) return;
    const metric = Number(drawing.parentElement.dataset.view);
    if (plotted?.card === card && plotted.metric === metric) return;
    const moves = plotted?.card !== card;
    plotted?.card.classList.toggle("drawn", !moves);
    plotted = {card, metric};
    frame.contentWindow.Module._performance_show(cards.indexOf(card), metric);
    if (!moves) return;
    // It shows once it has the figures of this panel.
    plot.classList.remove("there");
    clearTimeout(draw.later);
    draw.later = setTimeout(() => {
        plot.classList.add("there");
        card.classList.add("drawn");
    }, 160);
}

if (cards.length && matchMedia("(hover: hover) and (pointer: fine)").matches && !navigator.connection?.saveData) {
    plot.className = "stage plot";
    plot.dataset.src = "/gallery/?backend=webgl&scene=performance";
    plot.dataset.title = "The same figures, drawn by Morphglass";
    plot.setAttribute("aria-hidden", "true");
    addEventListener("load", () => {
        document.querySelector(".performance").append(plot);
        draw();
        run(plot);
        addEventListener("scroll", draw, {passive: true});
        addEventListener("resize", draw);
        document.querySelector(".performance").addEventListener("change", draw);
    });
}
