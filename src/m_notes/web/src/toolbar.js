// SPDX-License-Identifier: GPL-3.0-or-later
//
// The toolbar and its menus.
//
// Groups, left to right. When the tab is too narrow, whole groups move into
// the "More" menu, lowest priority first; the text style, the history and
// Find always stay. The table group only appears inside a table.

import { closeFind, openFind } from "./find.js";
import { icon } from "./icons.js";
import { closeLink, openLink } from "./link.js";
import { $, editor } from "./state.js";
import { S, kMac, keys } from "./theme.js";

const inHeaderRow = (e) => e.isActive("tableHeader");

const kBlocks = [
  { id: "paragraph", keys: "Mod+Alt+0", run: (c) => c.setParagraph(),
    active: (e) => e.isActive("paragraph") },
  { id: "heading1", keys: "Mod+Alt+1", run: (c) => c.toggleHeading({ level: 1 }),
    active: (e) => e.isActive("heading", { level: 1 }) },
  { id: "heading2", keys: "Mod+Alt+2", run: (c) => c.toggleHeading({ level: 2 }),
    active: (e) => e.isActive("heading", { level: 2 }) },
  { id: "heading3", keys: "Mod+Alt+3", run: (c) => c.toggleHeading({ level: 3 }),
    active: (e) => e.isActive("heading", { level: 3 }) },
  { id: "heading4", keys: "Mod+Alt+4", run: (c) => c.toggleHeading({ level: 4 }),
    active: (e) => e.isActive("heading", { level: 4 }) },
  { id: "heading5", keys: "Mod+Alt+5", run: (c) => c.toggleHeading({ level: 5 }),
    active: (e) => e.isActive("heading", { level: 5 }) },
  { id: "heading6", keys: "Mod+Alt+6", run: (c) => c.toggleHeading({ level: 6 }),
    active: (e) => e.isActive("heading", { level: 6 }) },
  { id: "codeBlock", keys: "Mod+Alt+C", run: (c) => c.setCodeBlock(),
    active: (e) => e.isActive("codeBlock") },
];

const kGroups = [
  { id: "marks", priority: 4, tools: [
    { id: "bold", keys: "Mod+B", run: (c) => c.toggleBold(), active: (e) => e.isActive("bold") },
    { id: "italic", keys: "Mod+I", run: (c) => c.toggleItalic(), active: (e) => e.isActive("italic") },
    { id: "strike", keys: "Mod+Shift+S", run: (c) => c.toggleStrike(), active: (e) => e.isActive("strike") },
    { id: "code", keys: "Mod+E", run: (c) => c.toggleCode(), active: (e) => e.isActive("code") },
    { id: "link", keys: "Mod+K", action: () => openLink(), active: (e) => e.isActive("link"),
      can: (e) => !e.state.selection.empty || e.isActive("link") },
  ] },
  { id: "lists", priority: 3, tools: [
    { id: "bulletList", keys: "Mod+Shift+8", run: (c) => c.toggleBulletList(), active: (e) => e.isActive("bulletList") },
    { id: "orderedList", keys: "Mod+Shift+7", run: (c) => c.toggleOrderedList(), active: (e) => e.isActive("orderedList") },
    { id: "taskList", keys: "Mod+Shift+9", run: (c) => c.toggleTaskList(), active: (e) => e.isActive("taskList") },
  ] },
  { id: "insert", priority: 1, tools: [
    { id: "quote", keys: "Mod+Shift+B", run: (c) => c.toggleBlockquote(), active: (e) => e.isActive("blockquote") },
    { id: "codeBlock", keys: "Mod+Alt+C", run: (c) => c.toggleCodeBlock(), active: (e) => e.isActive("codeBlock") },
    // In a cell it would split the table in two and drop the cell's text.
    { id: "rule", run: (c) => c.setHorizontalRule(), can: (e) => !e.isActive("table") },
    // Not in a list, which Markdown cannot carry a table in, nor in a table,
    // which it would split.
    { id: "table", run: (c) => c.insertTable({ rows: 3, cols: 3, withHeaderRow: true }),
      active: (e) => e.isActive("table"),
      can: (e) => !e.isActive("listItem") && !e.isActive("taskItem") && !e.isActive("table") },
  ] },
  { id: "table", priority: 5, contextual: (e) => e.isActive("table"), tools: [
    { id: "rowAdd", run: (c) => c.addRowAfter() },
    { id: "colAdd", run: (c) => c.addColumnAfter() },
    { id: "rowDelete", run: (c) => c.deleteRow(), can: (e) => !inHeaderRow(e) },
    { id: "colDelete", run: (c) => c.deleteColumn() },
    { id: "tableDelete", run: (c) => c.deleteTable(), danger: true },
  ] },
];

