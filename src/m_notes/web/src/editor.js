// SPDX-License-Identifier: GPL-3.0-or-later
//
// The m_notes editor page. Runs under the Host's policy (script only from
// this bundle, no network, no eval) and talks to the module only through
// bridge.js. It never persists anything: the document lives in this page's
// memory until the module asks for it.
//
// This file makes the editor and answers the module; the toolbar, Find,
// links, images and the look each have a file of their own.

import { Editor, Extension } from "@tiptap/core";
import { Plugin } from "@tiptap/pm/state";
import { Decoration, DecorationSet } from "@tiptap/pm/view";
import { listen, post } from "./bridge.js";
import { Find, closeFind, openFind, stepFind, setFind } from "./find.js";
import { icon } from "./icons.js";
import { addImage, imageFiles, pastedImages, stripRemoteImages } from "./images.js";
import { applyLink, closeLink, removeLink } from "./link.js";
import * as md from "./markdown.js";
import { $, editor, pending, setEditor } from "./state.js";
import { S, applyLimits, applyStrings, applyTheme, kMac } from "./theme.js";
import { buildToolbar, closePopovers, layoutToolbar, menuKeys, refreshToolbar } from "./toolbar.js";

let gen = 0;
let epoch = 0;

// "Start writing..." in an empty note, as a decoration: nothing is added to
// the document, so nothing of it is ever saved.
const Placeholder = Extension.create({
  name: "gfPlaceholder",
  addProseMirrorPlugins() {
    return [new Plugin({
      props: {
        decorations(state) {
          const doc = state.doc;
          const first = doc.firstChild;
          if (doc.childCount !== 1 || !first || first.type.name !== "paragraph" || first.content.size) {
            return null;
          }
          return DecorationSet.create(doc, [Decoration.node(0, first.nodeSize,
            { class: "is-empty", "data-placeholder": S.placeholder })]);
        },
      },
    })];
  },
});

// --- the editor --------------------------------------------------------------

function create(markdown) {
  editor?.destroy();
  pending.clear();
  gen = 0;
  setEditor(new Editor({
    element: $("editor"),
    extensions: [...md.extensions(), Find, Placeholder],
    editorProps: {
      attributes: { spellcheck: "false", "aria-label": "Note" },
      transformPastedHTML: stripRemoteImages,
      handlePaste(view, event) {
        const files = pastedImages(event.clipboardData);
        if (!files.length) return false;
        for (const f of files) addImage(f, view.state.selection.from);
        return true;
      },
      handleDrop(view, event) {
        const files = imageFiles(event.dataTransfer?.files);
        if (!files.length) return false;
        const at = view.posAtCoords({ left: event.clientX, top: event.clientY });
        for (const f of files) addImage(f, at?.pos ?? view.state.selection.from);
        return true;
      },
      handleClickOn(view, pos, node, nodePos, event) {
        // Ctrl/Cmd+click opens a link -- through the module, which asks first.
        if (!(event.ctrlKey || event.metaKey)) return false;
        const link = view.state.doc.resolve(pos).marks().find((m) => m.type.name === "link");
        if (link && md.allowedHref(link.attrs.href)) post({ type: "link.open", url: link.attrs.href });
        return !!link;
      },
    },
    onTransaction({ transaction }) {
      for (const p of pending.values()) p.pos = transaction.mapping.map(p.pos);
      refreshToolbar();
    },
    onUpdate() {
      gen += 1;
      post({ type: "dirty", gen });
    },
  }));
  md.load(editor, markdown);
  // A fresh document has no history to undo into.
  editor.view.updateState(editor.view.state.reconfigure({ plugins: editor.view.state.plugins }));
  refreshToolbar();
}

function wipe() {
  closePopovers();
  closeFind(false);
  editor?.destroy();
  setEditor(null);
  pending.clear();
  gen = 0;
  $("editor").textContent = "";
  $("find-input").value = "";
  $("link-input").value = "";
  refreshToolbar();
}

function relabel() {
  $("find-input").placeholder = S.findPlaceholder;
  $("find-input").setAttribute("aria-label", S.findPlaceholder);
  $("find-prev").title = S.previous;
  $("find-next").title = S.next;
  $("find-close").title = S.close;
  $("link-input").placeholder = S.linkPlaceholder;
  $("link-input").setAttribute("aria-label", S.link);
  $("link-apply").textContent = S.apply;
  $("link-remove").title = S.removeLink;
  $("link-remove").setAttribute("aria-label", S.removeLink);
  buildToolbar();
  refreshToolbar();
  // The placeholder is a decoration: redraw it in the new words.
  if (editor) editor.view.dispatch(editor.state.tr);
}

