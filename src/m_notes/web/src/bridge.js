// SPDX-License-Identifier: GPL-3.0-or-later
//
// The page talks to the module only through window.gfBridge, in JSON
// objects; this file is that contract, and the only place that touches it.
// A message the module did not ask for, or from an older load (epoch), is
// ignored on both sides.
//
// Protocol (module -> page):
//   {type:"ui", theme, strings, limits}             the application's colours, words and
//                                                   the module's image limits
//   {type:"load", id, epoch, markdown}             -> {type:"loaded", re, epoch, gen,
//                                                       unsupported}, or, when the
//                                                       editor cannot hold it,
//                                                       {..., error, limit}
//   {type:"get", id, epoch}                         -> {type:"markdown", re, epoch, gen,
//                                                       markdown, assets, pending}
//   {type:"image.ready", token, path} | {type:"image.rejected", token, reason}
//   {type:"find.open"} | {type:"wipe"}
// From the battle test, through the Host, never the module:
//   {type:"type", text}                             text typed at the end of the note
// Protocol (page -> module):
//   {type:"ready"} {type:"dirty", gen} {type:"image.add", token, mime, data}
//   {type:"link.open", url} {type:"notice", text}

const host = () => window.gfBridge;

export function post(message) {
  host()?.post(message);
}

export function listen(handler) {
  host()?.onMessage(handler);
}
