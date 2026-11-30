/*
 * Loads the staged npm package the way a consumer would and exercises the
 * exported API. Usage: node smoke-test.mjs <package-dir>
 */
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { resolve, join } from "node:path";
import { pathToFileURL } from "node:url";

const packageDir = resolve(process.argv[2]);
const pkg = JSON.parse(await readFile(join(packageDir, "package.json"), "utf8"));
const { default: LitLaunchLibraryApi } = await import(pathToFileURL(join(packageDir, pkg.exports["."].default)).href);

const m = await LitLaunchLibraryApi();

const api = m._initLibraryApi();
assert.notEqual(api, 0, "initLibraryApi returned NULL");

const strPtr = m._moduleToString(api);
const str = m.UTF8ToString(strPtr);
m._free(strPtr);
assert.ok(str.includes("litlaunch_library_api"), `unexpected moduleToString output: ${str}`);
// npm carries the tweak as a prerelease tag (0.2.7-tweak.2); the C side reports build metadata (0.2.7+tweak.2).
const nativeVersion = pkg.version.replace("-tweak.", "+tweak.");
assert.ok(str.includes(nativeVersion), `moduleToString does not mention version ${nativeVersion}: ${str}`);

m._freeLitLaunchLibraryApi(api);
console.log(`${pkg.name}@${pkg.version} OK`);