function handle(msg) {
  switch (msg.type) {
    case "ui":
      applyTheme(msg.theme);
      applyStrings(msg.strings);
      applyLimits(msg.limits);
      relabel();
      break;
    case "load": {
      epoch = msg.epoch;
      const markdown = String(msg.markdown ?? "");
      // Always answered, even for a note the editor cannot hold: the module
      // then shows why, and never saves over the file.
      let error = md.nestingDepth(markdown) > md.kMaxNesting ? "too-deep" : null;
      if (!error) {
        try {
          create(markdown);
        } catch {
          error = "unreadable";
        }
      }
      if (error) {
        wipe();
        post({ type: "loaded", re: msg.id, epoch, gen, error, limit: md.kMaxNesting });
        break;
      }
      post({ type: "loaded", re: msg.id, epoch, gen,
             unsupported: md.unsupportedConstructs(markdown) });
      editor.commands.focus("start");
      break;
    }
    case "get":
      if (!editor || msg.epoch !== epoch) return;
      post({
        type: "markdown", re: msg.id, epoch, gen,
        markdown: md.save(editor),
        assets: md.referencedAssets(editor.getJSON()),
        pending: pending.size,
      });
      break;
    case "image.ready": {
      const p = pending.get(msg.token);
      pending.delete(msg.token);
      if (!p || !editor || !md.isAssetPath(msg.path)) return;
      const at = Math.min(p.pos, editor.state.doc.content.size);
      editor.chain().insertContentAt(at, { type: "image", attrs: { src: msg.path, alt: "" } }).run();
      break;
    }
    case "image.rejected":
      pending.delete(msg.token);
      break;
    case "type":
      // Plain text at the end of the note, as if typed there: how the battle
      // test writes on every web view, since only Qt's takes synthetic keys.
      if (!editor || typeof msg.text !== "string") return;
      editor.chain().focus("end").command(({ tr }) => {
        tr.insertText(msg.text);
        return true;
      }).run();
      break;
    case "find.open":
      if (editor) openFind();
      break;
    case "wipe":
      wipe();
      break;
    default:
      break;
  }
}

function wire() {
  for (const [id, name] of [["find-prev", "chevronUp"], ["find-next", "chevronDown"],
                            ["find-close", "close"], ["link-remove", "unlink"]]) {
    $(id).append(icon(name, 16));
  }
  $("find-icon").append(icon("find", 16));
  $("link-icon").append(icon("link", 16));
  relabel();

  const input = $("find-input");
  input.addEventListener("input", () => setFind(input.value, 0));
  input.addEventListener("keydown", (ev) => {
    if (ev.key === "Enter") { ev.preventDefault(); stepFind(ev.shiftKey ? -1 : 1); }
    if (ev.key === "Escape") { ev.preventDefault(); closeFind(); }
  });
  $("find-prev").addEventListener("click", () => stepFind(-1));
  $("find-next").addEventListener("click", () => stepFind(1));
  $("find-close").addEventListener("click", () => closeFind());

  const link = $("link-input");
  link.addEventListener("keydown", (ev) => {
    if (ev.key === "Enter") { ev.preventDefault(); applyLink(); }
    if (ev.key === "Escape") { ev.preventDefault(); closeLink(); }
  });
  $("link-apply").addEventListener("click", applyLink);
  $("link-remove").addEventListener("click", removeLink);

  for (const id of ["block-menu", "more-menu"]) $(id).addEventListener("keydown", menuKeys);
  document.addEventListener("mousedown", (ev) => {
    if (!ev.target.closest(".menu, .popover, #block-style, [data-tool='more']")) closePopovers();
  });
  document.addEventListener("keydown", (ev) => {
    const mod = ev.ctrlKey || ev.metaKey;
    const key = ev.key.toLowerCase();
    if (mod && !ev.altKey && key === "f" && editor) {
      ev.preventDefault();
      openFind();
    } else if (mod && !ev.altKey && key === "k" && editor) {
      ev.preventDefault();
      openLink();
    } else if (!kMac && mod && !ev.shiftKey && key === "y" && editor) {
      ev.preventDefault();
      editor.commands.redo();
    }
  });
  window.addEventListener("resize", () => {
    layoutToolbar();
    closePopovers();
  });
  listen(handle);
  post({ type: "ready" });
}

wire();
