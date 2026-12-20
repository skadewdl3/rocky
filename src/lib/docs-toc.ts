interface ScrollPosition {
    scrollTop: number;
    clientHeight: number;
    scrollHeight: number;
}

export function findActiveHeading<T>(
    headings: readonly T[],
    getTop: (heading: T) => number,
    { scrollTop, clientHeight, scrollHeight }: ScrollPosition,
): T | undefined {
    const maxScroll = scrollHeight - clientHeight;
    // Allow for fractional scroll positions at the bottom of a scrollable page.
    if (maxScroll > 0 && scrollTop > 0 && scrollTop >= maxScroll - 1) {
        return headings.at(-1);
    }

    // Headings are in document order. Find the last one above the reading line.
    const readingLine = 112;
    let first = 0;
    let end = headings.length;
    while (first < end) {
        const middle = Math.floor((first + end) / 2);
        if (getTop(headings[middle]) <= readingLine) first = middle + 1;
        else end = middle;
    }
    return headings[Math.max(0, first - 1)];
}
