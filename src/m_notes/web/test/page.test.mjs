// SPDX-License-Identifier: GPL-3.0-or-later
//
// The editor page itself, in a DOM without layout: the "ui" message takes
// only colours and plain words, the placeholder is never part of the note,
// the table tools exist only inside a table, Find counts. Run: npm test

import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { JSDOM } from "jsdom";

const html = readFileSync(new URL("../src/index.html", import.meta.url), "utf8")
  .replace(/<script[^>]*><\/script>/, "");
const dom = new JSDOM(html, { pretendToBeVisual: true });
for (const k of ["window", "document", "navigator", "Node", "HTMLElement", "DOMParser",
                 "getComputedStyle", "MutationObserver", "requestAnimationFrame"]) {
  Object.defineProperty(globalThis, k, { value: dom.window[k], configurable: true, writable: true });
}
// jsdom has no layout; ProseMirror asks for rectangles when it scrolls.
dom.window.HTMLElement.prototype.scrollIntoView = () => {};
dom.window.document.createRange = (() => {
  const make = dom.window.document.createRange.bind(dom.window.document);
  return () => {
    const r = make();
    r.getClientRects = () => [];
    r.getBoundingClientRect = () => ({ left: 0, top: 0, right: 0, bottom: 0, width: 0, height: 0 });
    return r;
  };
})();

const sent = [];
let deliver = null;
window.gfBridge = { post: (m) => sent.push(m), onMessage: (f) => { deliver = f; } };
await import("../src/editor.js");
const { addImage, pastedImages } = await import("../src/images.js");
const $ = (id) => document.getElementById(id);
const last = (type) => sent.filter((m) => m.type === type).at(-1);

test("the page says it is ready", () => {
  assert.equal(sent[0].type, "ready");
  assert.ok(deliver);
});

test("ui: words are text, colours must be colours", () => {
  deliver({ type: "ui",
            theme: { base: "#101010", text: "#eeeeee", window: "#202020", muted: "#999999",
                     border: "#333333", accent: "#3366ff", accentText: "#ffffff",
                     warning: "#ffaa00", dark: true },
            strings: { bold: "<img src=x onerror=alert(1)>", findPlaceholder: "Suchen", nope: "x" } });
  const bold = $("toolbar").querySelector('[data-tool="bold"]');
  assert.equal(bold.title.startsWith("<img src=x onerror=alert(1)>"), true);
  assert.equal($("toolbar").querySelector("img"), null);
  assert.equal($("find-input").placeholder, "Suchen");
  assert.equal(document.documentElement.style.getPropertyValue("--bg"), "#101010");

  deliver({ type: "ui", theme: { base: "red; background: url(x)", text: "#000000" }, strings: {} });
  assert.equal(document.documentElement.style.getPropertyValue("--bg"), "#101010");
});

function load(markdown) {
  deliver({ type: "load", id: 1, epoch: 7, markdown });
}
function get() {
  deliver({ type: "get", id: 2, epoch: 7 });
  return last("markdown").markdown;
}

test("the placeholder shows on an empty note and is never saved", () => {
  load("");
  assert.ok($("editor").querySelector("p.is-empty[data-placeholder]"));
  assert.equal(get().trim(), "");
  load("text");
  assert.equal($("editor").querySelector(".is-empty"), null);
});

test("table tools appear only inside a table", () => {
  const group = () => $("toolbar").querySelector('[data-group="table"]');
  load("before\n\n| a | b |\n| --- | --- |\n| 1 | 2 |");
  assert.ok(group().classList.contains("absent"));
  const cell = $("editor").querySelector("td p");
  assert.ok(cell);
  // Put the caret in the first body cell through the editor itself.
  const ed = document.querySelector(".ProseMirror").editor;
  let pos = -1;
  ed.state.doc.descendants((n, at) => { if (pos < 0 && n.type.name === "tableCell") pos = at + 2; });
  ed.commands.setTextSelection(pos);
  assert.ok(!group().classList.contains("absent"));
  assert.equal(group().querySelector('[data-tool="rowDelete"]').disabled, false);
  // Inside a table only inline structure: a divider would split it.
  for (const id of ["rule", "table", "bulletList"]) {
    assert.equal($("toolbar").querySelector(`[data-tool="${id}"]`).disabled, true, id);
  }
  $("block-style").click();
  const codeItem = [...$("block-menu").querySelectorAll(".menu-item")]
    .find((b) => b.textContent.startsWith("Code block"));
  assert.equal(codeItem.disabled, true, "code block, from the text style menu");
  $("block-style").click();
  ed.chain().addRowAfter().run();
  assert.match(get(), /\|\s*\|\s*\|/);
});

test("no table can be put in a list, which Markdown cannot keep", () => {
  load("1. item\n\n> quoted");
  const ed = document.querySelector(".ProseMirror").editor;
  const table = () => $("toolbar").querySelector('[data-tool="table"]');
  ed.commands.setTextSelection(4);
  assert.equal(table().disabled, true);
  ed.commands.setTextSelection(ed.state.doc.content.size - 3);
  assert.equal(table().disabled, false);
});

