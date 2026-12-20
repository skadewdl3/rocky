# Rocky docs

## Setup

Use x86-64 Linux or WSL with Bun 1.x (1.3.13 or later), Git, curl, tar, and xz.

```sh
git clone --branch docs --single-branch https://github.com/skadewdl3/rocky.git
cd rocky
bun install --frozen-lockfile
```

## Local development

Generate the docs and slides before starting the dev server. Run `bun run prebuild` again to refresh the generated content.

```sh
bun run prebuild
bun --bun run dev
```

Open the local URL printed by Astro.

## Build and preview

The build regenerates the docs and slides before building the site.

```sh
bun --bun run build
bun --bun run preview
```

## Tests

```sh
bun test ./src
```
