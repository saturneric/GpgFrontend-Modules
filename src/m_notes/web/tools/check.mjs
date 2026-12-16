// SPDX-License-Identifier: GPL-3.0-or-later
// Proves the committed dist/ and THIRD_PARTY_NOTICES.txt are exactly what
// the sources build to with the pinned dependencies, and that the tests
// pass. Changes nothing. Offline: it builds with the installed node_modules,
// after checking they are the ones package-lock.json pins (npm ci installs
// them; this says so when they are not).
//
//   node tools/check.mjs
import { execFileSync } from "node:child_process";
import { existsSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

const fail = (why) => {
  console.error(`check: ${why}`);
  process.exit(1);
};

// The installed tree, as npm recorded it, against the lockfile.
if (!existsSync("node_modules/.package-lock.json")) {
  fail("node_modules is missing: run npm ci first");
}
const pinned = JSON.parse(readFileSync("package-lock.json", "utf8")).packages;
const installed = JSON.parse(readFileSync("node_modules/.package-lock.json", "utf8")).packages;
for (const [path, p] of Object.entries(pinned)) {
  if (!path.startsWith("node_modules/") || p.optional) continue;
  if (installed[path]?.version !== p.version) {
    fail(`${path} is ${installed[path]?.version ?? "not installed"}, the lockfile pins ` +
         `${p.version}: run npm ci`);
  }
}

const work = mkdtempSync(join(tmpdir(), "gf-notes-check-"));
try {
  execFileSync(process.execPath,
               ["build.mjs", "--out", join(work, "dist"), "--notices", join(work, "notices.txt")],
               { stdio: "inherit" });
  const same = [
    ["dist/editor.js", join(work, "dist/editor.js")],
    ["dist/editor.css", join(work, "dist/editor.css")],
    ["dist/index.html", join(work, "dist/index.html")],
    ["THIRD_PARTY_NOTICES.txt", join(work, "notices.txt")],
  ];
  for (const [committed, built] of same) {
    if (!readFileSync(committed).equals(readFileSync(built))) {
      fail(`${committed} differs from what the sources build to: run npm run build`);
    }
  }
} finally {
  rmSync(work, { recursive: true, force: true });
}
execFileSync(process.execPath, ["--test", "test/*.test.mjs"], { stdio: "inherit" });
console.log("check: dist/ and the notices match their sources, and the tests pass");
