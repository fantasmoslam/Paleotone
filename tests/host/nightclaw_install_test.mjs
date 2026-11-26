// SPDX-License-Identifier: GPL-3.0-only
// Check a site made by tools/make_nightclaw_install.py: the package matches the page's metadata and parses as an
// FM-1 update, every local link resolves, the source archive holds the build's commit; then, where Playwright is
// installed, load the page in headless Chrome over HTTP (no FM-1 attached) and wait for "Ready to install".
//   node tests/host/nightclaw_install_test.mjs SITE_DIR
import fs from "node:fs";
import path from "node:path";
import http from "node:http";
import zlib from "node:zlib";
import crypto from "node:crypto";
import assert from "node:assert/strict";
import { productOf, logicalImage } from "../../web/fm1pkg.js";

const site = process.argv[2];
if (!site) { console.error("usage: node tests/host/nightclaw_install_test.mjs SITE_DIR"); process.exit(2); }
const problems = [];                      // every problem in one pass, not one per run
const check = (ok, msg) => { if (!ok) problems.push(msg); };

const page = fs.readFileSync(path.join(site, "index.html"), "utf8");
check(!page.includes("/*LIB*/") && !page.includes("/*META*/"), "index.html: a marker was not replaced");
check(!/^\s*(import|export)\s/m.test(page.split('<script type="module">')[1] || ""), "index.html: module import/export left inline");
const m = page.match(/const meta = (\{.*?\});/);
check(m, "index.html: no inlined metadata");
const meta = m ? JSON.parse(m[1]) : {};

if (meta.pkg) {
  const pkgPath = path.join(site, meta.pkg);
  if (!fs.existsSync(pkgPath)) problems.push(`${meta.pkg}: missing`);
  else {
    const pkg = new Uint8Array(fs.readFileSync(pkgPath));
    const sha = crypto.createHash("sha256").update(pkg).digest("hex");
    check(sha === meta.sha256, `${meta.pkg}: SHA-256 ${sha}, the page says ${meta.sha256}`);
    check(productOf(pkg) === "FM-1_942" && meta.product === "FM-1_942", `${meta.pkg}: identity ${productOf(pkg)} / ${meta.product}`);
    try { check(logicalImage(pkg).length > 0, `${meta.pkg}: empty update image`); }
    catch (e) { problems.push(`${meta.pkg}: does not parse as an update: ${e.message}`); }
    const sums = fs.readFileSync(path.join(site, "firmware", "SHA256SUMS"), "utf8");
    check(sums === `${sha}  ${path.basename(meta.pkg)}\n`, "firmware/SHA256SUMS does not match the package");
  }
}

// local href/src in the page and url() in its style
const refs = [...page.matchAll(/(?:href|src)="([^"#][^"]*)"/g), ...page.matchAll(/url\("([^"]+)"\)/g)].map((r) => r[1])
  .filter((r) => !/^(https?:|mailto:|\.\/$)/.test(r));
for (const r of refs) check(fs.existsSync(path.join(site, r)), `index.html links to ${r}, which is missing`);
for (const k of ["pkg", "source"]) check(meta[k] && fs.existsSync(path.join(site, meta[k])), `metadata ${k}: ${meta[k]} is missing`);

// the source archive: a gzip'd tar whose top folder is nightclaw-SHORT/ and which holds LICENSE and the firmware source;
// git archive puts the full commit id in the tar's pax header
if (meta.source && fs.existsSync(path.join(site, meta.source))) {
  const tar = zlib.gunzipSync(fs.readFileSync(path.join(site, meta.source)));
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

// headless Chrome: the page fetches the package, checks it and enables Install
let browser = "skipped (Playwright not installed)";
let playwright = null;
try { playwright = await import("playwright"); }
catch {                                    // a global install: CommonJS require honours NODE_PATH, import does not
  try { playwright = (await import("node:module")).createRequire(import.meta.url)("playwright"); } catch { /* optional */ }
}
if (playwright && problems.length === 0) {
  const types = { ".html": "text/html", ".fwsc": "application/octet-stream", ".ttf": "font/ttf", ".txt": "text/plain" };
  const server = http.createServer((req, res) => {
    const f = path.join(site, decodeURIComponent(new URL(req.url, "http://x").pathname).replace(/\/$/, "/index.html"));
    if (!f.startsWith(path.resolve(site)) || !fs.existsSync(f)) { res.writeHead(404); res.end(); return; }
    res.writeHead(200, { "content-type": types[path.extname(f)] || "application/octet-stream" });
    fs.createReadStream(f).pipe(res);
  });
  await new Promise((r) => server.listen(0, "127.0.0.1", r));
  const b = await playwright.chromium.launch({ channel: process.env.CHROME_CHANNEL || undefined });
  try {
    const p = await b.newPage();
    const errors = [];
    p.on("pageerror", (e) => errors.push(e.message));
    p.on("requestfailed", (q) => errors.push(`request failed: ${q.url()}`));
    await p.goto(`http://127.0.0.1:${server.address().port}/`);
    await p.waitForFunction(() => document.getElementById("status").textContent || document.getElementById("alert").textContent, null, { timeout: 15000 });
    const status = await p.textContent("#status"), alert = await p.textContent("#alert");
    check(status === `Ready to install NightClaw ${meta.version}`, `browser: status "${status}", alert "${alert}"`);
    check(await p.isEnabled("#go"), "browser: Install is not enabled");
    check((await p.textContent("#build")).includes(meta.sha256), "browser: the build line does not show the SHA-256");
    check(errors.length === 0, `browser: ${errors.join("; ")}`);
    browser = `ok (status "${status}")`;
  } finally { await b.close(); server.close(); }
}

if (problems.length) { console.error(problems.map((p) => "FAIL " + p).join("\n")); process.exit(1); }
console.log(`ok   ${site}: ${meta.pkg} (${meta.product}, ${meta.sha256}), ${meta.source}, ${refs.length} links; browser: ${browser}`);
