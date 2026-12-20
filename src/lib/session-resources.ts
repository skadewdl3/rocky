interface Recording {
    href: string;
    embedHref?: string;
    isVideoFile?: boolean;
}

export interface SessionResource {
    slug: string;
    href: string;
    pdfHref?: string;
    title: string;
    description?: string;
    date?: { label: string; datetime?: string };
    recording?: Recording;
}

const dateFormat = new Intl.DateTimeFormat("en", { dateStyle: "medium", timeZone: "UTC" });

function formatResourceDate(value: unknown): SessionResource["date"] {
    if (typeof value !== "string" || !value.trim()) return;
    const label = value.trim();
    if (/^\d{4}-\d{2}-\d{2}$/.test(label)) {
        const date = new Date(label + "T00:00:00Z");
        if (Number.isFinite(date.valueOf()) && date.toISOString().slice(0, 10) === label) {
            return { label: dateFormat.format(date), datetime: label };
        }
    }
    return { label };
}

function parseRecording(value: unknown, pageUrl: URL): Recording | undefined {
    if (typeof value !== "string" || !value.trim()) return;

    let url: URL;
    try {
        url = new URL(value, pageUrl);
    } catch {
        return;
    }
    if (url.protocol !== "https:" && url.protocol !== "http:") return;

    const segments = url.pathname.split("/").filter(Boolean);
    let videoId: string | null | undefined;
    if (url.hostname === "youtu.be") {
        videoId = segments[0];
    } else if (["youtube.com", "www.youtube.com", "m.youtube.com", "www.youtube-nocookie.com"].includes(url.hostname)) {
        if (segments[0] === "watch") videoId = url.searchParams.get("v");
        if (["embed", "shorts", "live"].includes(segments[0])) videoId = segments[1];
    }

    if (videoId && /^[A-Za-z0-9_-]{11}$/.test(videoId)) {
        return {
            href: url.href,
            embedHref: "https://www.youtube-nocookie.com/embed/" + videoId + "?autoplay=1",
        };
    }

    return {
        href: url.href,
        isVideoFile: /\.(mp4|webm|ogv)$/i.test(url.pathname),
    };
}

function sessionNumber(title: string): number {
    const match = /^(\d+)\s*-/.exec(title);
    return match ? Number(match[1]) : Number.MAX_SAFE_INTEGER;
}

export function parseSessionResources(manifest: unknown, pageUrl: URL): SessionResource[] {
    if (!manifest || typeof manifest !== "object" || Array.isArray(manifest)) return [];

    const resources: SessionResource[] = [];
    for (const [key, value] of Object.entries(manifest)) {
        if (!/^\/[^/]+$/.test(key) || !value || typeof value !== "object" || Array.isArray(value)) continue;
        const slug = key.slice(1);
        if (slug === "." || slug === "..") continue;
        const path = encodeURIComponent(slug);
        const meta = value as Record<string, unknown>;
        const title = typeof meta.title === "string" ? meta.title.trim() : "";
        resources.push({
            slug,
            href: "/sessions-and-resources/" + path,
            pdfHref: meta.pdf === false ? undefined : "/" + path + ".pdf",
            title: title || slug.replace(/[-_]+/g, " "),
            description: typeof meta.description === "string" ? meta.description.trim() : undefined,
            date: formatResourceDate(meta.date),
            recording: parseRecording(meta.video, pageUrl),
        });
    }
    // A deck's folder name can differ from the session number in its title.
    return resources.sort((a, b) => sessionNumber(a.title) - sessionNumber(b.title));
}

export async function loadSessionResources(pageUrl: URL): Promise<SessionResource[]> {
    try {
        const response = await fetch(new URL("/slides.json", pageUrl));
        return response.ok ? parseSessionResources(await response.json(), pageUrl) : [];
    } catch {
        return [];
    }
}
