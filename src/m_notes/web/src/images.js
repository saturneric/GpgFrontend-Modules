// SPDX-License-Identifier: GPL-3.0-or-later
//
// Images pasted or dropped: handed to the module, which stores them and says
// where (image.ready), or why not. Nothing is fetched.

import { post } from "./bridge.js";
import { imagePlaceholder } from "./markdown.js";
import { pending } from "./state.js";
import { limits } from "./theme.js";

const kImageTypes = ["image/png", "image/jpeg", "image/gif", "image/webp"];

function toBase64(bytes) {
  let s = "";
  for (let i = 0; i < bytes.length; i += 0x8000) {
    s += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
  }
  return btoa(s);
}

function newToken() {
  const b = new Uint8Array(12);
  crypto.getRandomValues(b);
  return Array.from(b, (x) => x.toString(16).padStart(2, "0")).join("");
}

export async function addImage(file, pos) {
  if (!kImageTypes.includes(file.type)) {
    post({ type: "notice", text: "unsupported-image" });
    return;
  }
  if (file.size > limits.maxImageBytes) {
    post({ type: "notice", text: "image-too-large" });
    return;
  }
  if (pending.size >= limits.maxPendingImages) {
    post({ type: "notice", text: "images-busy" });
    return;
  }
  const token = newToken();
  pending.set(token, { pos });
  // Read once, into memory, and handed over; the Blob is not kept.
  let bytes;
  try {
    bytes = new Uint8Array(await file.arrayBuffer());
  } catch {
    // Never pending for good: a snapshot would wait on it every time.
    pending.delete(token);
    post({ type: "notice", text: "image-unreadable" });
    return;
  }
  post({ type: "image.add", token, mime: file.type, data: toBase64(bytes) });
}

export function imageFiles(list) {
  return Array.from(list ?? []).filter((f) => f.type.startsWith("image/"));
}

// The images a paste adds. None when it carries text: an office program or
// a spreadsheet puts a picture of the copied text beside the text itself,
// and the text is what was copied. A browser's "Copy image" has no text.
export function pastedImages(clipboard) {
  if (!clipboard) return [];
  if ((clipboard.getData?.("text/plain") ?? "").trim()) return [];
  return imageFiles(clipboard.files);
}

// Remote or file: images in pasted HTML never load: they become their text.
export function stripRemoteImages(html) {
  const doc = new DOMParser().parseFromString(html, "text/html");
  for (const img of doc.querySelectorAll("img")) {
    img.replaceWith(doc.createTextNode(imagePlaceholder(img.getAttribute("alt"), img.getAttribute("src"))));
  }
  for (const el of doc.querySelectorAll("script,style,iframe,object,embed,link,meta")) el.remove();
  return doc.body.innerHTML;
}
