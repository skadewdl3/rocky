import { $ } from "bun";
import { rmSync, mkdirSync, mkdtempSync, existsSync, readdirSync, statSync, readFileSync, writeFileSync } from "fs";
import { parseArgs } from "util";
import { resolve, join } from "path";
import { normalizeGeneratedDocs } from "./normalize-docs";

function ensure(path: string) {
  let dir = resolve(path);
  if (!existsSync(dir)) mkdirSync(dir, { recursive: true });
  return dir;
}

function clean(path: string) {
  if (existsSync(path)) rmSync(path, { recursive: true });
  return ensure(path);
}

type FindDirOptions = {
  baseDir?: string;
  prefix?: string;
  suffix?: string;
};

export function findDir({
  baseDir = ".",
  prefix = "",
  suffix = "",
}: FindDirOptions): string | null {
  const entries = readdirSync(baseDir);

  for (const name of entries) {
    if (name.startsWith(prefix) && name.endsWith(suffix)) {
      const full = join(baseDir, name);
      if (statSync(full).isDirectory()) {
        return full;
      }
    }
  }

  return null;
}
const { values: args, positionals } = parseArgs({
  args: Bun.argv,
  options: {
    "skip-typst": {
      type: "boolean",
      default: false,
    },
    "skip-doxygen": {
      type: "boolean",
      default: false,
    },
    "skip-downloads": {
      type: "boolean",
      default: false,
    },
    "skip-clones": {
      type: "boolean",
      default: false,
    },
    "skip-build": {
      type: "boolean",
      default: false,
    },
    "skip-slides": {
      type: "boolean",
      default: false,
    },
    "skip-docs": {
      type: "boolean",
      default: false,
    },
    "skip-clean": {
      type: "boolean",
      default: false,
    },
  },
  strict: true,
  allowPositionals: true,
});

const WORKDIR = ensure("temp");
const SRC = resolve("src");
const ROOT = resolve(SRC, "..");
const SLIDES = resolve(WORKDIR, "slides");
const CODE = resolve(WORKDIR, "code");
const PUBLIC = resolve(ROOT, "public");
ensure(resolve(PUBLIC, "docs"));

const REPO_URL = "https://github.com/skadewdl3/rocky";
const SLIDES_BRANCH = "slides";
const CODE_BRANCH = "main";

const TYPST_URL =
  "https://github.com/typst/typst/releases/download/v0.14.2/typst-x86_64-unknown-linux-musl.tar.xz";
const DOXYGEN_URL =
  "https://github.com/doxygen/doxygen/releases/download/Release_1_17_0/doxygen-1.17.0.linux.bin.tar.gz";
let TYPST_BIN = null;
let DOXYGEN_BIN = null;
let TYPST_BIN_DIR = null;
let DOXYGEN_BIN_DIR = null;

// clean
if (!args["skip-clean"]) {
  clean(WORKDIR);
  clean(resolve(SRC, "content"));
}

/* ---------------- INSTALL TYPST ---------------- */
if (!args["skip-typst"] && !args["skip-slides"]) {
  if (!args["skip-downloads"]) {
    console.log("Downloading Typst...");
    await $`
      curl -L ${TYPST_URL} -o ${resolve(WORKDIR, "typst.tar.xz")}
    `;
    await $`tar -xJf ${resolve(WORKDIR, "typst.tar.xz")} -C ${WORKDIR}`;
  }
  TYPST_BIN_DIR = findDir({ baseDir: WORKDIR, prefix: "typst" });
  if (!TYPST_BIN_DIR) throw new Error("Typst binary not found");
  TYPST_BIN = resolve(TYPST_BIN_DIR, "typst");
  await $`chmod +x ${TYPST_BIN}`;
}

/* ---------------- INSTALL DOXYGEN ---------------- */
if (!args["skip-doxygen"] && !args["skip-docs"]) {
  if (!args["skip-downloads"]) {
    console.log("Downloading Doxygen...");
    await $`curl -L ${DOXYGEN_URL} -o ${resolve(WORKDIR, "doxygen.tar.gz")}`;
    await $`tar -xf ${resolve(WORKDIR, "doxygen.tar.gz")} -C ${WORKDIR}`;
  }
  DOXYGEN_BIN_DIR = findDir({ baseDir: WORKDIR, prefix: "doxygen" });
  if (!DOXYGEN_BIN_DIR) throw new Error("Doxygen binary not found");
  DOXYGEN_BIN = resolve(DOXYGEN_BIN_DIR, "bin", "doxygen");
  await $`chmod +x ${DOXYGEN_BIN}`;
}

