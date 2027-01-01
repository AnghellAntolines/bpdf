// Benchmark de generación PDF con libharu original (C) frente a bpdf (Blood).
// Compilación: ver `bench/build_bench.sh`.
// Uso: libharu_bench <salida.pdf> [paginas=50] [reps=1] [comprimir=1] [modo=cjk|latin|images|fonts|extras|encrypt]

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/stat.h>
#include "hpdf.h"

static void quiet_error_handler(HPDF_STATUS error_no, HPDF_STATUS detail_no, void *user_data) {
    (void)error_no; (void)detail_no; (void)user_data;
}

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

#define CHECK(expr) do { \
    HPDF_STATUS _st = (expr); \
    if (_st != HPDF_OK) { \
        fprintf(stderr, "libharu error in %s: status=0x%x (line %d)\n", #expr, (unsigned)_st, __LINE__); \
        HPDF_Free(pdf); \
        return 1; \
    } \
} while (0)

#define CHECK_PTR(expr, what) do { \
    if ((expr) == NULL) { \
        fprintf(stderr, "libharu NULL in %s: %s (line %d)\n", #expr, what, __LINE__); \
        HPDF_Free(pdf); \
        return 1; \
    } \
} while (0)

static const unsigned char JP_SJIS[] = {
    0x93, 0xFA, 0x96, 0x7B, 0x8C, 0xEA, 0x83, 0x65, 0x83, 0x58, 0x83, 0x67,
    0x81, 0x46, 0x82, 0xB1, 0x82, 0xF1, 0x82, 0xC9, 0x82, 0xBF, 0x82, 0xCD,
    0x90, 0xA2, 0x8A, 0x45, 0x81, 0x42, 0x00
};
static const unsigned char KR_UHC[] = {
    0xC7, 0xD1, 0xB1, 0xB9, 0xBE, 0xEE, 0x20, 0xC5, 0xD7, 0xBD, 0xBA, 0xC6,
    0xAE, 0x20, 0xBE, 0xC8, 0xB3, 0xE7, 0xC7, 0xCF, 0xBC, 0xBC, 0xBF, 0xE4, 0x00
};
static const unsigned char CNS_GBK[] = {
    0xBC, 0xF2, 0xCC, 0xE5, 0xD6, 0xD0, 0xCE, 0xC4, 0xB2, 0xE2, 0xCA, 0xD4,
    0xA3, 0xBA, 0xC4, 0xE3, 0xBA, 0xC3, 0xCA, 0xC0, 0xBD, 0xE7, 0xA3, 0xA1, 0x00
};
static const unsigned char CNT_B5[] = {
    0xC1, 0x63, 0xC5, 0xE9, 0xA4, 0xA4, 0xA4, 0xE5, 0xB4, 0xFA, 0xB8, 0xD5,
    0xA1, 0x47, 0xA7, 0x41, 0xA6, 0x6E, 0xA5, 0x40, 0xAC, 0xC9, 0xA1, 0x49, 0x00
};

static const char *PNG_FILES[5] = {
    "upstream/libharu/demo/pngsuite/basn2c08.png",
    "upstream/libharu/demo/pngsuite/basn6a08.png",
    "upstream/libharu/demo/pngsuite/basn3p04.png",
    "upstream/libharu/demo/pngsuite/basn2c16.png",
    "upstream/libharu/demo/pngsuite/basn0g08.png",
};

static int mode_is(const char *mode, const char *name) {
    return strcmp(mode, name) == 0;
}

