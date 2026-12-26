// SPDX-License-Identifier: GPL-3.0-or-later
// Starts the trial (index.html). It downloads the program when the reader selects Start, unpacks it and gives it to Qt's loader.
"use strict";

(() => {
    const build = document.body.dataset.build;
    const wasmBytes = Number(document.body.dataset.wasmBytes);
    const front = document.getElementById("front");
    const screenElement = document.getElementById("screen");
    const start = document.getElementById("start");
    const status = document.getElementById("status");
    const inFrame = window.self !== window.top;
    // The shorter side of a phone's screen. On a phone the frame of the site is too small for the app, so Start opens this page on
    // its own.
    const PHONE_SIDE = 600;
    const shorterSide = Math.min(window.screen.width, window.screen.height);
    // Safari can give the size of the frame as the size of the screen, to hide the device. So a small screen is a phone only if it
    // is a touch screen.
    const hasTouch = window.matchMedia("(pointer: coarse)").matches || "ontouchstart" in window;
    const isPhone = hasTouch && shorterSide < PHONE_SIDE;

    // Qt draws the app with WebGL and stops the program when there is none.
    const canDraw = () => {
        const canvas = document.createElement("canvas");
        return Boolean(canvas.getContext("webgl2") ?? canvas.getContext("webgl"));
    };

    const addScript = (name) => new Promise((resolve, reject) => {
        const script = document.createElement("script");
        script.src = `${name}?v=${build}`;
        script.onload = resolve;
        script.onerror = () => reject(new Error(`${name} did not load`));
        document.head.append(script);
    });

    // The bytes of the packed program, with the progress in the status line.
    const download = async (name) => {
        const response = await fetch(`${name}?v=${build}`);
        if (!response.ok) {
            throw new Error(`${name}: ${response.status}`);
        }
        const parts = [];
        const reader = response.body.getReader();
        let received = 0;
        let shown = -1;
        for (;;) {
            const { done, value } = await reader.read();
            if (done) {
                return new Uint8Array(await new Blob(parts).arrayBuffer());
            }
            parts.push(value);
            received += value.length;
            const percent = Math.min(100, Math.floor((received / wasmBytes) * 100));
            if (percent !== shown) {
                shown = percent;
                status.textContent = `Download: ${percent}%`;
            }
        }
    };

    const compile = async (bytes) => {
        // A host that marks the file as compressed makes the browser unpack it, and then there is nothing left to do.
        const packed = bytes[0] === 0x1f && bytes[1] === 0x8b;
        let stream = new Blob([bytes]).stream();
        if (packed) {
            stream = stream.pipeThrough(new DecompressionStream("gzip"));
        }
        return WebAssembly.compileStreaming(new Response(stream, { headers: { "Content-Type": "application/wasm" } }));
    };

    let running = false;
    let failed = false;

    const showProblem = (problem, text) => {
        console.error(problem);
        failed = true;
        screenElement.hidden = true;
        front.hidden = false;
        start.hidden = false;
        start.textContent = "Try again";
        status.textContent = text ?? "The trial did not start. Use the current version of your browser, or try again.";
    };

    const run = async () => {
        if (failed) {
            // A program that stopped cannot start again in the same page.
            window.location.reload();
            return;
        }
        if (running) {
            return;
        }
        running = true;
        if (!canDraw()) {
            showProblem(new Error("no WebGL"),
                "The trial cannot draw its pictures, because WebGL is off in this browser. "
                + "Turn it on, or use a different browser.");
            return;
        }
        start.hidden = true;
        status.textContent = "Download: 0%";
        try {
            const [bytes] = await Promise.all([
                download("field-test.wasm.gz"), addScript("field-test.js"), addScript("qtloader.js")]);
            status.textContent = "Starting";
            const module = await compile(bytes);
            // The screen has a size before Qt reads it.
            screenElement.hidden = false;
            await qtLoad({
                qt: {
                    module: Promise.resolve(module),
                    entryFunction: window.ej_app_entry,
                    containerElements: [screenElement],
                    onLoaded: () => { front.hidden = true; },
                    onExit: (exit) => showProblem(new Error(exit.text ?? `exit code ${exit.code}`)),
                },
            });
            screenElement.querySelector("canvas")?.focus();
        } catch (problem) {
            showProblem(problem);
        }
    };

    if (inFrame && isPhone) {
        start.target = "_top";
    } else {
        start.addEventListener("click", (event) => {
            event.preventDefault();
            void run();
        });
    }
    if (!inFrame) {
        document.getElementById("bar").hidden = false;
        if (window.location.hash === "#start") {
            void run();
        }
    }
})();
