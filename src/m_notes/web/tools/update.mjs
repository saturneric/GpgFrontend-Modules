// SPDX-License-Identifier: GPL-3.0-or-later
// Moves the pinned dependencies to their latest releases, then rebuilds
// dist/ and the notices and runs the tests. The @tiptap packages move
// together, to one version: they are released and tested as a set. Every
// version stays pinned exactly; review the diff, and the page in the
// application, before committing.
//
//   node tools/update.mjs            update, rebuild, test
//   node tools/update.mjs --dry-run  only say what would change
import { execFileSync } from "node:child_process";
import { readFileSync, writeFileSync } from "node:fs";
import { parseArgs } from "node:util";

const { values: args } = parseArgs({ options: { "dry-run": { type: "boolean" } } });
const windows = process.platform === "win32";
const npm = (argv, stdio = "pipe") =>
  execFileSync(windows ? "npm.cmd" : "npm", argv, { encoding: "utf8", shell: windows, stdio });
const latest = (name) => JSON.parse(npm(["view", name, "version", "--json"]));

const pkg = JSON.parse(readFileSync("package.json", "utf8"));
const sections = ["dependencies", "devDependencies"];
const names = sections.flatMap((s) => Object.keys(pkg[s] ?? {}));
const tiptap = latest("@tiptap/core");
const changes = [];
for (const name of names) {
  const want = name.startsWith("@tiptap/") ? tiptap : latest(name);
  if (name.startsWith("@tiptap/") && latest(name) !== tiptap) {
    console.error(`update: ${name} is not released at ${tiptap} with @tiptap/core; ` +
                  "try again once the set is complete");
    process.exit(1);
  }
  const section = sections.find((s) => pkg[s]?.[name]);
  if (pkg[section][name] !== want) changes.push({ section, name, from: pkg[section][name], to: want });
}

if (!changes.length) {
  console.log("update: every dependency is at its latest release");
  process.exit(0);
}
for (const c of changes) console.log(`${c.name}  ${c.from} -> ${c.to}`);
if (args["dry-run"]) process.exit(0);

for (const c of changes) pkg[c.section][c.name] = c.to;
writeFileSync("package.json", `${JSON.stringify(pkg, null, 2)}\n`);
npm(["install", "--no-audit", "--no-fund"], "inherit");
execFileSync(process.execPath, ["build.mjs"], { stdio: "inherit" });
execFileSync(process.execPath, ["--test", "test/*.test.mjs"], { stdio: "inherit" });
console.log("update: rebuilt and tested; review the diff and try the editor in the application");