static int build_latin(HPDF_Doc pdf, int pages, HPDF_Font f_helv, HPDF_Font f_times,
                       HPDF_Font f_cour, const char *title_prefix) {
    for (int p = 0; p < pages; p++) {
        HPDF_Page page = HPDF_AddPage(pdf);
        CHECK_PTR(page, "HPDF_AddPage");
        HPDF_Page_SetHeight(page, 842);
        HPDF_Page_SetWidth(page, 595);
        CHECK(HPDF_Page_BeginText(page));
        char hdr[128];
        snprintf(hdr, sizeof(hdr), "%s %d - bpdf benchmark", title_prefix, p + 1);
        CHECK(HPDF_Page_SetFontAndSize(page, f_helv, 14));
        CHECK(HPDF_Page_TextOut(page, 40, 800, hdr));
        for (int line = 0; line < 40; line++) {
            char buf[160];
            snprintf(buf, sizeof(buf),
                "Line %d: The quick brown fox jumps over the lazy dog 0123456789.", line + 1);
            float y = 770 - line * 18;
            if ((line % 3) == 0) CHECK(HPDF_Page_SetFontAndSize(page, f_helv, 11));
            else if ((line % 3) == 1) CHECK(HPDF_Page_SetFontAndSize(page, f_times, 11));
            else CHECK(HPDF_Page_SetFontAndSize(page, f_cour, 11));
            CHECK(HPDF_Page_TextOut(page, 40, y, buf));
        }
        CHECK(HPDF_Page_EndText(page));
    }
    return 0;
}