test("the text style menu shows the current block", () => {
  load("# Title\n\nbody");
  const ed = document.querySelector(".ProseMirror").editor;
  ed.commands.setTextSelection(2);
  assert.equal($("block-style").textContent, "Heading 1");
  ed.commands.setTextSelection(ed.state.doc.content.size - 1);
  assert.equal($("block-style").textContent, "Normal text");
});

test("a code block is offered once, as a text style", () => {
  load("text");
  assert.equal($("toolbar").querySelectorAll('[data-tool="codeBlock"]').length, 0);
});

test("the text style menu offers every heading and a code block", () => {
  load("#### Four\n\n###### Six\n\n```\ncode\n```");
  const ed = document.querySelector(".ProseMirror").editor;
  ed.commands.setTextSelection(2);
  assert.equal($("block-style").textContent, "Heading 4");
  ed.commands.setTextSelection(9);
  assert.equal($("block-style").textContent, "Heading 6");
  let code = 0;
  ed.state.doc.descendants((n, pos) => { if (n.type.name === "codeBlock") code = pos + 2; });
  ed.commands.setTextSelection(code);
  assert.equal($("block-style").textContent, "Code block");

  $("block-style").click();
  const items = [...$("block-menu").querySelectorAll(".menu-item .text")].map((t) => t.textContent);
  assert.deepEqual(items, ["Normal text", "Heading 1", "Heading 2", "Heading 3", "Heading 4",
                           "Heading 5", "Heading 6", "Code block"]);
  const five = [...$("block-menu").querySelectorAll(".menu-item")]
    .find((b) => b.textContent.startsWith("Heading 5"));
  ed.commands.setTextSelection(2);
  five.click();
  assert.equal(ed.getMarkdown().split("\n")[0], "##### Four");
});

test("find counts matches and says when there are none", () => {
  load("apple pie, apple tart");
  deliver({ type: "find.open" });
  assert.equal($("find").hidden, false);
  const input = $("find-input");
  input.value = "apple";
  input.dispatchEvent(new window.Event("input"));
  assert.equal($("find-count").textContent, "1 / 2");
  input.value = "pear";
  input.dispatchEvent(new window.Event("input"));
  assert.ok($("find").classList.contains("empty"));
});

test("type adds plain text at the end, as an edit", () => {
  load("first\n\nlast");
  const dirty = sent.filter((m) => m.type === "dirty").length;
  deliver({ type: "type", text: " <b>end</b>" });
  assert.equal(get(), "first\n\nlast &lt;b&gt;end&lt;/b&gt;");
  assert.equal(sent.filter((m) => m.type === "dirty").length, dirty + 1);
  deliver({ type: "type", text: 5 });
  assert.equal(sent.filter((m) => m.type === "dirty").length, dirty + 1);
});

test("wipe empties the page and disables the tools", () => {
  deliver({ type: "wipe" });
  assert.equal($("editor").textContent, "");
  assert.equal($("toolbar").querySelector('[data-tool="bold"]').disabled, true);
  assert.equal($("find").hidden, true);
});

test("an image that cannot be read is not left pending", async () => {
  load("text");
  const file = { type: "image/png", size: 10,
                 arrayBuffer: () => Promise.reject(new Error("the file went away")) };
  await addImage(file, 1);
  assert.equal(last("notice").text, "image-unreadable");
  deliver({ type: "get", id: 3, epoch: 7 });
  assert.equal(last("markdown").pending, 0);
});

test("a paste with text and a picture of it pastes the text", () => {
  const png = { type: "image/png", size: 10 };
  const clipboard = (text, files) => ({ files, getData: (t) => (t === "text/plain" ? text : "") });
  // An office program's copy: the text, and a rendering of it.
  assert.deepEqual(pastedImages(clipboard("Quarterly totals\t42", [png])), []);
  // "Copy image" in a browser: the picture alone.
  assert.deepEqual(pastedImages(clipboard("", [png])), [png]);
  assert.deepEqual(pastedImages(clipboard("  \n", [png])), [png]);
  assert.deepEqual(pastedImages(clipboard("", [{ type: "text/plain" }])), []);
  assert.deepEqual(pastedImages(undefined), []);
});

test("a note nested past the limit is answered, not built", () => {
  const deep = "> ".repeat(1000) + "x";
  deliver({ type: "load", id: 11, epoch: 9, markdown: deep });
  const answer = last("loaded");
  assert.equal(answer.re, 11);
  assert.equal(answer.error, "too-deep");
  assert.equal(answer.limit, 100);
  const before = sent.length;
  deliver({ type: "get", id: 12, epoch: 9 });
  assert.equal(sent.length, before, "nothing to hand over");
  assert.equal($("toolbar").querySelector('[data-tool="bold"]').disabled, true);
  // The next note opens as usual.
  deliver({ type: "load", id: 13, epoch: 10, markdown: "> fine" });
  assert.equal(last("loaded").error, undefined);
});