/* ---------------- CLONE ---------------- */
if (!args["skip-slides"] && !args["skip-clones"]) {
  console.log("Cloning slides...");
  await $`git clone --depth=1 --branch ${SLIDES_BRANCH} ${REPO_URL} ${SLIDES}`;
}

if (!args["skip-docs"] && !args["skip-clones"]) {
  console.log("Cloning code...");
  await $`git clone --depth=1 --branch ${CODE_BRANCH} ${REPO_URL} ${CODE}`;
}

/* ---------------- BUILD TYPST ---------------- */
if (!args["skip-typst"] && !args["skip-build"] && !args["skip-slides"]) {
  console.log("Building slides...");

  const src = resolve(SLIDES, "src");
  const typstArgs = ["--root", src, "--font-path", resolve(SLIDES, "fonts")];
  const slidesMap: Record<string, any> = {};
  const entries = readdirSync(src);

  for (const name of entries) {
    const dir = join(src, name);

    if (!statSync(dir).isDirectory()) continue;

    const entry = join(dir, "main.typ");

    if (!existsSync(entry)) continue;

    const config =
      await $`${TYPST_BIN} query ${entry} "<docs-config>" ${typstArgs} --field value --one`.json();

    const out = `${PUBLIC}/${name}.pdf`;
    console.log(`→ ${name}.pdf`);

    await $`${TYPST_BIN} compile ${entry} ${out} ${typstArgs}`;

    slidesMap[`/${name}`] = config;
  }

  const recordingsFile = join(src, "recordings.typ");
  if (existsSync(recordingsFile)) {
    const recordings =
      await $`${TYPST_BIN} query ${recordingsFile} "<docs-config>" ${typstArgs} --field value --one`.json();
    for (const { slug, ...config } of recordings) {
      slidesMap[`/${slug}`] = { ...config, pdf: false };
    }
  }

  // Sort slidesMap alphabetically by key
  const sortedSlidesMap = Object.fromEntries(
    Object.entries(slidesMap).sort((a, b) => a[0].localeCompare(b[0])),
  );
  writeFileSync(join(PUBLIC, "slides.json"), JSON.stringify(sortedSlidesMap, null, 2));

  console.log("Slides build complete.");
}

if (!args["skip-doxygen"] && !args["skip-build"] && !args["skip-docs"]) {
  /* ---------------- DOXYGEN ---------------- */
  console.log("Running Doxygen...");

  const docsDir = resolve(CODE, "docs");
  const config = [
    readFileSync(resolve(CODE, "Doxyfile"), "utf-8"),
    "GENERATE_XML = YES",
    "GENERATE_HTML = NO",
    "OPTIMIZE_OUTPUT_FOR_C = YES",
    "TYPEDEF_HIDES_STRUCT = YES",
    "EXTRACT_ALL = YES",
    "EXTRACT_STATIC = YES",
    "HIDE_SCOPE_NAMES = YES",
    "SHOW_INCLUDE_FILES = YES",
    "SORT_MEMBER_DOCS = NO",
    "ENABLE_PREPROCESSING = YES",
    "MACRO_EXPANSION = YES",
    "EXPAND_ONLY_PREDEF = NO",
    `OUTPUT_DIRECTORY = "${docsDir}"`,
    `INPUT += "${resolve(SRC, "scripts", "docs-groups.dox")}"`,
    "",
  ].join("\n");
  await $`printf "%s" ${config} | ${DOXYGEN_BIN} -`.cwd(CODE);

  const xmlDir = resolve(docsDir, "xml");
  const staging = mkdtempSync(join(WORKDIR, "api-markdown-"));
  try {
    await $`bunx moxygen --groups --html-anchors --source-root ${CODE} --output ${resolve(staging, "%s.md")} ${xmlDir}`;

    const files = new Map(readdirSync(staging)
      .filter((name) => name.endsWith(".md"))
      .map((name) => [name, readFileSync(resolve(staging, name), "utf-8")]));
    if (!files.has("api.md")) {
      throw new Error("Moxygen did not generate api.md for the ungrouped API.");
    }

    const sourceCommit = (await $`git -C ${CODE} rev-parse HEAD`.text()).trim();
    const sourceBase = `${REPO_URL}/blob/${sourceCommit}`;

    for (const [name, markdown] of normalizeGeneratedDocs(files, sourceBase, (path) => {
      const file = resolve(CODE, path);
      return file.startsWith(CODE + "/") && existsSync(file) ? readFileSync(file, "utf-8") : undefined;
    })) {
      writeFileSync(resolve(PUBLIC, "docs", name), markdown);
    }
  } finally {
    rmSync(staging, { recursive: true, force: true });
  }

  console.log("Docs build complete.");
}
