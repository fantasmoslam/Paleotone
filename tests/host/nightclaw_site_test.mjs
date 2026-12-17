// SPDX-License-Identifier: GPL-3.0-only
// Check a site made by tools/make_nightclaw_site.py, reporting every problem in one pass:
//  - files: the package matches the installer's metadata and parses as an FM-1 update; SHA256SUMS; the source archive
//    holds the build's commit; every local link, image, script and style in every page resolves, and every #anchor
//    exists; the guide's knob tables and instrument lists were filled; the recordings are MP3s
//  - browser (where Playwright is installed; headless Chromium over HTTP, no FM-1 attached): the installer reaches
//    "Ready to install"; the landing page, the guide and the player load without errors and fit phone, tablet and
//    desktop widths; the player switches on, makes sound, and records an MP3 and a FLAC
//   node tests/host/nightclaw_site_test.mjs SITE_DIR
import fs from "node:fs";
import path from "node:path";
import http from "node:http";
import zlib from "node:zlib";
import crypto from "node:crypto";
import { productOf, logicalImage } from "../../web/fm1pkg.js";

const site = process.argv[2];
if (!site) { console.error("usage: node tests/host/nightclaw_site_test.mjs SITE_DIR"); process.exit(2); }
const root = path.resolve(site);
const problems = [];                      // every problem in one pass, not one per run
const check = (ok, msg) => { if (!ok) problems.push(msg); };
const read = (f) => fs.readFileSync(path.join(root, f), "utf8");
const exists = (f) => fs.existsSync(path.join(root, f));

// ------------------------------------------------------------------ the installer and what it installs
const install = read("install/index.html");
check(!install.includes("/*LIB*/") && !install.includes("/*META*/"), "install/index.html: a marker was not replaced");
check(!/^\s*(import|export)\s/m.test(install.split('<script type="module">')[1] || ""), "install/index.html: module import/export left inline");
const m = install.match(/const meta = (\{.*?\});/);
check(m, "install/index.html: no inlined metadata");
const meta = m ? JSON.parse(m[1]) : {};
const fromInstall = (p) => path.posix.join("install", p);          // the metadata's paths are relative to install/

if (meta.pkg) {
  const pkgPath = fromInstall(meta.pkg);
  if (!exists(pkgPath)) problems.push(`${pkgPath}: missing`);
  else {
    const pkg = new Uint8Array(fs.readFileSync(path.join(root, pkgPath)));
    const sha = crypto.createHash("sha256").update(pkg).digest("hex");
    check(sha === meta.sha256, `${pkgPath}: SHA-256 ${sha}, the installer says ${meta.sha256}`);
    check(productOf(pkg) === "FM-1_942" && meta.product === "FM-1_942", `${pkgPath}: identity ${productOf(pkg)} / ${meta.product}`);
    try { check(logicalImage(pkg).length > 0, `${pkgPath}: empty update image`); }
    catch (e) { problems.push(`${pkgPath}: does not parse as an update: ${e.message}`); }
    const sums = read("firmware/SHA256SUMS");
    check(sums === `${sha}  ${path.basename(meta.pkg)}\n`, "firmware/SHA256SUMS does not match the package");
  }
}
for (const k of ["pkg", "source"]) check(meta[k] && exists(fromInstall(meta[k])), `installer metadata ${k}: ${meta[k]} is missing`);

// the source archive: a gzip'd tar whose top folder is nightclaw-SHORT/ and which holds LICENSE and the firmware source;
// git archive puts the full commit id in the tar's pax header
if (meta.source && exists(fromInstall(meta.source))) {
  const tar = zlib.gunzipSync(fs.readFileSync(path.join(root, fromInstall(meta.source))));
  const names = [];
  for (let off = 0; off + 512 <= tar.length;) {
    const name = tar.subarray(off, off + 100).toString().replace(/\0.*$/s, "");
    if (!name) break;
    const size = parseInt(tar.subarray(off + 124, off + 136).toString().trim() || "0", 8);
    if (name === "pax_global_header") check(tar.subarray(off + 512, off + 512 + size).toString().includes(meta.commit),
      `${meta.source}: not an archive of ${meta.commit}`);
    names.push(name);
    off += 512 + Math.ceil(size / 512) * 512;
  }
  for (const f of ["LICENSE", "LICENSING.md", "build.sh", "firmware/"]) check(names.includes(`nightclaw-${meta.version}/${f}`), `${meta.source}: no ${f}`);
}