const kHistory = [
  { id: "undo", keys: "Mod+Z", run: (c) => c.undo() },
  { id: "redo", keys: kMac ? "Mod+Shift+Z" : "Mod+Y", run: (c) => c.redo() },
];

const allTools = () => [...kGroups.flatMap((g) => g.tools), ...kHistory];
export const toolById = (id) => allTools().find((t) => t.id === id);

function tip(tool) {
  const k = keys(tool.keys);
  return k ? `${S[tool.id]} (${k})` : S[tool.id];
}

export function enabled(tool) {
  if (!editor || !editor.isEditable) return false;
  if (tool.can && !tool.can(editor)) return false;
  if (tool.run) {
    try {
      return tool.run(editor.can().chain()).run();
    } catch {
      return false;
    }
  }
  return true;
}

function runTool(tool) {
  if (!enabled(tool)) return;
  if (tool.action) return tool.action();
  tool.run(editor.chain().focus()).run();
}

function button(id, iconName, title, onClick) {
  const b = document.createElement("button");
  b.type = "button";
  b.className = "tool";
  b.dataset.tool = id;
  b.title = title;
  b.setAttribute("aria-label", title);
  b.append(icon(iconName));
  // The editor keeps the selection: a toolbar click never takes focus.
  b.addEventListener("mousedown", (ev) => ev.preventDefault());
  b.addEventListener("click", onClick);
  return b;
}

function separator() {
  const s = document.createElement("span");
  s.className = "sep";
  s.setAttribute("role", "separator");
  return s;
}

export function buildToolbar() {
  const bar = $("toolbar");
  bar.textContent = "";
  bar.setAttribute("aria-label", S.formatting);

  const style = document.createElement("button");
  style.type = "button";
  style.id = "block-style";
  style.className = "tool select";
  style.title = S.textStyle;
  style.setAttribute("aria-haspopup", "menu");
  const label = document.createElement("span");
  label.className = "label";
  style.append(label, icon("chevronDown", 14));
  style.addEventListener("mousedown", (ev) => ev.preventDefault());
  style.addEventListener("click", () => toggleMenu("block-menu", style, blockMenuItems()));
  bar.append(style);

  for (const g of kGroups) {
    const group = document.createElement("div");
    group.className = "group";
    group.dataset.group = g.id;
    group.append(separator());
    for (const t of g.tools) {
      const b = button(t.id, t.id, tip(t), () => runTool(t));
      if (t.danger) b.classList.add("danger");
      group.append(b);
    }
    bar.append(group);
  }

  const more = button("more", "more", S.more, () =>
    toggleMenu("more-menu", $("toolbar").querySelector('[data-tool="more"]'), moreMenuItems()));
  more.setAttribute("aria-haspopup", "menu");
  more.hidden = true;
  bar.append(more);

  const spacer = document.createElement("span");
  spacer.className = "spacer";
  bar.append(spacer);

  const history = document.createElement("div");
  history.className = "group fixed";
  for (const t of kHistory) history.append(button(t.id, t.id, tip(t), () => runTool(t)));
  history.append(separator());
  history.append(button("find", "find", tip({ id: "find", keys: "Mod+F" }), () => {
    if ($("find").hidden) openFind(); else closeFind();
  }));
  bar.append(history);

  layoutToolbar();
}

export function setPressed(id, on) {
  const b = $("toolbar").querySelector(`[data-tool="${id}"]`);
  if (!b) return;
  b.classList.toggle("active", on);
  b.setAttribute("aria-pressed", on ? "true" : "false");
}

export function refreshToolbar() {
  const bar = $("toolbar");
  for (const t of allTools()) {
    const b = bar.querySelector(`[data-tool="${t.id}"]`);
    if (!b) continue;
    const on = !!editor && !!t.active && t.active(editor);
    b.classList.toggle("active", on);
    if (t.active) b.setAttribute("aria-pressed", on ? "true" : "false");
    b.disabled = !enabled(t);
  }
  let relayout = false;
  for (const g of kGroups.filter((x) => x.contextual)) {
    const el = bar.querySelector(`[data-group="${g.id}"]`);
    const show = !!editor && editor.isEditable && g.contextual(editor);
    if (el.classList.contains("absent") === show) {
      el.classList.toggle("absent", !show);
      relayout = true;
    }
  }
  const style = $("block-style");
  const current = editor && kBlocks.find((b) => b.active(editor));
  style.querySelector(".label").textContent = current ? S[current.id] : S.paragraph;
  style.disabled = !editor || !editor.isEditable;
  bar.querySelector('[data-tool="find"]').disabled = !editor;
  if (!$("find").hidden) setPressed("find", true);
  if (!$("link").hidden) setPressed("link", true);
  if (relayout) layoutToolbar();
}

