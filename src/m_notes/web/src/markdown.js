// SPDX-License-Identifier: GPL-3.0-or-later
//
// The m_notes Markdown subset on top of the pinned @tiptap/markdown 3.32.0.
//
// The stock extension is not safe for notes: it does not escape block
// syntax in text, splits code that contains a fence, interprets or drops raw
// HTML, keeps javascript: links, and turns remote images into image nodes. Each override below fixes
// one of those, and each has a regression fixture in test/.

import { Marked } from "marked";
import StarterKit from "@tiptap/starter-kit";
import { Markdown } from "@tiptap/markdown";
import { TableKit, TableCell, TableHeader } from "@tiptap/extension-table";
import { TaskList, TaskItem } from "@tiptap/extension-list";
import Image from "@tiptap/extension-image";
import Paragraph from "@tiptap/extension-paragraph";
import CodeBlock from "@tiptap/extension-code-block";
import HorizontalRule from "@tiptap/extension-horizontal-rule";
import Link from "@tiptap/extension-link";

export const kLinkSchemes = ["http:", "https:", "mailto:"];
export const kAssetPrefix = "assets/";

// 1. Raw HTML is never interpreted: every html token becomes literal text
//    before Tiptap sees it, except <br>, the one way GFM writes a line break
//    in a table cell. MarkdownManager lexes with `new marked.Lexer()`, so the
//    rewrite lives in a Lexer subclass (walkTokens never runs there, and a
//    tokenizer returning false falls back to marked's own).
function htmlToText(tokens) {
  for (const tok of tokens ?? []) {
    if (tok.type === "html" && !tok.block && /^<br\s*\/?>$/i.test(tok.raw ?? "")) {
      Object.assign(tok, { type: "br" });
      continue;
    }
    if (tok.type === "html") {
      const raw = tok.raw ?? tok.text ?? "";
      if (tok.block) {
        const text = raw.replace(/\n+$/, "");
        Object.assign(tok, {
          type: "paragraph", raw, text,
          tokens: [{ type: "text", raw: text, text, escaped: true }],
        });
      } else {
        Object.assign(tok, { type: "text", raw, text: raw, escaped: true });
      }
      delete tok.block;
      delete tok.pre;
    }
    htmlToText(tok.tokens);
    for (const item of tok.items ?? []) htmlToText(item.tokens);
    for (const cell of tok.header ?? []) htmlToText(cell.tokens);
    for (const row of tok.rows ?? []) for (const cell of row) htmlToText(cell.tokens);
  }
  return tokens;
}

export function makeMarked() {
  const marked = new Marked({ gfm: true });
  const Base = marked.Lexer;
  marked.Lexer = class extends Base {
    lex(src) { return htmlToText(super.lex(src)); }
    blockTokens(src, tokens, clipped) { return htmlToText(super.blockTokens(src, tokens, clipped)); }
    inlineTokens(src, tokens) { return htmlToText(super.inlineTokens(src, tokens)); }
  };
  return marked;
}

