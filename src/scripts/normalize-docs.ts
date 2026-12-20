import type { Nodes, Root, RootContent } from "mdast";
import remarkGfm from "remark-gfm";
import remarkParse from "remark-parse";
import remarkStringify from "remark-stringify";
import { unified } from "unified";
import { docsAnchorId } from "../lib/render-docs";

const markdown = unified()
    .use(remarkParse)
    .use(remarkGfm)
    .use(remarkStringify, { bullet: "-", fence: "`" });

function stringify(...children: RootContent[]) {
    return markdown.stringify({ type: "root", children }).trimEnd();
}

function removeRepeatedParagraphs(nodes: RootContent[]) {
    let previousParagraph: string | undefined;
    return nodes.filter((node) => {
        const paragraph = node.type === "paragraph" ? stringify(node) : undefined;
        const repeated = paragraph !== undefined && paragraph === previousParagraph;
        previousParagraph = paragraph;
        return !repeated;
    });
}

function visit(node: Nodes, callback: (node: Nodes) => void) {
    callback(node);
    if ("children" in node) {
        for (const child of node.children) visit(child, callback);
    }
}

function splitSections(children: RootContent[]) {
    const sections: RootContent[][] = [[]];
    for (const node of children) {
        if (node.type === "thematicBreak") sections.push([]);
        else sections[sections.length - 1].push(node);
    }
    return sections.filter((section) => section.length > 0);
}

function sectionAnchorId(node: RootContent | undefined) {
    if (node?.type === "html") return docsAnchorId(node.value);
    if (node?.type === "paragraph") {
        let html = "";
        for (const child of node.children) {
            if (child.type !== "html") return;
            html += child.value;
        }
        return docsAnchorId(html);
    }
}

function sourceLocation(node: RootContent) {
    if (node.type !== "paragraph" || node.children.length !== 1) return;
    const text = node.children[0];
    if (text.type === "text") {
        return /^Defined in (.+):(\d+)$/.exec(text.value);
    }
}

function sameSymbolSource(first: RegExpExecArray, second: RegExpExecArray) {
    if (first[0] === second[0]) return true;

    const firstHeader = /^include\/rocky\/(.+)\.h$/.exec(first[1]);
    const secondHeader = /^include\/rocky\/(.+)\.h$/.exec(second[1]);
    return firstHeader
        ? second[1] === "src/" + firstHeader[1] + ".c"
        : secondHeader !== null && first[1] === "src/" + secondHeader[1] + ".c";
}

function removeRepeatedSymbols(root: Root) {
    const aliases = new Map<string, string>();
    const sectionsByContent = new Map<string, { id: string; source: RegExpExecArray }[]>();
    const output: RootContent[] = [];

    for (let section of splitSections(removeRepeatedParagraphs(root.children))) {
        const [anchor, heading, signature] = section;
        const id = sectionAnchorId(anchor);

        // Match declaration/definition pairs by their signature, source and full
        // content. Generic subheadings like "Parameters" identify no symbol.
        if (id && heading?.type === "heading" && heading.depth === 3 && signature?.type === "code") {
            const nextHeading = section.findIndex((node, index) =>
                index > 1 && node.type === "heading" && node.depth <= 3,
            );
            let end = nextHeading < 0 ? section.length : nextHeading;
            const beforeNext = section[end - 1];
            if (nextHeading > 0 && sectionAnchorId(beforeNext)) end--;

            const body = section.slice(1, end);
            const sourceNode = body.find(sourceLocation);
            const source = sourceNode && sourceLocation(sourceNode);
            if (source && !/\bstatic\b/.test(signature.value)) {
                const key = stringify(...body.filter((node) => node !== sourceNode));
                const candidates = sectionsByContent.get(key) ?? [];
                const retained = candidates.find((candidate) => sameSymbolSource(candidate.source, source));
                if (retained) {
                    if (id !== retained.id) aliases.set(id, retained.id);
                    section = section.slice(end);
                } else {
                    candidates.push({ id, source });
                    sectionsByContent.set(key, candidates);
                }
            }
        }

        if (section.length) {
            if (output.length) output.push({ type: "thematicBreak" });
            output.push(...section);
        }
    }

    root.children = output;
    return aliases;
}

function cleanTables(root: Root) {
    visit(root, (node) => {
        if (node.type !== "table") return;
        const [header, ...rows] = node.children;
        const uniqueRows = new Set<string>();
        node.children = [header, ...rows.filter((row) => {
            while (row.children.length < header.children.length) {
                row.children.push({ type: "tableCell", children: [] });
            }
            for (const cell of row.children) {
                if (!cell.children.length) cell.children.push({ type: "text", value: "—" });
            }

            const key = stringify({ ...node, children: [header, row] });
            if (uniqueRows.has(key)) return false;
            uniqueRows.add(key);
            return true;
        })];
    });
}

export function normalizeGeneratedDocs(files: ReadonlyMap<string, string>, sourceBase?: string): Map<string, string> {
    const docs = new Map(Array.from(files, ([name, source]) => {
        const ast = markdown.parse(source);
        return ["/docs/" + encodeURIComponent(name), { name, ast, aliases: removeRepeatedSymbols(ast) }];
    }));

    const origin = "https://docs.invalid";
    const result = new Map<string, string>();

    for (const [path, { name, ast }] of docs) {
        visit(ast, (node) => {
            if (node.type !== "link" && node.type !== "definition") return;
            if (/^(?:[a-z][a-z0-9+.-]*:|[/\\]{2})/i.test(node.url)) return;

            const target = new URL(node.url, origin + path);
            if (target.origin !== origin) return;
            const targetDoc = docs.get(target.pathname) ?? docs.get(target.pathname + ".md");
            if (!targetDoc) return;

            const fragment = target.hash.slice(1);
            const alias = targetDoc.aliases.get(fragment);
            if (node.url.startsWith("#")) {
                if (alias) node.url = "#" + alias;
                return;
            }

            const route = "/docs/" + encodeURIComponent(targetDoc.name.slice(0, -3));
            node.url = route + target.search + (alias ? "#" + alias : target.hash);
        });

        cleanTables(ast);
        if (sourceBase) {
            visit(ast, (node) => {
                if (node.type !== "paragraph") return;
                const location = sourceLocation(node);
                if (!location) return;

                const [, file, line] = location;
                const segments = file.split("/");
                if (segments.some((part) => !part || part === "." || part === "..")) return;

                const path = segments.map(encodeURIComponent).join("/");
                node.children = [
                    { type: "text", value: "Defined in " },
                    {
                        type: "link",
                        url: `${sourceBase}/${path}#L${line}`,
                        children: [{ type: "text", value: `${file}:${line}` }],
                    },
                ];
            });
        }
        result.set(name, markdown.stringify(ast));
    }

    return result;
}
