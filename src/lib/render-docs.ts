import { micromark } from "micromark";
import { gfm, gfmHtml } from "micromark-extension-gfm";

export function docsAnchorId(html: string): string | undefined {
    return /^<a id="([a-z0-9_-]+)"><\/a>$/.exec(html.trim())?.[1];
}

function slugify(content: string) {
    return content
        .replace(/<[^>]*>/g, "")
        .replace(/&amp;/g, "&")
        .replace(/&(?:lt|gt|quot|#39);/g, "")
        .trim()
        .toLowerCase()
        .replace(/[^\w -]+/g, "")
        .replace(/\s+/g, "-")
        .replace(/-+/g, "-")
        .replace(/^-|-$/g, "");
}

export interface DocsHeading {
    id: string;
    level: number;
    text: string;
}

const headingEntities: Record<string, string> = {
    "&amp;": "&",
    "&lt;": "<",
    "&gt;": ">",
    "&quot;": '"',
    "&#39;": "'",
};

export function renderDocsArticle(markdown: string) {
    const headings: DocsHeading[] = [];
    const anchorIds = new Set<string>();
    const html = micromark(markdown, {
        extensions: [gfm()],
        htmlExtensions: [gfmHtml()],
    }).replace(
        /^<p>&lt;a id=&quot;([a-z0-9_-]+)&quot;&gt;&lt;\/a&gt;<\/p>$/gm,
        (_, id: string) => {
            // Micromark escapes raw HTML. Restore only standalone Moxygen anchors.
            if (anchorIds.has(id)) return "";
            anchorIds.add(id);
            return '<a id="' + id + '"></a>';
        },
    );

    const usedIds = new Set(anchorIds);
    const articleHtml = html.replace(
        /(?:<a id="([a-z0-9_-]+)"><\/a>\s*)?<h([1-6])>(.*?)<\/h\2>/gs,
        (_, explicitId: string | undefined, level: string, content: string) => {
            const base = slugify(content) || "section";
            let id = explicitId ?? base;
            if (!explicitId) {
                for (let suffix = 1; usedIds.has(id); suffix++) {
                    id = base + "-" + suffix;
                }
                usedIds.add(id);
            }
            const text = content
                .replace(/<[^>]*>/g, "")
                .replace(/&(?:amp|lt|gt|quot|#39);/g, (entity) => headingEntities[entity])
                .trim();
            headings.push({ id, level: Number(level), text: text || id });
            return "<h" + level + ' id="' + id + '">' + content + "</h" + level + ">";
        },
    );
    const sourceLinks = articleHtml.replace(
        /(<p>Defined in <a href="https:\/\/github\.com\/skadewdl3\/rocky\/blob\/[^"<>]+")>/g,
        '$1 target="_blank" rel="noopener noreferrer">',
    );
    return { html: sourceLinks, headings };
}

export function renderDocsMarkdown(markdown: string): string {
    return renderDocsArticle(markdown).html;
}
