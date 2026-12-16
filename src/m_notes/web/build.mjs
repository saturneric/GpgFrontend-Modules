// SPDX-License-Identifier: GPL-3.0-or-later
// Builds dist/ -- what the module embeds -- from src/, and the third-party
// notices from package-lock.json. Deterministic for a given package-lock.json:
// no source maps, no timestamps, legal comments kept.
//
//   node build.mjs [--out DIR] [--notices FILE]
import { build } from "esbuild";
import { copyFileSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { parseArgs } from "node:util";

const { values: args } = parseArgs({
  options: {
    out: { type: "string", default: "dist" },
    notices: { type: "string", default: "THIRD_PARTY_NOTICES.txt" },
  },
});

/** One line per production package the bundle can hold, as the lockfile pins it. */
function notices(lock) {
  const rows = Object.entries(lock.packages)
    .filter(([path, p]) => path.startsWith("node_modules/") && !p.dev && !p.optional)
    .map(([path, p]) => `${path.slice("node_modules/".length)}@${p.version}  ${p.license}`)
    .sort();
  return [
    "Third-party code bundled in dist/editor.js (production dependencies of package-lock.json).",
    "Full license texts are in each package under node_modules/ when rebuilt; all are permissive.",
    "",
    ...rows,
    "",
  ].join("\n");
}

mkdirSync(args.out, { recursive: true });
await build({
  entryPoints: ["src/editor.js"],
  bundle: true,
  format: "iife",          // a classic script: the policy allows script-src gfasset: only
  target: ["es2020"],
  minify: true,
  legalComments: "inline",
  charset: "utf8",
  outfile: join(args.out, "editor.js"),
  logLevel: "warning",
});
copyFileSync("src/editor.css", join(args.out, "editor.css"));
copyFileSync("src/index.html", join(args.out, "index.html"));
writeFileSync(args.notices, notices(JSON.parse(readFileSync("package-lock.json", "utf8"))));
