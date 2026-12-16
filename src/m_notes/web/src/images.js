// SPDX-License-Identifier: GPL-3.0-or-later
//
// Images pasted or dropped: handed to the module, which stores them and says
// where (image.ready), or why not. Nothing is fetched.

import { post } from "./bridge.js";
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
  const bytes = new Uint8Array(await file.arrayBuffer());
  post({ type: "image.add", token, mime: file.type, data: toBase64(bytes) });
}

export function imageFiles(list) {
  return Array.from(list ?? []).filter((f) => f.type.startsWith("image/"));
}

// Remote or file: images in pasted HTML never load: they become their text.
export function stripRemoteImages(html) {
  const doc = new DOMParser().parseFromString(html, "text/html");
  for (const img of doc.querySelectorAll("img")) {
    const label = img.getAttribute("alt") || img.getAttribute("src") || "";
    img.replaceWith(doc.createTextNode(`[image: ${label}]`));
  }
  for (const el of doc.querySelectorAll("script,style,iframe,object,embed,link,meta")) el.remove();
  return doc.body.innerHTML;
}
