import {execFileSync} from "node:child_process";
import {readFileSync} from "node:fs";
import {dirname, resolve} from "node:path";
import {fileURLToPath, pathToFileURL} from "node:url";

const root = fileURLToPath(new URL("../", import.meta.url));
const metadata = JSON.parse(execFileSync("cargo", [
    "metadata", "--format-version", "1", "--locked", "--offline", "--manifest-path", "architecture/Cargo.toml"
], {cwd:root, encoding:"utf8"}));
const pkg = metadata.packages.find(p => p.name === "general-architecture");
const verifier = resolve(dirname(pkg.manifest_path), "tools/scenarios.mjs");
const {verifyScenarios} = await import(pathToFileURL(verifier).href);
const plan = readFileSync(resolve(root, "Intermediate/Blueprint/Frontier.plan"), "utf8");
const report = readFileSync(process.argv[2], "utf8").split(/\r?\n/)
    .filter(line => line.includes("LogTemp: Display: EW_SCENARIO "))
    .map(line => line.split("EW_SCENARIO ")[1]).join("\n");
verifyScenarios(plan, report);
console.log("Frontier scenario plan matched the Unreal report");