// Fold groups into "More" until the bar fits on one line.
export function layoutToolbar() {
  const bar = $("toolbar");
  const more = bar.querySelector('[data-tool="more"]');
  const groups = kGroups
    .map((g) => ({ g, el: bar.querySelector(`[data-group="${g.id}"]`) }))
    .sort((a, b) => a.g.priority - b.g.priority);
  for (const { el } of groups) el.classList.remove("folded");
  more.hidden = true;
  for (const { el } of groups) {
    if (bar.scrollWidth <= bar.clientWidth) break;
    if (el.classList.contains("absent")) continue;
    el.classList.add("folded");
    more.hidden = false;
  }
  closeMenu("more-menu");
}


function blockMenuItems() {
  return kBlocks.map((b) => ({
    id: b.id, label: S[b.id], keys: keys(b.keys), className: `preview-${b.id}`,
    checked: !!editor && b.active(editor),
    // The current style reads as chosen, not as unavailable.
    enabled: !!editor && editor.isEditable && (b.active(editor) || enabled(b)),
    run: () => b.run(editor.chain().focus()).run(),
  }));
}

function moreMenuItems() {
  const bar = $("toolbar");
  const items = [];
  for (const g of kGroups) {
    const el = bar.querySelector(`[data-group="${g.id}"]`);
    if (!el.classList.contains("folded") || el.classList.contains("absent")) continue;
    if (items.length) items.push(null);
    for (const t of g.tools) {
      items.push({ id: t.id, icon: t.id, label: S[t.id], keys: keys(t.keys),
                   checked: !!editor && !!t.active && t.active(editor),
                   enabled: enabled(t), danger: t.danger, run: () => runTool(t) });
    }
  }
  return items;
}

function closeMenu(id) {
  const menu = $(id);
  if (!menu || menu.hidden) return;
  menu.hidden = true;
  menu.anchor?.classList.remove("open");
  menu.anchor?.setAttribute("aria-expanded", "false");
}

export function placeBelow(el, anchor, alignRight = false) {
  const r = anchor.getBoundingClientRect();
  const width = el.offsetWidth;
  let left = alignRight ? r.right - width : r.left;
  left = Math.max(8, Math.min(left, window.innerWidth - width - 8));
  el.style.left = `${left}px`;
  el.style.top = `${r.bottom + 6}px`;
}

function toggleMenu(id, anchor, items) {
  const menu = $(id);
  if (!menu.hidden) return closeMenu(id);
  closePopovers(id);
  menu.textContent = "";
  for (const item of items) {
    if (item === null) {
      const s = document.createElement("div");
      s.className = "menu-sep";
      menu.append(s);
      continue;
    }
    const b = document.createElement("button");
    b.type = "button";
    b.setAttribute("role", item.checked !== undefined ? "menuitemradio" : "menuitem");
    if (item.checked !== undefined) b.setAttribute("aria-checked", item.checked ? "true" : "false");
    b.className = `menu-item ${item.className ?? ""}`;
    if (item.danger) b.classList.add("danger");
    b.disabled = !item.enabled;
    const mark = document.createElement("span");
    mark.className = "mark";
    if (item.icon) mark.append(icon(item.icon));
    else if (item.checked) mark.append(icon("check", 16));
    const text = document.createElement("span");
    text.className = "text";
    text.textContent = item.label;
    const k = document.createElement("span");
    k.className = "keys";
    k.textContent = item.keys ?? "";
    b.append(mark, text, k);
    if (item.icon && item.checked) b.classList.add("checked");
    b.addEventListener("mousedown", (ev) => ev.preventDefault());
    b.addEventListener("click", () => {
      closeMenu(id);
      item.run();
    });
    menu.append(b);
  }
  menu.hidden = false;
  menu.anchor = anchor;
  anchor.classList.add("open");
  anchor.setAttribute("aria-expanded", "true");
  placeBelow(menu, anchor, id === "more-menu");
  menu.querySelector(".menu-item:not(:disabled)")?.focus({ preventScroll: true });
}

export function menuKeys(ev) {
  const menu = ev.currentTarget;
  const items = Array.from(menu.querySelectorAll(".menu-item:not(:disabled)"));
  const at = items.indexOf(document.activeElement);
  if (ev.key === "ArrowDown" || ev.key === "ArrowUp") {
    ev.preventDefault();
    const next = (at + (ev.key === "ArrowDown" ? 1 : -1) + items.length) % items.length;
    items[next]?.focus();
  } else if (ev.key === "Escape") {
    ev.preventDefault();
    closeMenu(menu.id);
    editor?.commands.focus();
  }
}

// Find stays open while the user works in the note; menus and the link
// editor close on any click elsewhere.
export function closePopovers(except) {
  for (const id of ["block-menu", "more-menu"]) if (id !== except) closeMenu(id);
  if (except !== "link") closeLink(false);
}
