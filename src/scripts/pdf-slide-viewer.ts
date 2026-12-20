import { AnnotationMode, getDocument, GlobalWorkerOptions } from "pdfjs-dist";
import { EventBus, LinkTarget, PDFLinkService, PDFSinglePageViewer } from "pdfjs-dist/web/pdf_viewer.mjs";
import workerUrl from "pdfjs-dist/build/pdf.worker.min.mjs?url";

GlobalWorkerOptions.workerSrc = workerUrl;

export async function mountPdfSlideViewer(root: HTMLElement) {
    const stage = root.querySelector<HTMLElement>("[data-slide-stage]");
    const viewport = root.querySelector<HTMLDivElement>("[data-slide-viewport]");
    const pages = root.querySelector<HTMLDivElement>("[data-slide-pages]");
    const status = root.querySelector<HTMLElement>("[data-slide-status]");
    const count = root.querySelector<HTMLOutputElement>("[data-slide-page]");
    const previous = root.querySelector<HTMLButtonElement>("[data-slide-prev]");
    const next = root.querySelector<HTMLButtonElement>("[data-slide-next]");
    const url = root.dataset.pdfUrl;
    if (!stage || !viewport || !pages || !status || !count || !previous || !next || !url) {
        throw new Error("Missing slide reader elements");
    }

    const eventBus = new EventBus();
    const linkService = new PDFLinkService({
        eventBus,
        externalLinkTarget: LinkTarget.BLANK,
        externalLinkRel: "noopener noreferrer",
        ignoreDestinationZoom: true,
    });
    const viewer = new PDFSinglePageViewer({
        container: viewport,
        viewer: pages,
        eventBus,
        linkService,
        annotationMode: AnnotationMode.ENABLE,
        removePageBorders: true,
    });
    linkService.setViewer(viewer);

    const requestedPage = Number(new URL(location.href).searchParams.get("page"));
    let initialized = false;
    let stageWidth = stage.clientWidth;
    let fittedPage: number | undefined;

    const fitSlide = () => {
        const pageNumber = viewer.currentPageNumber;
        const pageView = viewer.getPageView(pageNumber - 1);
        if (pageView?.pdfPage && fittedPage !== pageNumber) {
            const { width, height } = pageView.viewport;
            stage.style.setProperty("--slide-aspect", String(width / height));
            fittedPage = pageNumber;
        }
        viewer.currentScaleValue = "page-width";
    };

    const updateControls = () => {
        const page = viewer.currentPageNumber;
        count.value = "Page " + page + " of " + viewer.pagesCount;
        previous.disabled = page <= 1;
        next.disabled = page >= viewer.pagesCount;

        const currentUrl = new URL(location.href);
        if (page === 1) currentUrl.searchParams.delete("page");
        else currentUrl.searchParams.set("page", String(page));
        if (currentUrl.href !== location.href) history.replaceState(history.state, "", currentUrl);
    };

    eventBus.on("pagesinit", () => {
        const firstPage = Number.isSafeInteger(requestedPage) && requestedPage > 0
            ? Math.min(requestedPage, viewer.pagesCount)
            : 1;
        viewer.currentPageNumber = firstPage;
        fitSlide();
        initialized = true;
        updateControls();
    });

    eventBus.on("pagechanging", () => {
        if (!initialized) return;
        fitSlide();
        updateControls();
    });

    eventBus.on("pagerendered", ({ pageNumber, error }: { pageNumber: number; error?: unknown }) => {
        if (pageNumber !== viewer.currentPageNumber) return;
        // A page loaded on demand gets its real dimensions on its first render.
        if (!error && fittedPage !== pageNumber) fitSlide();
        status.hidden = !error;
        if (error) status.textContent = "Could not render this slide. Use Download PDF to open the original.";
    });

    previous.addEventListener("click", () => viewer.previousPage());
    next.addEventListener("click", () => viewer.nextPage());
    viewport.addEventListener("keydown", (event) => {
        if (event.target !== viewport || event.altKey || event.ctrlKey || event.metaKey || event.shiftKey) return;
        if (!initialized || (event.key !== "ArrowLeft" && event.key !== "ArrowRight")) return;
        event.preventDefault();
        if (event.key === "ArrowLeft") viewer.previousPage();
        else viewer.nextPage();
    });

    // A scrollbar inside the viewport must not trigger another fit.
    new ResizeObserver(() => {
        const width = stage.clientWidth;
        if (width === stageWidth) return;
        stageWidth = width;
        if (initialized) fitSlide();
    }).observe(stage);

    const pdf = await getDocument({ url, useWasm: false }).promise;
    viewer.setDocument(pdf);
    linkService.setDocument(pdf);
    await viewer.firstPagePromise;
}
