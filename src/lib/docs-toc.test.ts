import { expect, test } from "bun:test";
import { findActiveHeading } from "./docs-toc";

test("selects a short final section at the bottom even when it never reaches the reading line", () => {
    const headings = [200, 1138, 1230];
    const viewport = { scrollTop: 1048, clientHeight: 620, scrollHeight: 1670 };
    const getTop = (heading: number) => heading - viewport.scrollTop;

    expect(findActiveHeading(headings, getTop, viewport)).toBe(1138);

    viewport.scrollTop = 1049.5;
    expect(getTop(headings[2])).toBeGreaterThan(112);
    expect(findActiveHeading(headings, getTop, viewport)).toBe(1230);
});

test("ignores the bottom rule when the page has no scrollable content", () => {
    const viewport = { scrollTop: 0, clientHeight: 600, scrollHeight: 600 };
    expect(findActiveHeading([40, 280], (top) => top, viewport)).toBe(40);
});
