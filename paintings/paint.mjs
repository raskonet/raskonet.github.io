// Paints the garden and the ground once per width of screen, so that a visitor only has to load a picture.
// The words decide where things in the ground may lie, so a browser lays out the page first. `make paintings` runs this.
import { spawn } from "node:child_process";
import { createServer } from "node:http";
import { readFileSync, writeFileSync } from "node:fs";
import { extname, join } from "node:path";

const root = join(import.meta.dirname, "..");
const kSeason = 5;
const gardens = { 430: [430, 720, 2], 900: [900, 800, 1.5], 1440: [1440, 640, 1.5], 2560: [2560, 800, 1.25] };
const soils = { 380: 800, 430: 932, 560: 900, 800: 1000, 1040: 760, 1200: 760, 1366: 700, 1500: 800, 1920: 960, 2560: 1300 }; // width: height

const types = { ".html": "text/html", ".css": "text/css", ".wasm": "application/wasm", ".woff2": "font/woff2" };
const server = createServer((request, response) => {
  try {
    const path = join(root, request.url === "/" ? "index.html" : new URL(request.url, home).pathname);
    const body = readFileSync(path);
    response.writeHead(200, { "content-type": types[extname(path)] ?? "application/octet-stream" }).end(body);
  } catch {
    response.writeHead(404).end();
  }
}).listen(0, "127.0.0.1");
await new Promise((done) => server.on("listening", done));
const home = `http://127.0.0.1:${server.address().port}/`;

const chrome = spawn(process.env.CHROME ?? "google-chrome", ["--headless=new", "--remote-debugging-port=0", `--user-data-dir=${join(root, "build/chrome")}`, "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
const port = await new Promise((done, fail) => {
  let said = "";
  chrome.on("error", fail);
  chrome.stderr.on("data", (some) => {
    const found = (said += some).match(/ws:\/\/[^:]+:(\d+)/);
    if (found) done(found[1]);
  });
});

// Runs in the page. `job` is [width, height, unit] for a garden; for the ground it is empty.
async function work(season, job) {
  const page = (await WebAssembly.instantiateStreaming(fetch("page.wasm"))).instance.exports;
  let width, height, start, plan;
  if (job) {
    const unit = job[2];
    [width, height] = [job[0] * unit, job[1] * unit];
    start = page.meadow_start(width, height, unit, season);
    page.meadow_paint();
  } else {
    await document.fonts.ready;
    const box = document.querySelector("#soil").getBoundingClientRect();
    const unit = Math.min(1.8, 2000 / box.width, Math.sqrt(5.5e6 / (box.width * box.height)));
    [width, height] = [Math.round(box.width * unit), Math.round(box.height * unit)];
    const words = document.createRange();
    const quiet = [...document.querySelectorAll("main :is(h2, h3, p, li, .more)")].map((part) => {
      words.selectNodeContents(part);
      const { left, top, right, bottom } = words.getBoundingClientRect();
      return [left - box.left, top - box.top, right - box.left, bottom - box.top].map((v) => Math.round(v * unit));
    });
    plan = { width, height, unit, surface: 80 * unit, season, quiet }; // 80: as in #soil, site.css
    for (const words of quiet) page.soil_quiet(...words);
    start = page.soil_start(width, height, unit, plan.surface, season);
    page.soil_paint();
  }
  const canvas = new OffscreenCanvas(width, height);
  const pixels = new Uint8ClampedArray(page.memory.buffer, start, width * height * 4);
  canvas.getContext("2d").putImageData(new ImageData(pixels, width, height), 0, 0);
  const blob = await canvas.convertToBlob({ type: "image/webp", quality: 0.9 });
  const url = await new Promise((done) => {
    const reader = new FileReader();
    reader.onload = () => done(reader.result);
    reader.readAsDataURL(blob);
  });
  return { plan, picture: url.slice(url.indexOf(",") + 1) };
}

async function paint(name, width, height, job) {
  const tab = await (await fetch(`http://127.0.0.1:${port}/json/new?about:blank`, { method: "PUT" })).json();
  const socket = new WebSocket(tab.webSocketDebuggerUrl);
  await new Promise((done) => (socket.onopen = done));
  let count = 0;
  const waiting = new Map();
  let loaded;
  const load = new Promise((done) => (loaded = done));
  socket.onmessage = ({ data }) => {
    const { id, result, error, method } = JSON.parse(data);
    if (method === "Page.loadEventFired") loaded();
    if (id) waiting.get(id)(error ? { error } : result);
  };
  const ask = (method, params = {}) =>
    new Promise((done) => {
      waiting.set(++count, done);
      socket.send(JSON.stringify({ id: count, method, params }));
    });
  await ask("Page.enable");
  await ask("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: 1, mobile: false });
  await ask("Page.navigate", { url: home });
  await load;
  const { result, exceptionDetails, error } = await ask("Runtime.evaluate", { expression: `(${work})(${kSeason}, ${JSON.stringify(job)})`, awaitPromise: true, returnByValue: true });
  if (exceptionDetails || error) throw new Error(`${name}: ${JSON.stringify(exceptionDetails ?? error)}`);
  const picture = Buffer.from(result.value.picture, "base64");
  writeFileSync(join(root, "paintings", `${name}.webp`), picture);
  console.log(name, Math.round(picture.length / 1024), "KB");
  ask("Page.close"); // the last tab takes its answer with it
  return result.value.plan;
}

try {
  const plans = {};
  const jobs = [
    ...Object.entries(soils).map(([width, height]) => async () => (plans[width] = await paint(`soil-${width}`, +width, height))),
    ...Object.entries(gardens).map(([width, job]) => () => paint(`garden-${width}`, 800, 600, job)),
  ];
  await Promise.all([0, 1, 2].map(async () => { while (jobs.length) await jobs.shift()(); }));
  writeFileSync(join(root, "paintings", "soils.json"), JSON.stringify(plans));
} finally {
  chrome.kill();
}
process.exit(); // the server would wait for more
