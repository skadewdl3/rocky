import { describe, expect, test } from "bun:test";
import { highlightDocsCode } from "../lib/highlight-docs";
import { renderDocsMarkdown } from "../lib/render-docs";
import { normalizeGeneratedDocs } from "./normalize-docs";

describe("generated API docs", () => {
    test("removes consecutive repeated prose while retaining other paragraphs", () => {
        const input = [
            "# Module", "", "Repeated.", "", "Repeated.   ", "", "Repeated.", "",
            "## Other section", "", "Repeated.", "",
            "[Same text](./one)", "", "[Same text](./two)",
        ].join("\n");
        const docs = normalizeGeneratedDocs(new Map([["api.md", input]]));
        const html = renderDocsMarkdown(docs.get("api.md")!);

        expect(html.match(/<p>Repeated\.<\/p>/g)).toHaveLength(2);
        expect(html).toContain('href="./one"');
        expect(html).toContain('href="./two"');
    });

    test("retains overloads and retargets links to removed declaration duplicates", () => {
        const symbol = (id: string, signature: string, location: string) => [
            '<a id="' + id + '"></a>', "", "### run", "", "```cpp", signature, "```",
            "", "Defined in " + location, "", "Runs the compiler.",
        ].join("\n");
        const module = [
            "# Module", "",
            "| Name | Description |",
            "| --- | --- |",
            "| [run](#run) | |",
            "| [run](#run-1) | |",
            "| [run](#run-2) | Other signature |",
            "",
            "---", "", symbol("run", "int run()", "include/rocky/example.h:1"),
            "", "---", "", symbol("run-1", "int run()", "src/example.c:5"),
            "", "## More", "", "Keep this section.",
            "", "---", "", symbol("run-2", "int run(int opt)", "src/example.c:10"),
        ].join("\n");

        const sourceBase = "https://github.com/skadewdl3/rocky/blob/test-commit";
        const docs = normalizeGeneratedDocs(new Map([
            ["Example.md", module],
            ["api.md", [
                "[Example](Example.md?view=full#run-1)",
                "[reference][example]",
                "[external](https://elsewhere.example/docs/Example.md#run-1)",
                "[missing](Missing.md#run-1)",
                "", "[example]: /docs/Example.md#run-1",
            ].join("\n")],
        ]), sourceBase);
        const html = renderDocsMarkdown(docs.get("Example.md")!);
        const index = renderDocsMarkdown(docs.get("api.md")!);

        expect(html).toContain('<h3 id="run">run</h3>');
        expect(html).toContain('<h3 id="run-2">run</h3>');
        expect(html).not.toContain('id="run-1"');
        expect(html).toContain('<td>—</td>');
        expect(html.match(/href="#run"/g)).toHaveLength(1);
        expect(html).toContain("Keep this section.");
        expect(html).toContain('href="' + sourceBase + '/include/rocky/example.h#L1"');
        expect(html).toContain('href="' + sourceBase + '/src/example.c#L10"');
        expect(html).not.toContain(sourceBase + '/src/example.c#L5');
        expect(index).toContain('href="/docs/Example?view=full#run"');
        expect(index).toContain('href="/docs/Example#run"');
        expect(index).toContain('href="https://elsewhere.example/docs/Example.md#run-1"');
        expect(index).toContain('href="Missing.md#run-1"');
    });

    test("renders explicit generated IDs and escapes other raw HTML", () => {
        const html = renderDocsMarkdown([
            '<a id="debugsubmodule"></a>', "", "# Debug Submodule", "",
            '<a id="plain" onclick="example()"></a>', "",
            "## A heading", "", "## A heading",
        ].join("\n"));

        expect(html).toContain('<h1 id="debugsubmodule">Debug Submodule</h1>');
        expect(html).not.toContain('<a id="plain"');
        expect(html).toContain("&lt;a");
        expect(html).toContain('<h2 id="a-heading-1">A heading</h2>');
    });

    test("highlights Moxygen C signatures in both themes and preserves literal code", async () => {
        const source = [
            "# Example", "", "~~~cpp", "int run(void); /* <tag> &lt; */", "~~~",
            "", "~~~text", "Plain text", "~~~",
        ].join("\n");
        const html = await highlightDocsCode(renderDocsMarkdown(source));

        expect(html).toContain('class="shiki shiki-themes github-light github-dark"');
        expect(html).toContain("color:light-dark(");
        expect(html).toMatch(/(?:&lt;|&#x3c;)tag(?:>|&gt;) (?:&amp;|&#x26;)lt;/i);
        expect(html).toContain('<pre><code class="language-text">Plain text');
        expect(html).toContain('<h1 id="example">Example</h1>');
    });
});

test("cleans anonymous C type names and opens source links in a new tab", () => {
    const files = new Map([["Example.md", "| Type | Name |\n| --- | --- |\n| `struct Expr::@123::@456` | value |\n\n```cpp\nstruct Expr::@123::@456 value\n```\n\nDefined in include/rocky/ast.h:4\n"]]);
    const normalized = normalizeGeneratedDocs(files, "https://github.com/skadewdl3/rocky/blob/abc", () => "struct Expr {\n  struct {\n    int field;\n  } value;\n};\n").get("Example.md")!;
    const html = renderDocsMarkdown(normalized);
    expect(html).toContain("struct { … }");
    expect(html).toContain("int field;");
    expect(html).not.toContain("@123");
    expect(html).toContain('target="_blank" rel="noopener noreferrer"');
});

test("renders C headings and pipe operators in generated tables", () => {
    const input = [
        "## Classes", "", "## Class Definitions", "",
        "| Name | Description |", "| --- | --- |",
        "| `TOKEN_PIPE` | Source token `|`. |",
        "| `TOKEN_PIPEPIPE` | Source token `||`. |", "",
        "```c", "| `|`", "```",
    ].join("\n");
    const output = normalizeGeneratedDocs(new Map([["Lexer.md", input]])).get("Lexer.md")!;
    const html = renderDocsMarkdown(output);
    expect(html).toContain("<h2 id=\"data-structures\">Data Structures</h2>");
    expect(html).toContain("Data Structure Definitions</h2>");
    expect(html).toContain("Source token <code>|</code>.");
    expect(html).toContain("Source token <code>||</code>.");
    expect(html).toContain("| `|`");
});