static int build_once(const char *out_path, int pages, int compress, const char *mode) {
    HPDF_Doc pdf = HPDF_New(quiet_error_handler, NULL);
    if (!pdf) {
        fprintf(stderr, "HPDF_New failed\n");
        return 1;
    }
    if (compress) {
        CHECK(HPDF_SetCompressionMode(pdf, HPDF_COMP_ALL));
    }
    char title[128];
    snprintf(title, sizeof(title), "bpdf %s benchmark", mode);
    CHECK(HPDF_SetInfoAttr(pdf, HPDF_INFO_TITLE, title));

    if (mode_is(mode, "cjk")) {
        CHECK(HPDF_UseJPFonts(pdf));
        CHECK(HPDF_UseJPEncodings(pdf));
        CHECK(HPDF_UseKRFonts(pdf));
        CHECK(HPDF_UseKREncodings(pdf));
        CHECK(HPDF_UseCNSFonts(pdf));
        CHECK(HPDF_UseCNSEncodings(pdf));
        CHECK(HPDF_UseCNTFonts(pdf));
        CHECK(HPDF_UseCNTEncodings(pdf));
        HPDF_Font f_hdr = HPDF_GetFont(pdf, "Helvetica-Bold", "WinAnsiEncoding");
        HPDF_Font f_jp = HPDF_GetFont(pdf, "MS-Mincho", "90ms-RKSJ-H");
        HPDF_Font f_jp_v = HPDF_GetFont(pdf, "MS-Mincho", "90ms-RKSJ-V");
        HPDF_Font f_kr = HPDF_GetFont(pdf, "Batang", "KSCms-UHC-H");
        HPDF_Font f_cns = HPDF_GetFont(pdf, "SimSun", "GBK-EUC-H");
        HPDF_Font f_cnt = HPDF_GetFont(pdf, "MingLiU", "ETen-B5-H");
        if (!f_hdr || !f_jp || !f_jp_v || !f_kr || !f_cns || !f_cnt) {
            fprintf(stderr, "Failed to obtain CJK fonts\n");
            HPDF_Free(pdf);
            return 1;
        }
        for (int p = 0; p < pages; p++) {
            HPDF_Page page = HPDF_AddPage(pdf);
            CHECK_PTR(page, "HPDF_AddPage");
            HPDF_Page_SetHeight(page, 842);
            HPDF_Page_SetWidth(page, 595);
            CHECK(HPDF_Page_BeginText(page));
            char hdr[128];
            snprintf(hdr, sizeof(hdr), "Page %d - bpdf benchmark", p + 1);
            CHECK(HPDF_Page_SetFontAndSize(page, f_hdr, 14));
            CHECK(HPDF_Page_TextOut(page, 40, 800, hdr));
            for (int line = 0; line < 4; line++) {
                float y = 760 - line * 95;
                CHECK(HPDF_Page_SetFontAndSize(page, f_jp, 16));
                CHECK(HPDF_Page_TextOut(page, 40, y, (const char *)JP_SJIS));
                CHECK(HPDF_Page_SetFontAndSize(page, f_kr, 15));
                CHECK(HPDF_Page_TextOut(page, 40, y - 22, (const char *)KR_UHC));
                CHECK(HPDF_Page_SetFontAndSize(page, f_cns, 15));
                CHECK(HPDF_Page_TextOut(page, 40, y - 44, (const char *)CNS_GBK));
                CHECK(HPDF_Page_SetFontAndSize(page, f_cnt, 15));
                CHECK(HPDF_Page_TextOut(page, 40, y - 66, (const char *)CNT_B5));
                CHECK(HPDF_Page_SetFontAndSize(page, f_jp_v, 12));
                CHECK(HPDF_Page_TextOut(page, 520, y, (const char *)JP_SJIS));
            }
            CHECK(HPDF_Page_EndText(page));
        }
    } else if (mode_is(mode, "latin")) {
        HPDF_Font f_helv = HPDF_GetFont(pdf, "Helvetica", "WinAnsiEncoding");
        HPDF_Font f_times = HPDF_GetFont(pdf, "Times-Roman", "WinAnsiEncoding");
        HPDF_Font f_cour = HPDF_GetFont(pdf, "Courier", "WinAnsiEncoding");
        if (!f_helv || !f_times || !f_cour) {
            fprintf(stderr, "Failed to obtain Latin fonts\n");
            HPDF_Free(pdf);
            return 1;
        }
        if (build_latin(pdf, pages, f_helv, f_times, f_cour, "Page") != 0) {
            HPDF_Free(pdf);
            return 1;
        }
    } else if (mode_is(mode, "images")) {
        HPDF_Image imgs[9];
        int n_imgs = 0;
        for (int i = 0; i < 5; i++) {
            imgs[n_imgs] = HPDF_LoadPngImageFromFile(pdf, PNG_FILES[i]);
            CHECK_PTR(imgs[n_imgs], "load PNG");
            n_imgs++;
        }
        imgs[n_imgs++] = HPDF_LoadJpegImageFromFile(pdf, "upstream/libharu/demo/images/rgb.jpg");
        CHECK_PTR(imgs[n_imgs - 1], "load JPEG rgb");
        imgs[n_imgs++] = HPDF_LoadJpegImageFromFile(pdf, "upstream/libharu/demo/images/gray.jpg");
        CHECK_PTR(imgs[n_imgs - 1], "load JPEG gray");
        imgs[n_imgs++] = HPDF_LoadRawImageFromFile(pdf,
            "upstream/libharu/demo/rawimage/32_32_rgb.dat", 32, 32, HPDF_CS_DEVICE_RGB);
        CHECK_PTR(imgs[n_imgs - 1], "load raw RGB");
        imgs[n_imgs++] = HPDF_LoadRawImageFromFile(pdf,
            "upstream/libharu/demo/rawimage/32_32_gray.dat", 32, 32, HPDF_CS_DEVICE_GRAY);
        CHECK_PTR(imgs[n_imgs - 1], "load raw Gray");
        for (int p = 0; p < pages; p++) {
            HPDF_Page page = HPDF_AddPage(pdf);
            CHECK_PTR(page, "HPDF_AddPage");
            HPDF_Page_SetHeight(page, 842);
            HPDF_Page_SetWidth(page, 595);
            for (int i = 0; i < n_imgs; i++) {
                float x = 40 + (i % 3) * 170;
                float y = 650 - (i / 3) * 170;
                CHECK(HPDF_Page_DrawImage(page, imgs[i], x, y, 148, 148));
            }
        }
    } else if (mode_is(mode, "fonts")) {
        const char *ttf_name = HPDF_LoadTTFontFromFile(pdf,
            "upstream/libharu/demo/ttfont/PenguinAttack.ttf", HPDF_TRUE);
        if (!ttf_name) {
            fprintf(stderr, "Failed to load TTF\n");
            HPDF_Free(pdf);
            return 1;
        }
        const char *t1_name = HPDF_LoadType1FontFromFile(pdf,
            "upstream/libharu/demo/type1/a010013l.afm",
            "upstream/libharu/demo/type1/a010013l.pfb");
        if (!t1_name) {
            fprintf(stderr, "Failed to load Type1\n");
            HPDF_Free(pdf);
            return 1;
        }
        HPDF_Font f_ttf = HPDF_GetFont(pdf, ttf_name, "WinAnsiEncoding");
        HPDF_Font f_t1 = HPDF_GetFont(pdf, t1_name, "WinAnsiEncoding");
        if (!f_ttf || !f_t1) {
            fprintf(stderr, "Failed to obtain embedded fonts\n");
            HPDF_Free(pdf);
            return 1;
        }
        for (int p = 0; p < pages; p++) {
            HPDF_Page page = HPDF_AddPage(pdf);
            CHECK_PTR(page, "HPDF_AddPage");
            HPDF_Page_SetHeight(page, 842);
            HPDF_Page_SetWidth(page, 595);
            CHECK(HPDF_Page_BeginText(page));
            for (int line = 0; line < 30; line++) {
                char buf[160];
                float y = 790 - line * 25;
                if ((line % 2) == 0) {
                    snprintf(buf, sizeof(buf),
                        "TTF Line %d: PenguinAttack 0123456789 ABCDEFGHIJKLMNOPQRSTUVWXYZ", line + 1);
                    CHECK(HPDF_Page_SetFontAndSize(page, f_ttf, 14));
                } else {
                    snprintf(buf, sizeof(buf),
                        "Type1 Line %d: a010013l 0123456789 abcdefghijklmnopqrstuvwxyz", line + 1);
                    CHECK(HPDF_Page_SetFontAndSize(page, f_t1, 14));
                }
                CHECK(HPDF_Page_TextOut(page, 40, y, buf));
            }
            CHECK(HPDF_Page_EndText(page));
        }
    } else if (mode_is(mode, "extras")) {
        HPDF_Shading sh = HPDF_Shading_New(pdf, HPDF_SHADING_FREE_FORM_TRIANGLE_MESH,
            HPDF_CS_DEVICE_RGB, 40, 200, 500, 700);
        CHECK_PTR(sh, "HPDF_Shading_New");
        CHECK(HPDF_Shading_AddVertexRGB(sh, HPDF_FREE_FORM_TRI_MESH_EDGEFLAG_NO_CONNECTION, 40, 500, 255, 0, 0));
        CHECK(HPDF_Shading_AddVertexRGB(sh, HPDF_FREE_FORM_TRI_MESH_EDGEFLAG_NO_CONNECTION, 200, 500, 0, 255, 0));
        CHECK(HPDF_Shading_AddVertexRGB(sh, HPDF_FREE_FORM_TRI_MESH_EDGEFLAG_NO_CONNECTION, 120, 700, 0, 0, 255));
        HPDF_Font f_hdr = HPDF_GetFont(pdf, "Helvetica", "WinAnsiEncoding");
        if (!f_hdr) {
            fprintf(stderr, "Failed to obtain Helvetica\n");
            HPDF_Free(pdf);
            return 1;
        }
        HPDF_Outline root = HPDF_CreateOutline(pdf, NULL, "Benchmark", NULL);
        CHECK_PTR(root, "HPDF_CreateOutline root");
        CHECK(HPDF_Outline_SetOpened(root, HPDF_TRUE));
        HPDF_Destination open_dst = NULL;
        for (int p = 0; p < pages; p++) {
            HPDF_Page page = HPDF_AddPage(pdf);
            CHECK_PTR(page, "HPDF_AddPage");
            HPDF_Page_SetHeight(page, 842);
            HPDF_Page_SetWidth(page, 595);
            CHECK(HPDF_Page_SetRGBFill(page, 0.2f, 0.4f, 0.8f));
            CHECK(HPDF_Page_Rectangle(page, 40, 280, 160, 80));
            CHECK(HPDF_Page_Fill(page));
            CHECK(HPDF_Page_BeginText(page));
            char hdr[128];
            snprintf(hdr, sizeof(hdr), "Extras Page %d - bpdf benchmark", p + 1);
            CHECK(HPDF_Page_SetFontAndSize(page, f_hdr, 14));
            CHECK(HPDF_Page_TextOut(page, 40, 800, hdr));
            CHECK(HPDF_Page_EndText(page));
            HPDF_Destination dst = HPDF_Page_CreateDestination(page);
            CHECK_PTR(dst, "HPDF_Page_CreateDestination");
            CHECK(HPDF_Destination_SetXYZ(dst, 0, 842, 1));
            if (p == 0) open_dst = dst;
            char title_item[64];
            snprintf(title_item, sizeof(title_item), "Page %d", p + 1);
            HPDF_Outline child = HPDF_CreateOutline(pdf, root, title_item, NULL);
            CHECK_PTR(child, "HPDF_CreateOutline child");
            CHECK(HPDF_Outline_SetDestination(child, dst));
            HPDF_Rect r1 = {70, 400, 220, 420};
            HPDF_Rect r2 = {70, 430, 90, 450};
            HPDF_Annotation uri = HPDF_Page_CreateURILinkAnnot(page, r1, "https://example.com/bench");
            CHECK_PTR(uri, "URILinkAnnot");
            char note_text[64];
            snprintf(note_text, sizeof(note_text), "Note %d", p + 1);
            HPDF_Annotation note = HPDF_Page_CreateTextAnnot(page, r2, note_text, NULL);
            CHECK_PTR(note, "TextAnnot");
            CHECK(HPDF_Page_SetShading(page, sh));
        }
        CHECK(HPDF_AddPageLabel(pdf, 0, HPDF_PAGE_NUM_STYLE_DECIMAL, 1, "P"));
        if (open_dst) CHECK(HPDF_SetOpenAction(pdf, open_dst));
    } else if (mode_is(mode, "encrypt")) {
        HPDF_Font f_helv = HPDF_GetFont(pdf, "Helvetica", "WinAnsiEncoding");
        HPDF_Font f_times = HPDF_GetFont(pdf, "Times-Roman", "WinAnsiEncoding");
        HPDF_Font f_cour = HPDF_GetFont(pdf, "Courier", "WinAnsiEncoding");
        if (!f_helv || !f_times || !f_cour) {
            fprintf(stderr, "Failed to obtain Latin fonts\n");
            HPDF_Free(pdf);
            return 1;
        }
        CHECK(HPDF_SetPassword(pdf, "owner_bench", "user_bench"));
        CHECK(HPDF_SetEncryptionMode(pdf, HPDF_ENCRYPT_R3, 16));
        CHECK(HPDF_SetPermission(pdf, HPDF_ENABLE_READ | HPDF_ENABLE_PRINT));
        if (build_latin(pdf, pages, f_helv, f_times, f_cour, "Encrypted Page") != 0) {
            HPDF_Free(pdf);
            return 1;
        }
    } else {
        fprintf(stderr, "unknown mode: %s\n", mode);
        HPDF_Free(pdf);
        return 2;
    }

    CHECK(HPDF_SaveToFile(pdf, out_path));
    HPDF_Free(pdf);
    return 0;
}

