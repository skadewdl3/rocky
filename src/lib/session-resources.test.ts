import { describe, expect, test } from "bun:test";
import { parseSessionResources } from "./session-resources";

const site = new URL("https://rocky.example/sessions-and-resources");

describe("sessions and resources manifest", () => {
    test("orders sessions by title number and keeps other resources in their original order", () => {
        const resources = parseSessionResources({
            "/10-tenth": { title: "10 - Tenth session" },
            "/3-compiler-readiness": { title: "5 - Recap and LLVM IR Code Generation" },
            "/grammar": { title: "Rocky Language Grammar" },
            "/3-tokenization-and-parsing": { title: "3 - Tokenization and Parsing", pdf: false },
            "/4-type-checking": { title: "4 - Type Checking", pdf: false },
            "/helpful-resources": { title: "Helpful Resources" },
        }, site);

        expect(resources.map(({ slug }) => slug)).toEqual([
            "3-tokenization-and-parsing",
            "4-type-checking",
            "3-compiler-readiness",
            "10-tenth",
            "grammar",
            "helpful-resources",
        ]);
    });

    test("preserves Typst deck metadata and builds a canonical resource link", () => {
        const [deck] = parseSessionResources({
            "/1-community-kickoff": {
                title: "Community Kickoff",
                description: "Project kickoff.",
                date: "2026-04-24",
                video: "https://youtu.be/PTuZAYmh-us",
            },
        }, site);

        expect(deck).toEqual({
            slug: "1-community-kickoff",
            href: "/sessions-and-resources/1-community-kickoff",
            pdfHref: "/1-community-kickoff.pdf",
            title: "Community Kickoff",
            description: "Project kickoff.",
            date: { label: "Apr 24, 2026", datetime: "2026-04-24" },
            recording: {
                href: "https://youtu.be/PTuZAYmh-us",
                embedHref: "https://www.youtube-nocookie.com/embed/PTuZAYmh-us?autoplay=1",
            },
        });
    });

    test("keeps recording-only sessions without inventing a PDF link", () => {
        const [session, deck] = parseSessionResources({
            "/3-tokenization-and-parsing": {
                title: "Tokenization and Parsing",
                pdf: false,
                video: "https://youtu.be/n9zsOFdy0GU",
            },
            "/grammar": { title: "Rocky Language Grammar" },
        }, site);

        expect(session.href).toBe("/sessions-and-resources/3-tokenization-and-parsing");
        expect(session.pdfHref).toBeUndefined();
        expect(session.recording?.embedHref).toContain("/embed/n9zsOFdy0GU");
        expect(deck.pdfHref).toBe("/grammar.pdf");
        expect(deck.recording).toBeUndefined();
    });

    test("only embeds recognized YouTube URLs and leaves other links available", () => {
        const [watch, other, direct, invalid] = parseSessionResources({
            "/watch": { video: "https://www.youtube.com/watch?v=PTuZAYmh-us" },
            "/other": { video: "https://video.example/watch?v=PTuZAYmh-us" },
            "/direct": { video: "/recording.webm" },
            "/invalid": { video: "mailto:recordings@rocky.example" },
            "/nested/path": { title: "Not a generated deck" },
        }, site);

        expect(watch.recording?.embedHref).toContain("/embed/PTuZAYmh-us");
        expect(other.recording?.href).toBe("https://video.example/watch?v=PTuZAYmh-us");
        expect(other.recording?.embedHref).toBeUndefined();
        expect(direct.recording?.isVideoFile).toBe(true);
        expect(invalid.recording).toBeUndefined();
        expect(parseSessionResources(null, site)).toEqual([]);
        expect(parseSessionResources({ "/nested/path": { title: "Invalid key" } }, site)).toEqual([]);
    });
});
