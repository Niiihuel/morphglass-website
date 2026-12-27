// Created by niihuel on 2026/12/26.
// Copyright (c) 2026 niihuel. All rights reserved.
//
// Photographs pages of the built website with a headless Chromium.
//
//     node capture.mjs shots.json [jobs]
//
// shots.json is a list of {url, out, width, height, scale, wait, draws, dark, still, mobile, full, input, script}. `wait` is what
// passes after the page says that Morphglass drew, or after it loaded; then `input`, a list of clicks as [x, y] and of texts to
// type, and `script` run in the page before the picture.
import {spawn} from "node:child_process";
import {mkdtempSync, readFileSync, rmSync, writeFileSync, mkdirSync} from "node:fs";
import {dirname, join} from "node:path";
import {tmpdir} from "node:os";

const shots = JSON.parse(readFileSync(process.argv[2], "utf8"));
const jobs = Number(process.argv[3] || 4);
const profile = mkdtempSync(join(tmpdir(), "uikit-capture-"));
const browser = spawn(process.env.CHROMIUM || "chromium", [
    "--headless=new", "--remote-debugging-port=0", `--user-data-dir=${profile}`, "--hide-scrollbars",
    "--no-first-run", "--disable-renderer-backgrounding", "--disable-backgrounding-occluded-windows",
    "--disable-background-timer-throttling",
    // A mouse, which a headless browser says it doesn't have.
    "--blink-settings=primaryHoverType=2,availableHoverTypes=2,primaryPointerType=4,availablePointerTypes=4", "--enable-gpu", "--ignore-gpu-blocklist", "--use-angle=" + (process.env.ANGLE || "gl"),
    // Without a window, Chromium 158 loses the GPU process when WebGL takes a frame that the GPU decoded.
    "--disable-accelerated-video-decode", "about:blank",
], {stdio: ["ignore", "ignore", "pipe"]});
const address = await new Promise((resolve, reject) => {
    let text = "";
    browser.stderr.on("data", chunk => {
        text += chunk;
        const match = text.match(/listening on (ws:\S+)/);
        if (match) resolve(match[1]);
    });
    browser.on("exit", () => reject(new Error("Chromium did not start:\n" + text)));
});
const socket = new WebSocket(address);
await new Promise(resolve => socket.addEventListener("open", resolve));
let last = 0;
const pending = new Map(), listeners = new Set();
socket.addEventListener("message", ({data}) => {
    const message = JSON.parse(data);
    if (message.id) {
        const {resolve, reject} = pending.get(message.id);
        pending.delete(message.id);
        message.error ? reject(new Error(message.error.message)) : resolve(message.result);
    } else {
        listeners.forEach(listener => listener(message));
    }
});
const send = (method, params = {}, sessionId) => new Promise((resolve, reject) => {
    pending.set(++last, {resolve, reject});
    socket.send(JSON.stringify({id: last, method, params, sessionId}));
});
const sleep = milliseconds => new Promise(resolve => setTimeout(resolve, milliseconds));

let failures = 0;
async function take(shot) {
    const {targetId} = await send("Target.createTarget", {url: "about:blank", newWindow: true});
    const {sessionId} = await send("Target.attachToTarget", {targetId, flatten: true});
    const call = (method, params) => send(method, params, sessionId);
    const problems = [];
    let drew, loaded, drawn = false;
    const ready = new Promise(resolve => drew = resolve), load = new Promise(resolve => loaded = resolve);
    const listener = message => {
        if (message.sessionId !== sessionId) return;
        if (message.method === "Page.loadEventFired") loaded();
        if (message.method === "Runtime.consoleAPICalled") {
            const text = message.params.args.map(argument => argument.value ?? argument.description).join(" ");
            if (text.startsWith("Morphglass Gallery:")) drew(drawn = true);
            if (message.params.type === "error") problems.push(text);
        }
        if (message.method === "Runtime.exceptionThrown") {
            problems.push(message.params.exceptionDetails.exception?.description || message.params.exceptionDetails.text);
        }
    };
    listeners.add(listener);
    try {
        await call("Page.enable");
        await call("Runtime.enable");
        // Without the focus a page gets no animation frames, and pages here are taken several at a time.
        await call("Emulation.setFocusEmulationEnabled", {enabled: true});
        await call("Emulation.setDeviceMetricsOverride",
            {width: shot.width, height: shot.height, deviceScaleFactor: shot.scale || 1, mobile: Boolean(shot.mobile)});
        // A phone: its finger does not hover.
        if (shot.mobile) await call("Emulation.setTouchEmulationEnabled", {enabled: true});
        await call("Emulation.setEmulatedMedia", {features: [
            {name: "prefers-color-scheme", value: shot.dark ? "dark" : "light"},
            {name: "prefers-reduced-motion", value: shot.still ? "reduce" : "no-preference"}]});
        const response = await fetch(shot.url);
        if (!response.ok) throw new Error(`${shot.url} answered ${response.status}`);
        await call("Page.navigate", {url: shot.url});
        await load;
        if (shot.draws) await Promise.race([ready, sleep(20000).then(() => drawn || problems.push("Morphglass did not draw"))]);
        await sleep(shot.wait ?? 600);
        for (const step of shot.input ?? []) {
            if (typeof step === "string") {
                await call("Input.insertText", {text: step});
            } else {
                for (const type of ["mouseMoved", "mousePressed", "mouseReleased"]) {
                    await call("Input.dispatchMouseEvent", {type, x: step[0], y: step[1], button: "left", clickCount: 1});
                    await sleep(60);
                }
            }
            await sleep(700);
        }
        if (shot.script) {
            const result = await call("Runtime.evaluate", {expression: shot.script, awaitPromise: true, returnByValue: true});
            if (result.exceptionDetails) problems.push(result.exceptionDetails.exception?.description);
            if (result.result.value !== undefined) console.log(shot.out || shot.url, result.result.value);
        }
        if (shot.out) {
            const {data} = await call("Page.captureScreenshot",
                {format: "png", captureBeyondViewport: Boolean(shot.full), ...(shot.full ? {clip: await fullPage(call)} : {})});
            mkdirSync(dirname(shot.out), {recursive: true});
            writeFileSync(shot.out, Buffer.from(data, "base64"));
        }
    } catch (error) {
        problems.push(error.message);
    }
    listeners.delete(listener);
    await send("Target.closeTarget", {targetId});
    if (problems.length) {
        failures += 1;
        console.error(`${shot.out || shot.url}: ${problems.join("; ").slice(0, 600)}`);
    }
}
async function fullPage(call) {
    const {cssContentSize} = await call("Page.getLayoutMetrics");
    return {...cssContentSize, scale: 1};
}
const queue = [...shots];
await Promise.all(Array.from({length: jobs}, async () => {
    while (queue.length) await take(queue.shift());
}));
socket.close();
browser.kill();
await new Promise(resolve => browser.on("exit", resolve));
rmSync(profile, {recursive: true, force: true, maxRetries: 5});
process.exit(failures ? 1 : 0);