int main(int argc, char **argv) {
    const char *out_path = argc > 1 ? argv[1] : "/tmp/opencode/bench_libharu.pdf";
    int pages = argc > 2 ? atoi(argv[2]) : 50;
    int reps = argc > 3 ? atoi(argv[3]) : 1;
    int compress = argc > 4 ? atoi(argv[4]) : 1;
    const char *mode = argc > 5 ? argv[5] : "cjk";
    if (pages <= 0 || reps <= 0) {
        fprintf(stderr, "pages and reps must be > 0\n");
        return 2;
    }
    uint64_t t0 = now_ns();
    for (int r = 0; r < reps; r++) {
        if (build_once(out_path, pages, compress, mode) != 0) return 1;
    }
    uint64_t elapsed = now_ns() - t0;
    struct stat st;
    long long bytes = 0;
    if (stat(out_path, &st) == 0) bytes = (long long)st.st_size;
    uint64_t total_us = elapsed / 1000ULL;
    uint64_t avg_us = total_us / (uint64_t)reps;
    printf("impl=libharu mode=%s pages=%d reps=%d compress=%d total_us=%llu avg_us=%llu bytes=%lld\n",
           mode, pages, reps, compress,
           (unsigned long long)total_us, (unsigned long long)avg_us, bytes);
    return 0;
}
