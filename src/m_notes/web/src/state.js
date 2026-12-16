// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the page's parts share: the one editor (set only by editor.js, read
// everywhere as a live binding) and the images still being stored.

export let editor = null;

export function setEditor(e) {
  editor = e;
}

export const pending = new Map(); // token -> {pos}

export const $ = (id) => document.getElementById(id);
