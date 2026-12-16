// SPDX-License-Identifier: GPL-3.0-or-later
//
// The application's look and words, as the module sends them in its "ui"
// message: colours (only "#rrggbb"), plain words (only ever set as text)
// and the module's limits. English and the module's defaults until then.

// The module's own limits (NoteModel.h Budgets, NotePageView.cpp), checked
// here first so the user hears at once; the "ui" message sets them.
export const limits = {
  maxImageBytes: 20 * 1024 * 1024,
  maxPendingImages: 4,
};

export function applyLimits(given) {
  if (!given || typeof given !== "object") return;
  for (const k of Object.keys(limits)) {
    const v = given[k];
    if (Number.isSafeInteger(v) && v > 0) limits[k] = v;
  }
}

export const S = {
  formatting: "Formatting",
  paragraph: "Normal text",
  heading1: "Heading 1",
  heading2: "Heading 2",
  heading3: "Heading 3",
  heading4: "Heading 4",
  heading5: "Heading 5",
  heading6: "Heading 6",
  textStyle: "Text style",
  bold: "Bold",
  italic: "Italic",
  strike: "Strikethrough",
  code: "Inline code",
  link: "Link",
  bulletList: "Bulleted list",
  orderedList: "Numbered list",
  taskList: "Checklist",
  quote: "Quote",
  codeBlock: "Code block",
  rule: "Divider",
  table: "Table",
  rowAdd: "Add row below",
  colAdd: "Add column to the right",
  rowDelete: "Delete row",
  colDelete: "Delete column",
  tableDelete: "Delete table",
  undo: "Undo",
  redo: "Redo",
  find: "Find",
  more: "More",
  findPlaceholder: "Find in note",
  noResults: "No results",
  previous: "Previous",
  next: "Next",
  close: "Close",
  linkPlaceholder: "Paste or type a web address",
  apply: "Apply",
  removeLink: "Remove link",
  placeholder: "Start writing...",
};

export const kMac = /Mac|iPhone|iPad/.test(navigator.platform);
export function keys(spec) {
  if (!spec) return "";
  return spec.split("+").map((k) => {
    if (k === "Mod") return kMac ? "⌘" : "Ctrl";
    if (k === "Alt") return kMac ? "⌥" : "Alt";
    if (k === "Shift") return kMac ? "⇧" : "Shift";
    return k;
  }).join(kMac ? "" : "+");
}


const kHex = /^#[0-9a-f]{6}$/i;

function rgb(hex) {
  return [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16));
}

/** @p a moved @p t of the way towards @p b, both "#rrggbb". */
function mix(a, b, t) {
  const [x, y] = [rgb(a), rgb(b)];
  return `#${x.map((v, i) => Math.round(v + (y[i] - v) * t).toString(16).padStart(2, "0")).join("")}`;
}

export function applyTheme(theme) {
  if (!theme || typeof theme !== "object") return;
  const c = {};
  for (const k of ["base", "text", "window", "muted", "border", "accent", "accentText", "warning"]) {
    if (!kHex.test(theme[k] ?? "")) return;
    c[k] = theme[k].toLowerCase();
  }
  const dark = !!theme.dark;
  const vars = {
    "--bg": c.base,
    "--fg": c.text,
    "--muted": c.muted,
    "--line": c.border,
    "--chrome": c.window,
    "--accent": c.accent,
    "--accent-fg": c.accentText,
    "--warning": c.warning,
    "--hover": mix(c.window, c.text, dark ? 0.12 : 0.07),
    "--pressed": mix(c.window, c.text, dark ? 0.18 : 0.12),
    "--active-bg": mix(c.window, c.accent, dark ? 0.28 : 0.14),
    "--surface": dark ? mix(c.base, c.text, 0.06) : c.base,
    "--code-bg": mix(c.base, c.text, dark ? 0.08 : 0.05),
    "--mark": mix(c.base, "#f5c400", dark ? 0.35 : 0.3),
    "--mark-current": mix(c.base, "#f59e00", dark ? 0.6 : 0.55),
    "--selection": mix(c.base, c.accent, dark ? 0.4 : 0.22),
    "--shadow": dark ? "rgba(0,0,0,.5)" : "rgba(15,23,42,.16)",
  };
  const root = document.documentElement;
  for (const [k, v] of Object.entries(vars)) root.style.setProperty(k, v);
  root.style.colorScheme = dark ? "dark" : "light";
}

export function applyStrings(strings) {
  if (!strings || typeof strings !== "object") return;
  for (const k of Object.keys(S)) {
    const v = strings[k];
    if (typeof v === "string" && v.length > 0 && v.length <= 200) S[k] = v;
  }
}
