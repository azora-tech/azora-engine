// CPU bitmap bridge. Font data comes from trusted system fonts, never from a scene.
#include "host.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

typedef int64_t H;
typedef struct {
    stbtt_fontinfo info;
    unsigned char *data;
} Font;
static Font fonts[3];
static Font *fontFor(const char *name) {
    int index = strstr(name, "Menlo") ? 2 : strstr(name, "Demi") ? 1 : 0;
    Font *f = fonts + index;
    if (f->data)
        return f;
#if defined(__ANDROID__)
    const char *paths[] = {"/system/fonts/Roboto-Regular.ttf", "/system/fonts/Roboto-Bold.ttf",
                           "/system/fonts/DroidSansMono.ttf"};
#elif defined(_WIN32)
    const char *paths[] = {"C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/seguisb.ttf",
                           "C:/Windows/Fonts/consola.ttf"};
#elif defined(__APPLE__)
    const char *paths[] = {"/System/Library/Fonts/Supplemental/Arial.ttf",
                           "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
                           "/System/Library/Fonts/Supplemental/Courier New.ttf"};
#else
    const char *paths[] = {"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                           "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
                           "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"};
#endif
    const char *custom = getenv("AZORA_FONT");
    FILE *file = fopen(custom && *custom ? custom : paths[index], "rb");
    if (!file)
        return index ? fontFor("") : NULL;
    fseek(file, 0, SEEK_END);
    long n = ftell(file);
    rewind(file);
    if (n > 0 && n < 67108864)
        f->data = malloc(n);
    if (!f->data || fread(f->data, 1, n, file) != (size_t)n || !stbtt_InitFont(&f->info, f->data, 0)) {
        free(f->data);
        f->data = NULL;
    }
    fclose(file);
    return f->data ? f : NULL;
}
void closeFonts(void) {
    for (int i = 0; i < 3; i++) {
        free(fonts[i].data);
        fonts[i].data = NULL;
    }
}
static int nextChar(const unsigned char **p) {
    int c = *(*p)++;
    if (c < 128)
        return c;
    int n = c >= 240 ? 3 : c >= 224 ? 2 : 1;
    c &= 63 >> n;
    while (n--) {
        if ((**p & 192) != 128)
            return 0xfffd;
        c = (c << 6) | (*(*p)++ & 63);
    }
    return c;
}
typedef struct {
    Font *font;
    float scale;
    int ascent;
    double center;
    char text[];
} Line;
static float layout(Line *l, float scale, unsigned char *pixels, int w, int h) {
    const unsigned char *p = (unsigned char *)l->text;
    stbtt_fontinfo *f = &l->font->info;
    float x = 0;
    int last = 0, top = INT32_MAX, bottom = INT32_MIN;
    while (*p) {
        int glyph = stbtt_FindGlyphIndex(f, nextChar(&p)), adv, left, x0, y0, x1, y1;
        if (last)
            x += stbtt_GetGlyphKernAdvance(f, last, glyph) * scale;
        last = glyph;
        stbtt_GetGlyphHMetrics(f, glyph, &adv, &left);
        stbtt_GetGlyphBitmapBox(f, glyph, scale, scale, &x0, &y0, &x1, &y1);
        if (y1 > y0) {
            if (y0 < top)
                top = y0;
            if (y1 > bottom)
                bottom = y1;
        }
        if (pixels && x1 > x0 && y1 > y0) {
            int gw = x1 - x0, gh = y1 - y0;
            unsigned char *bitmap = malloc((size_t)gw * gh);
            if (!bitmap)
                break;
            stbtt_MakeGlyphBitmap(f, bitmap, gw, gh, gw, scale, scale, glyph);
            for (int j = 0; j < gh; j++)
                for (int i = 0; i < gw; i++) {
                    int px = (int)roundf(x) + x0 + i, py = (int)roundf(l->ascent * scale) + y0 + j;
                    if (px >= 0 && px < w && py >= 0 && py < h) {
                        unsigned char *alpha = pixels + 4 * (py * w + px) + 3;
                        if (*alpha < bitmap[j * gw + i])
                            *alpha = bitmap[j * gw + i];
                    }
                }
            free(bitmap);
        }
        x += adv * scale;
    }
    if (!pixels)
        l->center = l->ascent * scale + (top <= bottom ? (top + bottom) * 0.5 : 0);
    return x;
}
H makeTextLine(const char *text, double size, H scratch, const char *font) {
    Font *f = fontFor(font);
    if (!f || !(size > 0 && size <= 2048))
        return 0;
    Line *l = calloc(1, sizeof(Line) + strlen(text) + 1);
    if (!l)
        return 0;
    l->font = f;
    strcpy(l->text, text);
    l->scale = stbtt_ScaleForMappingEmToPixels(&f->info, size);
    int descent;
    stbtt_GetFontVMetrics(&f->info, &l->ascent, &descent, NULL);
    double *metrics = (double *)(scratch + 3840);
    metrics[0] = layout(l, l->scale, NULL, 0, 0);
    metrics[1] = l->ascent * l->scale;
    metrics[2] = -descent * l->scale;
    return (H)l;
}
void dropLine(H line) { free((void *)line); }
double inkCenter(H line, H scratch, double mid) { return mid - ((Line *)line)->center; }
H textBitmap(H line, H w, H h, double scale, double descent) {
    if (w <= 0 || h <= 0 || w > 16384 || h > 4096)
        return 0;
    unsigned char *pixels = calloc(w * h, 4);
    if (pixels)
        layout((Line *)line, ((Line *)line)->scale * scale, pixels, w, h);
    return (H)pixels;
}
H imageBitmap(const char *path, H metrics) {
    int w, h, n;
    unsigned char *pixels = stbi_load(path, &w, &h, &n, 4);
    if (!pixels)
        return 0;
    ((H *)metrics)[0] = w;
    ((H *)metrics)[1] = h;
    return (H)pixels;
}
H bitmapBytes(H bitmap) { return bitmap; }
void dropBitmap(H bitmap) { free((void *)bitmap); }
int writeFrame(const char *path, unsigned char *pixels, int w, int h, bool bgra) {
    if (bgra)
        for (int i = 0; i < w * h; i++) {
            unsigned char r = pixels[i * 4];
            pixels[i * 4] = pixels[i * 4 + 2];
            pixels[i * 4 + 2] = r;
        }
    return stbi_write_png(path, w, h, 4, pixels, w * 4);
}
