import { createHighlighterCore } from "shiki/core";
import { createJavaScriptRegexEngine } from "shiki/engine/javascript";

const highlighter = createHighlighterCore({
    langs: [import("shiki/langs/c.mjs")],
    themes: [
        import("shiki/themes/github-light.mjs"),
        import("shiki/themes/github-dark.mjs"),
    ],
    engine: createJavaScriptRegexEngine(),
});

const entities: Record<string, string> = {
    "&amp;": "&",
    "&lt;": "<",
    "&gt;": ">",
    "&quot;": '"',
    "&#39;": "'",
};

export async function highlightDocsCode(html: string) {
    const shiki = await highlighter;

    // Moxygen tags generated C signatures as cpp. Micromark has escaped the code text.
    return html.replace(
        /<pre><code class="language-(?:c|cpp)">([^<]*)<\/code><\/pre>/g,
        (_, encoded: string) => {
            const code = encoded
                .replace(/&(?:amp|lt|gt|quot|#39);/g, (entity) => entities[entity])
                .replace(/\r?\n$/, "");

            return shiki.codeToHtml(code, {
                lang: "c",
                themes: { light: "github-light", dark: "github-dark" },
                defaultColor: "light-dark()",
            });
        },
    );
}