// ------------------------------------------------------------------ every page: links, anchors, placeholders
const pages = ["index.html", "guide/index.html", "play/index.html", "install/index.html"];
const styles = ["site.css", "play/panel.css"];
let links = 0;
const ids = (text) => new Set([...text.matchAll(/\bid="([^"]+)"/g)].map((x) => x[1]));
for (const f of [...pages, ...styles]) {
  if (!exists(f)) { problems.push(`${f}: missing`); continue; }
  const text = read(f), dir = path.posix.dirname(f);
  const refs = f.endsWith(".css") ? [...text.matchAll(/url\("([^"]+)"\)/g)].map((r) => r[1])
    : [...text.matchAll(/(?:href|src)="([^"]*)"/g), ...text.matchAll(/url\("([^"]+)"\)/g)].map((r) => r[1]);
  for (const r of refs) {
    if (/^(https?:|mailto:|data:|blob:)/.test(r)) continue;
    if (r === "#") continue;                               // (filled in by the page's script: checked in the browser)
    const [rest, frag] = r.split("#");
    const target = rest.split("?")[0];
    links++;
    if (!target) { if (frag !== undefined) check(ids(text).has(frag), `${f}: #${frag} is not on the page`); continue; }   // (?query: this page)
    let file = path.posix.normalize(path.posix.join(dir, target));
    if (file.startsWith("..")) { problems.push(`${f}: ${r} leaves the site`); continue; }
    if (target.endsWith("/") || file === ".") file = path.posix.join(file, "index.html");
    if (!exists(file)) { problems.push(`${f}: ${r} is missing (${file})`); continue; }
    if (frag && file.endsWith(".html")) check(ids(read(file)).has(frag), `${f}: ${r}: no #${frag} there`);
  }
  if (f.endsWith(".html")) {
    for (const left of new Set(text.match(/@VERSION@|@VOICES:[^@]*@|<!--knobs:[^>]*-->/g) || []))
      problems.push(`${f}: ${left} not filled`);
    check(text.includes(meta.version || "(no version)"), `${f}: does not name the version ${meta.version}`);
  }
}

// the guide: the knob tables and instrument lists are the firmware's; every image is sized
const guide = read("guide/index.html");
const tables = (guide.match(/<table class="knobs">/g) || []).length;
check(tables === 27, `guide: ${tables} knob tables, expected 27`);
for (const row of guide.matchAll(/<tr><td class="k(\d) nm">KNOB (\d)<\/td><td class="k\d">([^<]*)<\/td><td>([^<]*)<\/td><\/tr>/g))
  check(row[1] === row[2] && row[3] && row[4], `guide: knob row "${row[0]}"`);
for (const name of ["Organ", "Wind", "Tundra"]) check(guide.includes(name), `guide: instrument ${name} is not listed`);
for (const img of guide.matchAll(/<img\b[^>]*>/g))
  check(/\bwidth="\d+"/.test(img[0]) && /\bheight="\d+"/.test(img[0]) && /\balt="/.test(img[0]), `guide: image without size or alt: ${img[0]}`);

// the recordings: MP3 with an ID3 tag, about a minute at 160 kbit/s
const audio = fs.existsSync(path.join(root, "audio")) ? fs.readdirSync(path.join(root, "audio")) : [];
check(audio.length === 7, `audio/: ${audio.length} recordings, expected 7`);
for (const a of audio) {
  const b = fs.readFileSync(path.join(root, "audio", a));
  check(a.endsWith(".mp3") && b.subarray(0, 3).toString() === "ID3" && b.length > 1_000_000 && b.length < 1_400_000,
    `audio/${a}: not a one-minute MP3 (${b.length} bytes)`);
}

// ------------------------------------------------------------------ in a browser
let browser = "skipped (Playwright not installed)";
let playwright = null;
try { playwright = await import("playwright"); }
catch {                                    // a global install: CommonJS require honours NODE_PATH, import does not
  try { playwright = (await import("node:module")).createRequire(import.meta.url)("playwright"); } catch { /* optional */ }
}
if (playwright) {
  const types = { ".html": "text/html", ".js": "text/javascript", ".mjs": "text/javascript", ".css": "text/css",
    ".wasm": "application/wasm", ".png": "image/png", ".jpg": "image/jpeg", ".mp3": "audio/mpeg", ".ttf": "font/ttf",
    ".txt": "text/plain", ".md": "text/markdown", ".json": "application/json" };
  const server = http.createServer((req, res) => {
    let f = path.join(root, decodeURIComponent(new URL(req.url, "http://x").pathname));
    if (f.endsWith(path.sep) || (fs.existsSync(f) && fs.statSync(f).isDirectory())) f = path.join(f, "index.html");
    if (!f.startsWith(root) || !fs.existsSync(f)) { res.writeHead(404); res.end(); return; }
    res.writeHead(200, { "content-type": types[path.extname(f)] || "application/octet-stream" });
    fs.createReadStream(f).pipe(res);
  });
  await new Promise((r) => server.listen(0, "127.0.0.1", r));
  const base = `http://127.0.0.1:${server.address().port}/`;
  const b = await playwright.chromium.launch({ channel: process.env.CHROME_CHANNEL || undefined,
    args: ["--autoplay-policy=no-user-gesture-required"] });
  const notes = [];
  const open = async (url, width, height, acceptDownloads = false) => {
    const ctx = await b.newContext({ viewport: { width, height }, acceptDownloads });
    const p = await ctx.newPage(), errors = [];
    p.on("pageerror", (e) => errors.push(e.message));
    p.on("requestfailed", (q) => { if (!/\.mp3$/.test(q.url())) errors.push(`request failed: ${q.url()}`); }); // (audio: ranges cut off)
    p.on("response", (r) => { if (r.status() >= 400) errors.push(`HTTP ${r.status()}: ${r.url()}`); });
    p.on("console", (c) => { if (c.type() === "error") errors.push(`console: ${c.text()}`); });
    await p.goto(base + url, { waitUntil: "load" });
    return { p, ctx, errors };
  };
  try {
    // the installer
    {
      const { p, ctx, errors } = await open("install/", 1280, 900);
      await p.waitForFunction(() => document.getElementById("status").textContent || document.getElementById("alert").textContent, null, { timeout: 15000 });
      const status = await p.textContent("#status"), alert = await p.textContent("#alert");
      check(status === `Ready to install NightClaw ${meta.version}`, `browser: installer status "${status}", alert "${alert}"`);
      check(await p.isEnabled("#go"), "browser: Install is not enabled");
      check((await p.textContent("#build")).includes(meta.sha256), "browser: the installer's build line does not show the SHA-256");
      for (const id of ["dl", "src"]) {
        const href = await p.getAttribute("#" + id, "href");
        check(exists(fromInstall(href)), `browser: installer #${id} links to ${href}, which is missing`);
      }
      check(errors.length === 0, `browser: install/: ${errors.join("; ")}`);
      notes.push(`installer "${status}"`);
      await ctx.close();
    }
    // every page at a phone, a tablet and a desktop width: no errors, nothing wider than the window, fonts loaded
    for (const [w, h] of [[390, 844], [820, 1180], [1280, 900]]) {
      for (const url of ["", "guide/", "play/", "install/"]) {
        const { p, ctx, errors } = await open(url, w, h);
        await p.evaluate(() => document.fonts.ready);
        const fit = await p.evaluate(() => ({ sw: document.documentElement.scrollWidth, iw: innerWidth,
          wide: [...document.querySelectorAll("body *")].filter((e) => { const r = e.getBoundingClientRect();
            return r.width && r.right > innerWidth + 1 && !e.closest(".tbl, pre, [hidden]") && getComputedStyle(e).position !== "fixed"; })
            .slice(0, 3).map((e) => e.tagName.toLowerCase() + (e.id ? "#" + e.id : e.className ? "." + String(e.className).split(" ")[0] : "")) }));
        check(fit.sw <= fit.iw + 1 && fit.wide.length === 0, `browser: /${url} at ${w}px is ${fit.sw}px wide (${fit.wide.join(", ")})`);
        const fonts = await p.evaluate(() => [...document.fonts].filter((f) => f.status === "error").map((f) => f.family));
        check(fonts.length === 0, `browser: /${url} at ${w}px: fonts failed: ${fonts.join(", ")}`);
        const broken = await p.evaluate(() => [...document.images].filter((i) => i.complete && !i.naturalWidth && i.loading !== "lazy").map((i) => i.src));
        check(broken.length === 0, `browser: /${url}: images failed: ${broken.join(", ")}`);
        check(errors.length === 0, `browser: /${url} at ${w}px: ${errors.join("; ")}`);
        await ctx.close();
      }
    }
    notes.push("4 pages at 390, 820 and 1280 px");
    // the player: switch on, sound, two recordings
    {
      const { p, ctx, errors } = await open("play/", 1280, 900, true);
      await p.click("#go");
      await p.waitForFunction(() => document.getElementById("start").hidden || /Could not start/.test(document.getElementById("status").textContent), null, { timeout: 20000 });
      const started = await p.evaluate(() => document.getElementById("start").hidden);
      check(started, `browser: the player did not start: ${await p.textContent("#status")}`);
      if (started) {
        await p.click("#utility > summary");             // (the tools are folded away until opened)
        for (const format of ["mp3", "flac"]) {
          await p.selectOption("#audio-format", format);
          await p.click("#audio-record");
          await p.waitForFunction(() => document.getElementById("audio-record").getAttribute("aria-pressed") === "true", null, { timeout: 10000 });
          await p.waitForTimeout(3000);
          const download = p.waitForEvent("download", { timeout: 20000 });
          await p.click("#audio-stop");
          const d = await download.catch(() => null);
          const peak = await p.textContent("#rec-peak"), said = await p.textContent("#tool-status");
          check(d && d.suggestedFilename().endsWith("." + format), `browser: player ${format}: no ${format} download (${said})`);
          if (d) {
            const bytes = fs.readFileSync(await d.path());
            const magic = format === "mp3" ? (bytes[0] === 0xff && (bytes[1] & 0xe0) === 0xe0) || bytes.subarray(0, 3).toString() === "ID3"
              : bytes.subarray(0, 4).toString() === "fLaC";
            check(magic && bytes.length > 10000, `browser: player ${format}: ${bytes.length} bytes, not ${format}`);
          }
          check(!/−∞/.test(peak), `browser: player ${format}: silent (peak ${peak})`);
          check(!/WAV instead|failed/i.test(said), `browser: player ${format}: "${said}"`);
          notes.push(`player ${format} peak ${peak}`);
        }
      }
      check(errors.length === 0, `browser: play/: ${errors.join("; ")}`);
      await ctx.close();
    }
    browser = notes.join("; ");
  } catch (e) {
    problems.push(`browser: ${e.message}`);
  } finally { await b.close(); server.close(); }
}

if (problems.length) { console.error(problems.map((x) => "FAIL " + x).join("\n")); console.error(`${problems.length} problems`); process.exit(1); }
console.log(`ok   ${site}: ${meta.pkg} (${meta.product}, ${meta.sha256}), ${links} links in ${pages.length} pages; browser: ${browser}`);
