// SPDX-License-Identifier: GPL-3.0-or-later
//
// The page and the module (NotePageView.cpp) agree: every message one sends
// the other handles, bridge.js describes each, the page's words are the ones
// the module translates, its notices are ones the module can say, and its
// limits are the module's. Read from the sources, so a change on one side
// that the other misses fails here. Run: npm test

import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";

const read = (rel) => readFileSync(new URL(rel, import.meta.url), "utf8");
const cpp = read("../../NotePageView.cpp");
const page = Object.fromEntries(readdirSync(new URL("../src/", import.meta.url))
  .filter((f) => f.endsWith(".js") && f !== "markdown.js")
  .map((f) => [f, read(`../src/${f}`)]));
const all = Object.values(page).join("\n");

const matches = (text, re) => new Set(Array.from(text.matchAll(re), (m) => m[1]));
/** The text of the C++ initializer that follows @p name, up to its "};". */
const block = (name) => {
  const at = cpp.indexOf(name);
  assert.ok(at >= 0, `${name} is in NotePageView.cpp`);
  return cpp.slice(at, cpp.indexOf("};", at));
};
const sorted = (set) => [...set].sort();

// What the Host's web editor says by itself, not the page.
const kHostMessages = new Set(["engine.crashed", "engine.failed"]);
// What the battle test sends the page through the Host, not the module.
const kTestMessages = new Set(["type"]);

test("every message the page sends, the module handles", () => {
  const sent = matches(all, /post\(\{\s*type: "([a-z.]+)"/g);
  const handled = matches(cpp, /type == u"([a-z.]+)"_s/g);
  assert.ok(sent.size >= 6);
  for (const t of sent) assert.ok(handled.has(t), `the module handles "${t}"`);
  for (const t of handled) {
    assert.ok(sent.has(t) || kHostMessages.has(t), `the page sends "${t}"`);
  }
});

test("every message the module sends, the page handles", () => {
  const sent = new Set([
    ...matches(cpp, /\{u"type"_s, u"([a-z.]+)"_s\}/g),
    ...matches(cpp, /R"\(\{"type":"([a-z.]+)"/g),
    ...matches(cpp, /bridge_\.Request\(u"([a-z.]+)"_s/g),
  ]);
  const handled = matches(page["editor.js"], /case "([a-z.]+)":/g);
  assert.ok(sent.size >= 6);
  assert.deepEqual(sorted(new Set([...sent, ...kTestMessages])), sorted(handled));
});

test("bridge.js describes every message", () => {
  const doc = page["bridge.js"];
  const types = new Set([
    ...matches(all, /post\(\{\s*type: "([a-z.]+)"/g),
    ...matches(page["editor.js"], /case "([a-z.]+)":/g),
  ]);
  for (const t of types) assert.ok(doc.includes(`type:"${t}"`), `bridge.js names "${t}"`);
});

test("the page's words are the ones the module translates", async () => {
  const { S } = await import("../src/theme.js");
  const words = matches(block("kWords"), /\{"(\w+)", GTrC::Noop\(/g);
  assert.ok(words.size >= 30);
  assert.deepEqual(sorted(new Set(Object.keys(S))), sorted(words));
});

test("the page's notices are ones the module can say", () => {
  const said = matches(all, /type: "notice", text: "([a-z-]+)"/g);
  const known = matches(block("kNotices"), /\{u"([a-z-]+)"_s,/g);
  assert.ok(said.size >= 4);
  assert.deepEqual(sorted(said), sorted(known));
});

test("the page takes the module's limits, and only sound ones", async () => {
  const { limits, applyLimits } = await import("../src/theme.js");
  const sent = matches(block("const QJsonObject limits"), /u"(max\w+)"_s/g);
  assert.equal(sent.size, 2);
  assert.deepEqual(sorted(new Set(Object.keys(limits))), sorted(sent));

  applyLimits({ maxImageBytes: 1024, maxPendingImages: 2 });
  assert.equal(limits.maxImageBytes, 1024);
  assert.equal(limits.maxPendingImages, 2);
  applyLimits({ maxImageBytes: -1, maxPendingImages: "9" });
  applyLimits({ maxImageBytes: 1.5, maxPendingImages: Infinity });
  assert.equal(limits.maxImageBytes, 1024);
  assert.equal(limits.maxPendingImages, 2);
});
