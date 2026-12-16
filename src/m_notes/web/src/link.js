// SPDX-License-Identifier: GPL-3.0-or-later
//
// The link editor: a web or e-mail address on the selection.

import { post } from "./bridge.js";
import * as md from "./markdown.js";
import { $, editor } from "./state.js";
import { closePopovers, enabled, placeBelow, refreshToolbar, setPressed, toolById } from "./toolbar.js";

function normaliseUrl(text) {
  const trimmed = text.trim();
  if (!trimmed) return "";
  const withScheme = /^[a-z][a-z0-9+.-]*:/i.test(trimmed) ? trimmed : `https://${trimmed}`;
  // Spaces would end a Markdown link destination early.
  return withScheme.replace(/ /g, "%20");
}

export function openLink() {
  if (!editor || !editor.isEditable) return;
  if (!enabled(toolById("link"))) return;
  closePopovers("link");
  const pop = $("link");
  const input = $("link-input");
  const existing = editor.getAttributes("link").href ?? "";
  input.value = existing;
  $("link-remove").hidden = !existing;
  pop.hidden = false;
  setPressed("link", true);
  // Under the Link button, or under "More" when the button is folded away.
  const own = $("toolbar").querySelector('[data-tool="link"]');
  const anchor = own && own.offsetParent !== null
    ? own : $("toolbar").querySelector('[data-tool="more"]');
  placeBelow(pop, anchor && anchor.offsetParent !== null ? anchor : $("block-style"));
  input.focus();
  input.select();
}

export function closeLink(refocus = true) {
  if ($("link").hidden) return;
  $("link").hidden = true;
  refreshToolbar();
  if (refocus) editor?.commands.focus();
}

export function applyLink() {
  const url = normaliseUrl($("link-input").value);
  if (url && !md.allowedHref(url)) {
    post({ type: "notice", text: "link-scheme" });
    $("link-input").focus();
    return;
  }
  closeLink(false);
  const chain = editor.chain().focus().extendMarkRange("link");
  if (!url) return chain.unsetLink().run();
  chain.setLink({ href: url }).run();
}

export function removeLink() {
  closeLink(false);
  editor.chain().focus().extendMarkRange("link").unsetLink().run();
}
