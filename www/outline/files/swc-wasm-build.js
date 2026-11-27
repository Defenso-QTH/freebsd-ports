// Compile the server, shared and plugin sources into ./build the way build.js
// does with the swc command line, but with @swc/wasm: @swc/core publishes no
// native binding for FreeBSD.  Run from the top of the Outline source tree.
"use strict";

const fs = require("fs");
const path = require("path");
const swc = require("@swc/wasm");

const config = JSON.parse(fs.readFileSync(".swcrc", "utf8"));
delete config.$schema;

// The WebAssembly build cannot look at the file system, so when it rewrites
// a jsc.paths alias it cannot tell a directory from a file: "@server/models"
// imported from server/models/helpers becomes "../models" instead of "..".
// Leave the aliases alone in swc and rewrite them below, as the native build
// does.
const aliases = Object.entries(config.jsc.paths).map(([from, [to]]) => ({
  prefix: from.replace(/\*$/, ""),
  target: path.join(config.jsc.baseUrl, to.replace(/\*$/, "")),
}));
delete config.jsc.paths;
delete config.jsc.baseUrl;

// The native build also writes relative imports in their shortest form
// ("../presenters" from server/presenters becomes "."); do the same so the
// output matches it.
function relativeTo(file, dest) {
  const rel = path.relative(path.dirname(file), dest) || ".";
  return rel.startsWith(".") ? rel : `./${rel}`;
}

function resolveImport(file, spec) {
  if (spec.startsWith("./") || spec.startsWith("../")) {
    return relativeTo(file, path.join(path.dirname(file), spec));
  }
  for (const { prefix, target } of aliases) {
    if (spec.startsWith(prefix)) {
      return relativeTo(file, path.join(target, spec.slice(prefix.length)));
    }
  }
  return spec;
}

// Same selection as isCompiled() in build.js.
function isCompiled(file) {
  return (
    /\.tsx?$/.test(file) &&
    !/\.test\.tsx?$/.test(file) &&
    !file.split(path.sep).includes("__mocks__") &&
    !/^plugins[\\/][^\\/]+[\\/]client[\\/]/.test(file)
  );
}

function* walk(dir) {
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const file = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      yield* walk(file);
    } else if (entry.isFile()) {
      yield file;
    }
  }
}

let count = 0;
for (const top of ["server", "shared", "plugins"]) {
  for (const file of walk(top)) {
    if (!isCompiled(file)) {
      continue;
    }
    const { code } = swc.transformSync(fs.readFileSync(file, "utf8"), {
      ...config,
      filename: file,
      swcrc: false,
      configFile: false,
    });
    // With module.type commonjs every import, static or dynamic, is a
    // require() of a string literal by now.
    const out = code.replace(
      /\brequire\("([^"]+)"\)/g,
      (call, spec) => `require(${JSON.stringify(resolveImport(file, spec))})`
    );
    const dest = path.join("build", file.replace(/\.tsx?$/, ".js"));
    fs.mkdirSync(path.dirname(dest), { recursive: true });
    fs.writeFileSync(dest, out);
    count++;
  }
}
console.log(`Compiled ${count} files with @swc/wasm`);