// 2. Line starts that would be read back as block syntax are escaped; leading
//    blanks that would indent a code block (four spaces, or any tab among
//    them) become character references: &#32; and &#9;.
const kBlockStart =
  /^( {0,3})(#{1,6}(?=\s|$)|[-+*](?=\s|$)|\d{1,9}(?=[.)](\s|$))|>|=+\s*$|([-*_])(\s*\4){2,}\s*$)/;
export function escapeLineStarts(markdown) {
  return markdown
    .split("\n")
    .map((line) => {
      line = line.replace(/^[ \t]+/, (s) =>
        s.length >= 4 || s.includes("\t")
          ? s.replace(/ /g, "&#32;").replace(/\t/g, "&#9;")
          : s);
      return line.replace(kBlockStart, (m, indent, rest) =>
        /^\d/.test(rest) ? `${indent}${rest}\\` : `${indent}\\${rest}`);
    })
    .join("\n");
}

const SafeParagraph = Paragraph.extend({
  renderMarkdown(node, helpers, ctx) {
    return escapeLineStarts(this.parent?.(node, helpers, ctx) ?? "");
  },
});

// 3. A fence longer than any backtick run in the code.
const SafeCodeBlock = CodeBlock.extend({
  renderMarkdown(node) {
    const text = (node.content ?? []).map((c) => c.text ?? "").join("");
    const longest = Math.max(2, ...[...text.matchAll(/`+/g)].map((m) => m[0].length));
    const fence = "`".repeat(longest + 1);
    return `${fence}${node.attrs?.language ?? ""}\n${text}\n${fence}`;
  },
});

// 4. Images: alt escaped; shown from the editor's own resource scheme. The
//    document keeps "assets/<name>", the page shows gfres://<session>/...
export const NoteImage = Image.extend({
  renderMarkdown(node) {
    const alt = (node.attrs?.alt ?? "").replace(/([\\[\]])/g, "\\$1");
    const src = node.attrs?.src ?? "";
    return `![${alt}](${/[\s()<>]/.test(src) ? `<${src}>` : src})`;
  },
  renderHTML({ HTMLAttributes }) {
    const src = HTMLAttributes.src ?? "";
    const host = typeof location !== "undefined" ? location.host : "";
    const shown = src.startsWith(kAssetPrefix) && host ? `gfres://${host}/${src}` : "";
    return ["img", { ...HTMLAttributes, src: shown, "data-src": src, draggable: "false" }];
  },
});

// 5. Dividers are written as ***, never ---: a note that starts with a
//    divider, a "key: value" line and another divider would read back as
//    front matter, and its text would be hidden. Both read back as a divider.
const SafeHorizontalRule = HorizontalRule.extend({
  renderMarkdown() {
    return "***";
  },
});

// 6. A link is written so it reads back as it was: a target with spaces,
//    brackets or parentheses inside <>, and a title's quotes escaped. The
//    stock writer put both in as they were, and a title with a quote in it
//    came back as text.
const NoteLink = Link.extend({
  renderMarkdown(node, h) {
    const href = node.attrs?.href ?? "";
    const title = node.attrs?.title ?? "";
    const dest = /[\s()<>]/.test(href) ? `<${href.replace(/[<>]/g, "\\$&")}>` : href;
    const said = title ? ` "${title.replace(/["\\]/g, "\\$&")}"` : "";
    return `[${h.renderChildren(node)}](${dest}${said})`;
  },
});

// 7. Table cells hold inline content only: nothing a GFM cell cannot write.
const InlineCell = TableCell.extend({ content: "paragraph" });
const InlineHeader = TableHeader.extend({ content: "paragraph" });

export function extensions() {
  return [
    StarterKit.configure({
      paragraph: false,
      codeBlock: false,
      horizontalRule: false,
      link: false,
    }),
    NoteLink.configure({ openOnClick: false, autolink: true, protocols: ["mailto"] }),
    SafeParagraph,
    SafeCodeBlock,
    SafeHorizontalRule,
    Markdown.configure({ marked: makeMarked() }),
    TableKit.configure({ tableCell: false, tableHeader: false, table: { resizable: false } }),
    InlineCell,
    InlineHeader,
    TaskList,
    TaskItem.configure({ nested: true }),
    NoteImage,
  ];
}

// 8. After every load: drop the link marks no note may carry (the text
//    stays) and turn any image that is not a packaged asset into visible
//    text. Only the schemes in kLinkSchemes are ever opened (allowedHref);
//    any other target is kept as written, so a relative link, an #anchor or
//    a tel: number survives a save.
export function allowedHref(href) {
  try {
    return kLinkSchemes.includes(new URL(href).protocol);
  } catch {
    return false;
  }
}

const kNeverKept = ["javascript:", "vbscript:", "data:", "file:", "blob:"];

export function keptHref(href) {
  // As a browser reads a scheme: whitespace and controls around and inside
  // it do not count.
  const bare = String(href).replace(/[\u0000-\u0020\u007f]/g, "");
  const scheme = /^([a-z][a-z0-9+.-]*):/i.exec(bare);
  return !scheme || !kNeverKept.includes(scheme[1].toLowerCase() + ":");
}

export function isAssetPath(src) {
  return typeof src === "string" && src.startsWith(kAssetPrefix) &&
    !src.split("/").some((s) => s === "" || s === "." || s === "..") &&
    !/^[a-z][a-z0-9+.-]*:/i.test(src);
}

// What an image that is never shown becomes: its text, alt first, so the
// note still says something was there. Loaded or pasted, the same.
export function imagePlaceholder(alt, src) {
  return `[image: ${alt || src || ""}]`;
}

export function sanitize(node) {
  if (node.type === "image" && !isAssetPath(node.attrs?.src)) {
    return { type: "text", text: imagePlaceholder(node.attrs?.alt, node.attrs?.src) };
  }
  const out = { ...node };
  if (out.marks) {
    out.marks = out.marks.filter((m) => m.type !== "link" || keptHref(m.attrs?.href ?? ""));
    if (out.marks.length === 0) delete out.marks;
  }
  if (out.content) {
    out.content = out.content.map(sanitize);
    if (out.type === "doc") {
      out.content = out.content.map((c) => (c.type === "text" ? { type: "paragraph", content: [c] } : c));
    }
  }
  return out;
}

// What the editor cannot keep, so the user is told before editing.
export function unsupportedConstructs(markdown) {
  const found = [];
  if (/^\[\^[^\]]+\]:/m.test(markdown) || /\[\^[^\]]+\]/.test(markdown)) found.push("footnotes");
  if (/<\/?[a-z][a-z0-9-]*(\s[^>]*)?>|<!--/i.test(markdown)) found.push("html");
  if (/(^|[^\\])\$\$[\s\S]+?\$\$/.test(markdown)) found.push("math");
  return found;
}

// Deeper than this the editor runs out of stack (lists past about 300
// levels, quotes past about 500): nobody writes it, so it is not opened.
export const kMaxNesting = 100;

// How deeply @p markdown nests blocks, at most: the quote and list markers
// that open a line, plus a list item's indentation. Fenced code is skipped.
// An estimate on the safe side; it never builds anything.
export function nestingDepth(markdown) {
  let deepest = 0;
  let fence = null;
  for (const line of String(markdown).split("\n")) {
    const f = /^ {0,3}(`{3,}|~{3,})/.exec(line);
    if (fence) {
      if (f && f[1][0] === fence[0] && f[1].length >= fence.length) fence = null;
      continue;
    }
    if (f) {
      fence = f[1];
      continue;
    }
    const prefix = /^(?:[ \t]*(?:>|[-*+]|\d{1,9}[.)])(?=[ \t]|$))*/.exec(line)[0];
    const markers = (prefix.match(/>|[-*+]|\d{1,9}[.)]/g) ?? []).length;
    const listed = /^[ \t]*(?:[-*+]|\d{1,9}[.)])(?:[ \t]|$)/.test(line);
    const indent = /^[ \t]*/.exec(line)[0].replace(/\t/g, "    ").length;
    deepest = Math.max(deepest, markers + (listed ? Math.floor(indent / 2) : 0));
  }
  return deepest;
}

export function load(editor, markdown) {
  const json = editor.markdown.parse(markdown);
  editor.commands.setContent(sanitize(json), { emitUpdate: false });
}

export function save(editor) {
  return editor.getMarkdown();
}

// The asset paths the document refers to, in order, once each.
export function referencedAssets(json, out = new Set()) {
  if (json.type === "image" && isAssetPath(json.attrs?.src)) out.add(json.attrs.src);
  for (const c of json.content ?? []) referencedAssets(c, out);
  return [...out];
}
