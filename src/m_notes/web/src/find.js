// SPDX-License-Identifier: GPL-3.0-or-later
//
// Find in the note: matches as decorations, never in the document.

import { Extension } from "@tiptap/core";
import { Plugin, PluginKey } from "@tiptap/pm/state";
import { Decoration, DecorationSet } from "@tiptap/pm/view";
import { $, editor } from "./state.js";
import { S } from "./theme.js";
import { closePopovers, setPressed } from "./toolbar.js";

const findKey = new PluginKey("gf-find");
export const Find = Extension.create({
  name: "gfFind",
  addProseMirrorPlugins() {
    return [new Plugin({
      key: findKey,
      state: {
        init: () => ({ query: "", matches: [], current: -1 }),
        apply(tr, value) {
          const meta = tr.getMeta(findKey);
          if (meta) return meta;
          if (!tr.docChanged || !value.query) return value;
          return search(tr.doc, value.query, value.current);
        },
      },
      props: {
        decorations(state) {
          const { matches, current } = findKey.getState(state);
          return DecorationSet.create(state.doc, matches.map((m, i) =>
            Decoration.inline(m.from, m.to, { class: i === current ? "find-current" : "find-match" })));
        },
      },
    })];
  },
});

function search(doc, query, current = 0) {
  const matches = [];
  if (query) {
    const needle = query.toLocaleLowerCase();
    doc.descendants((node, pos) => {
      if (!node.isText) return;
      const text = node.text.toLocaleLowerCase();
      for (let i = text.indexOf(needle); i >= 0; i = text.indexOf(needle, i + needle.length)) {
        matches.push({ from: pos + i, to: pos + i + needle.length });
      }
    });
  }
  return { query, matches, current: matches.length ? Math.min(Math.max(current, 0), matches.length - 1) : -1 };
}

export function setFind(query, current) {
  const value = search(editor.state.doc, query, current);
  editor.view.dispatch(editor.state.tr.setMeta(findKey, value));
  const count = $("find-count");
  count.textContent = value.matches.length
    ? `${value.current + 1} / ${value.matches.length}`
    : (query ? S.noResults : "");
  $("find").classList.toggle("empty", !!query && !value.matches.length);
  $("find-prev").disabled = value.matches.length < 2;
  $("find-next").disabled = value.matches.length < 2;
  const m = value.matches[value.current];
  if (m) {
    const dom = editor.view.domAtPos(m.from).node;
    (dom.nodeType === 3 ? dom.parentElement : dom)?.scrollIntoView({ block: "nearest" });
  }
}

export function openFind() {
  closePopovers("find");
  $("find").hidden = false;
  setPressed("find", true);
  const input = $("find-input");
  input.focus();
  input.select();
  setFind(input.value, 0);
}

export function closeFind(refocus = true) {
  if ($("find").hidden) return;
  $("find").hidden = true;
  setPressed("find", false);
  if (editor) setFind("", -1);
  if (refocus) editor?.commands.focus();
}

export function stepFind(delta) {
  const { query, matches, current } = findKey.getState(editor.state);
  if (!matches.length) return;
  setFind(query, (current + delta + matches.length) % matches.length);
}
