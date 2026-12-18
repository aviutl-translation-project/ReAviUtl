#include <string.h>
#include <emmintrin.h>

#include "yc48_convert.h"
#include "color_plugin.h"
#include "exfunc.h"

static BOOL g_yuy2_limit = FALSE;

void yc48_set_yuy2_limit(BOOL enable)
{
    g_yuy2_limit = enable ? TRUE : FALSE;
}

BOOL yc48_get_yuy2_limit(void)
{
    return g_yuy2_limit;
}

static __inline unsigned char clamp_u8(int v)
{
    if (v < 0)
    {
        return 0;
    }
    if (v > 255)
    {
        return 255;
    }
    return (unsigned char)v;
}

static __inline unsigned char clamp_y_tv(int v)
{
    if (v < 16)
        return 16;
    if (v > 235)
        return 235;
    return (unsigned char)v;
}

static __inline unsigned char clamp_uv_tv(int v)
{
    if (v < 16)
        return 16;
    if (v > 240)
        return 240;
    return (unsigned char)v;
}

static __inline short clamp_s16(int v)
{
    if (v < -32768)
    {
        return -32768;
    }
    if (v > 32767)
    {
        return 32767;
    }
    return (short)v;
}

static __inline void rgb_to_yc_pixel(int r, int g, int b, PIXEL_YC *out)
{
    int y = ((4918 * r + 354) >> 10) + ((9655 * g + 585) >> 10) + ((1875 * b + 523) >> 10);
    int cb = ((-2775 * r + 240) >> 10) + ((-5449 * g + 515) >> 10) + ((8224 * b + 256) >> 10);
    int cr = ((8224 * r + 256) >> 10) + ((-6887 * g + 110) >> 10) + ((-1337 * b + 646) >> 10);
    out->y = clamp_s16(y);
    out->cb = clamp_s16(cb);
    out->cr = clamp_s16(cr);
}

static __inline void yc_to_rgb_unclamped(const PIXEL_YC *in, int *r_out, int *g_out, int *b_out)
{
    int y = in->y;
    int cb = in->cb;
    int cr = in->cr;

    *r_out = (16320 * y + 22881 * cr + 131072) >> 18;
    *g_out = (16320 * y - 5616 * cb - 11655 * cr + 131072) >> 18;
    *b_out = (16320 * y + 28919 * cb + 131072) >> 18;
}

static __inline void yc_to_bgr_bytes(const PIXEL_YC *in, unsigned char *b_out,
                                     unsigned char *g_out, unsigned char *r_out)
{
    int r, g, b;
    yc_to_rgb_unclamped(in, &r, &g, &b);
    *b_out = clamp_u8(b);
    *g_out = clamp_u8(g);
    *r_out = clamp_u8(r);
}

static __inline void yuv709_to_yc_pixel(int y8, int u8, int v8, PIXEL_YC *out)
{
    int y_lin = (y8 - 16) * 1192;
    int u_lin = u8 - 128;
    int v_lin = v8 - 128;
    int r = (y_lin + 1836 * v_lin + 512) >> 10;
    int g = (y_lin - 218 * u_lin - 546 * v_lin + 512) >> 10;
    int b = (y_lin + 2163 * u_lin + 512) >> 10;
    rgb_to_yc_pixel(r, g, b, out);
}

BOOL __cdecl rgb2yc(PIXEL_YC *ycp, PIXEL *pixelp, int w)
{
    int i;
    if (!ycp || !pixelp || w <= 0)
    {
        return FALSE;
    }
    for (i = 0; i < w; i++)
    {
        rgb_to_yc_pixel(pixelp[i].r, pixelp[i].g, pixelp[i].b, &ycp[i]);
    }
    return TRUE;
}

BOOL __cdecl yc2rgb(PIXEL *pixelp, PIXEL_YC *ycp, int w)
{
    int i;
    if (!pixelp || !ycp || w <= 0)
    {
        return FALSE;
    }
    for (i = 0; i < w; i++)
    {
        yc_to_bgr_bytes(&ycp[i], &pixelp[i].b, &pixelp[i].g, &pixelp[i].r);
    }
    return TRUE;
}

typedef struct Rgb2YcDib24Ctx
{
    PIXEL_YC *ycp;
    int yc_stride;
    const unsigned char *dib_bgr;
    int dib_stride;
    int w;
    int h;
    BOOL bottom_up;
} Rgb2YcDib24Ctx;

static void __cdecl rgb2yc_dib24_mt(int thread_id, int thread_num, void *param1, void *param2)
{
    (void)param2;
    const Rgb2YcDib24Ctx *ctx = (const Rgb2YcDib24Ctx *)param1;
    int y0 = (ctx->h * thread_id) / thread_num;
    int y1 = (ctx->h * (thread_id + 1)) / thread_num;
    int w = ctx->w;

    const __m128i c_yr  = _mm_set1_epi32(4918);
    const __m128i c_yg  = _mm_set1_epi32(9655);
    const __m128i c_yb  = _mm_set1_epi32(1875);
    const __m128i b_yr  = _mm_set1_epi32(354);
    const __m128i b_yg  = _mm_set1_epi32(585);
    const __m128i b_yb  = _mm_set1_epi32(523);

    const __m128i c_cbr = _mm_set1_epi32(-2775);
    const __m128i c_cbg = _mm_set1_epi32(-5449);
    const __m128i c_cbb = _mm_set1_epi32(8224);
    const __m128i b_cbr = _mm_set1_epi32(240);
    const __m128i b_cbg = _mm_set1_epi32(515);
    const __m128i b_cbb = _mm_set1_epi32(256);

    const __m128i c_crr = _mm_set1_epi32(8224);
    const __m128i c_crg = _mm_set1_epi32(-6887);
    const __m128i c_crb = _mm_set1_epi32(-1337);
    const __m128i b_crr = _mm_set1_epi32(256);
    const __m128i b_crg = _mm_set1_epi32(110);
    const __m128i b_crb = _mm_set1_epi32(646);

    for (int y = y0; y < y1; y++)
    {
        int src_y = ctx->bottom_up ? (ctx->h - 1 - y) : y;
        const unsigned char *src = ctx->dib_bgr + (size_t)src_y * (size_t)ctx->dib_stride;
        PIXEL_YC *dst = ctx->ycp + (size_t)y * (size_t)ctx->yc_stride;
        int x = 0;
        for (; x + 4 <= w; x += 4)
        {
            const unsigned char *s = src + x * 3;
            __m128i vr = _mm_setr_epi32(s[2], s[5], s[8], s[11]);
            __m128i vg = _mm_setr_epi32(s[1], s[4], s[7], s[10]);
            __m128i vb = _mm_setr_epi32(s[0], s[3], s[6], s[9]);

            __m128i vy = _mm_add_epi32(
                _mm_add_epi32(_mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vr, c_yr), b_yr), 10),
                              _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vg, c_yg), b_yg), 10)),
                _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vb, c_yb), b_yb), 10));
            __m128i vcb = _mm_add_epi32(
                _mm_add_epi32(_mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vr, c_cbr), b_cbr), 10),
                              _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vg, c_cbg), b_cbg), 10)),
                _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vb, c_cbb), b_cbb), 10));
            __m128i vcr = _mm_add_epi32(
                _mm_add_epi32(_mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vr, c_crr), b_crr), 10),
                              _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vg, c_crg), b_crg), 10)),
                _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(vb, c_crb), b_crb), 10));

            __m128i y16 = _mm_packs_epi32(vy, vy);
            __m128i cb16 = _mm_packs_epi32(vcb, vcb);
            __m128i cr16 = _mm_packs_epi32(vcr, vcr);

            short ay[4], acb[4], acr[4];
            _mm_storel_epi64((__m128i *)ay, y16);
            _mm_storel_epi64((__m128i *)acb, cb16);
            _mm_storel_epi64((__m128i *)acr, cr16);
            for (int k = 0; k < 4; k++)
            {
                dst[x + k].y = ay[k];
                dst[x + k].cb = acb[k];
                dst[x + k].cr = acr[k];
            }
        }
        for (; x < w; x++)
        {
            rgb_to_yc_pixel(src[x * 3 + 2], src[x * 3 + 1], src[x * 3 + 0], &dst[x]);
        }
    }
}

BOOL rgb2yc_dib24(PIXEL_YC *ycp, int yc_stride,
                  const unsigned char *dib_bgr, int dib_stride,
                  int w, int h, BOOL bottom_up)
{
    Rgb2YcDib24Ctx ctx;
    EXFUNC *ef;
    if (!ycp || !dib_bgr || w <= 0 || h <= 0)
    {
        return FALSE;
    }
    if (yc_stride <= 0)
    {
        yc_stride = w;
    }
    if (dib_stride <= 0)
    {
        dib_stride = (w * 3 + 3) & ~3;
    }
    ctx.ycp = ycp;
    ctx.yc_stride = yc_stride;
    ctx.dib_bgr = dib_bgr;
    ctx.dib_stride = dib_stride;
    ctx.w = w;
    ctx.h = h;
    ctx.bottom_up = bottom_up;

    ef = exfunc_get_table();
    if (h >= 64 && ef && ef->exec_multi_thread_func)
    {
        ef->exec_multi_thread_func(rgb2yc_dib24_mt, &ctx, NULL);
    }
    else
    {
        rgb2yc_dib24_mt(0, 1, &ctx, NULL);
    }
    return TRUE;
}

static __inline void yc2rgb_4px_sse2(
    const PIXEL_YC *p0,
    const PIXEL_YC *p1,
    const PIXEL_YC *p2,
    const PIXEL_YC *p3,
    unsigned char *dst)
{
    const __m128i c_r = _mm_set1_epi32((22881 << 16) | 16320);
    const __m128i c_b = _mm_set1_epi32((28919 << 16) | 16320);
    const __m128i c_gy = _mm_set1_epi32(16320);
    const __m128i c_guv = _mm_setr_epi16(-5616, -11655, -5616, -11655, -5616, -11655, -5616, -11655);
    const __m128i v_bias = _mm_set1_epi32(131072);

    __m128i y_cr = _mm_setr_epi16(p0->y, p0->cr, p1->y, p1->cr, p2->y, p2->cr, p3->y, p3->cr);
    __m128i y_cb = _mm_setr_epi16(p0->y, p0->cb, p1->y, p1->cb, p2->y, p2->cb, p3->y, p3->cb);
    __m128i cb_cr = _mm_setr_epi16(p0->cb, p0->cr, p1->cb, p1->cr, p2->cb, p2->cr, p3->cb, p3->cr);
    __m128i y_z = _mm_setr_epi16(p0->y, 0, p1->y, 0, p2->y, 0, p3->y, 0);

    __m128i r32 = _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(y_cr, c_r), v_bias), 18);
    __m128i b32 = _mm_srai_epi32(_mm_add_epi32(_mm_madd_epi16(y_cb, c_b), v_bias), 18);
    __m128i g32 = _mm_srai_epi32(_mm_add_epi32(_mm_add_epi32(_mm_madd_epi16(y_z, c_gy), _mm_madd_epi16(cb_cr, c_guv)), v_bias), 18);

    __m128i rb16 = _mm_packs_epi32(b32, r32);
    __m128i g16 = _mm_packs_epi32(g32, g32);
    __m128i rb8 = _mm_packus_epi16(rb16, rb16);
    __m128i g8 = _mm_packus_epi16(g16, g16);

    unsigned int b_pack = (unsigned int)_mm_cvtsi128_si32(rb8);
    unsigned int r_pack = (unsigned int)_mm_cvtsi128_si32(_mm_srli_si128(rb8, 4));
    unsigned int g_pack = (unsigned int)_mm_cvtsi128_si32(g8);

    dst[0] = (unsigned char)(b_pack);
    dst[1] = (unsigned char)(g_pack);
    dst[2] = (unsigned char)(r_pack);
    dst[3] = (unsigned char)(b_pack >> 8);
    dst[4] = (unsigned char)(g_pack >> 8);
    dst[5] = (unsigned char)(r_pack >> 8);
    dst[6] = (unsigned char)(b_pack >> 16);
    dst[7] = (unsigned char)(g_pack >> 16);
    dst[8] = (unsigned char)(r_pack >> 16);
    dst[9] = (unsigned char)(b_pack >> 24);
    dst[10] = (unsigned char)(g_pack >> 24);
    dst[11] = (unsigned char)(r_pack >> 24);
}

typedef struct Yc2RgbDib24Ctx
{
    unsigned char *dib_bgr;
    int dib_stride;
    const PIXEL_YC *ycp;
    int yc_stride;
    int w;
    int h;
    BOOL bottom_up;
} Yc2RgbDib24Ctx;

static void __cdecl yc2rgb_dib24_mt(int thread_id, int thread_num, void *param1, void *param2)
{
    (void)param2;
    const Yc2RgbDib24Ctx *ctx = (const Yc2RgbDib24Ctx *)param1;
    int y0 = (ctx->h * thread_id) / thread_num;
    int y1 = (ctx->h * (thread_id + 1)) / thread_num;
    int y, x;
    int w = ctx->w;

    for (y = y0; y < y1; y++)
    {
        int dst_y = ctx->bottom_up ? (ctx->h - 1 - y) : y;
        unsigned char *dst = ctx->dib_bgr + (size_t)dst_y * (size_t)ctx->dib_stride;
        const PIXEL_YC *src = ctx->ycp + (size_t)y * (size_t)ctx->yc_stride;
        for (x = 0; x + 4 <= w; x += 4)
        {
            yc2rgb_4px_sse2(&src[x], &src[x + 1], &src[x + 2], &src[x + 3], dst + x * 3);
        }
        for (; x < w; x++)
        {
            yc_to_bgr_bytes(&src[x], &dst[x * 3 + 0], &dst[x * 3 + 1], &dst[x * 3 + 2]);
        }
    }
}

BOOL yc2rgb_dib24(unsigned char *dib_bgr, int dib_stride,
                  const PIXEL_YC *ycp, int yc_stride,
                  int w, int h, BOOL bottom_up)
{
    Yc2RgbDib24Ctx ctx;
    EXFUNC *ef;
    if (!dib_bgr || !ycp || w <= 0 || h <= 0)
    {
        return FALSE;
    }
    if (yc_stride <= 0)
    {
        yc_stride = w;
    }
    if (dib_stride <= 0)
    {
        dib_stride = (w * 3 + 3) & ~3;
    }
    ctx.dib_bgr = dib_bgr;
    ctx.dib_stride = dib_stride;
    ctx.ycp = ycp;
    ctx.yc_stride = yc_stride;
    ctx.w = w;
    ctx.h = h;
    ctx.bottom_up = bottom_up;

    ef = exfunc_get_table();
    if (h >= 64 && ef && ef->exec_multi_thread_func)
    {
        ef->exec_multi_thread_func(yc2rgb_dib24_mt, &ctx, NULL);
    }
    else
    {
        yc2rgb_dib24_mt(0, 1, &ctx, NULL);
    }
    return TRUE;
}

typedef struct Yc2RgbScaledCtx
{
    unsigned char *dib_bgr;
    int dib_stride;
    int dst_w;
    int dst_h;
    const PIXEL_YC *ycp;
    int yc_stride;
    int src_w;
    int src_h;
    BOOL bottom_up;
    const int *sx_lut;
} Yc2RgbScaledCtx;

static void __cdecl yc2rgb_dib24_scaled_mt(int thread_id, int thread_num, void *param1, void *param2)
{
    (void)param2;
    const Yc2RgbScaledCtx *ctx = (const Yc2RgbScaledCtx *)param1;
    int y0 = (ctx->dst_h * thread_id) / thread_num;
    int y1 = (ctx->dst_h * (thread_id + 1)) / thread_num;
    int y, x;
    int dw = ctx->dst_w;
    const int *lut = ctx->sx_lut;

    for (y = y0; y < y1; y++)
    {
        int sy = (int)(((long long)y * ctx->src_h) / ctx->dst_h);
        if (sy >= ctx->src_h) sy = ctx->src_h - 1;
        int dst_y = ctx->bottom_up ? (ctx->dst_h - 1 - y) : y;
        unsigned char *dst = ctx->dib_bgr + (size_t)dst_y * (size_t)ctx->dib_stride;
        const PIXEL_YC *src = ctx->ycp + (size_t)sy * (size_t)ctx->yc_stride;
        if (lut)
        {
            for (x = 0; x + 4 <= dw; x += 4)
            {
                yc2rgb_4px_sse2(
                    &src[lut[x + 0]], &src[lut[x + 1]],
                    &src[lut[x + 2]], &src[lut[x + 3]],
                    dst + x * 3);
            }
            for (; x < dw; x++)
            {
                yc_to_bgr_bytes(&src[lut[x]], &dst[x * 3 + 0], &dst[x * 3 + 1], &dst[x * 3 + 2]);
            }
        }
        else
        {
            for (x = 0; x < dw; x++)
            {
                int sx = (int)(((long long)x * ctx->src_w) / dw);
                if (sx >= ctx->src_w) sx = ctx->src_w - 1;
                yc_to_bgr_bytes(&src[sx], &dst[x * 3 + 0], &dst[x * 3 + 1], &dst[x * 3 + 2]);
            }
        }
    }
}

BOOL yc2rgb_dib24_scaled(unsigned char *dib_bgr, int dib_stride,
                         int dst_w, int dst_h,
                         const PIXEL_YC *ycp, int yc_stride,
                         int src_w, int src_h, BOOL bottom_up)
{
    Yc2RgbScaledCtx ctx;
    EXFUNC *ef;
    int stack_lut[4096];
    int *lut = NULL;

    if (!dib_bgr || !ycp || dst_w <= 0 || dst_h <= 0 || src_w <= 0 || src_h <= 0)
    {
        return FALSE;
    }
    if (dst_w == src_w && dst_h == src_h)
    {
        return yc2rgb_dib24(dib_bgr, dib_stride, ycp, yc_stride, src_w, src_h, bottom_up);
    }
    if (yc_stride <= 0)
    {
        yc_stride = src_w;
    }
    if (dib_stride <= 0)
    {
        dib_stride = (dst_w * 3 + 3) & ~3;
    }
    if (dst_w <= 4096)
    {
        int x;
        for (x = 0; x < dst_w; x++)
        {
            int sx = (int)(((long long)x * src_w) / dst_w);
            if (sx >= src_w) sx = src_w - 1;
            stack_lut[x] = sx;
        }
        lut = stack_lut;
    }

    ctx.dib_bgr = dib_bgr;
    ctx.dib_stride = dib_stride;
    ctx.dst_w = dst_w;
    ctx.dst_h = dst_h;
    ctx.ycp = ycp;
    ctx.yc_stride = yc_stride;
    ctx.src_w = src_w;
    ctx.src_h = src_h;
    ctx.bottom_up = bottom_up;
    ctx.sx_lut = lut;

    ef = exfunc_get_table();
    if (dst_h >= 64 && ef && ef->exec_multi_thread_func)
    {
        ef->exec_multi_thread_func(yc2rgb_dib24_scaled_mt, &ctx, NULL);
    }
    else
    {
        yc2rgb_dib24_scaled_mt(0, 1, &ctx, NULL);
    }
    return TRUE;
}

// 0x0044fc30, packed yuy2 to yc48
BOOL yuy2_to_yc48(PIXEL_YC *ycp, int yc_stride,
                  const unsigned char *src_yuy2, int src_stride,
                  int w, int h, BOOL bt709)
{
    int x, y;
    if (!ycp || !src_yuy2 || w <= 0 || h <= 0)
    {
        return FALSE;
    }
    if (yc_stride <= 0)
    {
        yc_stride = w;
    }
    if (src_stride <= 0)
    {
        src_stride = ((w + 1) / 2) * 4;
    }

    for (y = 0; y < h; y++)
    {
        const unsigned char *src = src_yuy2 + (size_t)y * (size_t)src_stride;
        PIXEL_YC *dst = ycp + (size_t)y * (size_t)yc_stride;

        for (x = 0; x < w; x += 2)
        {
            int mp = (x / 2) * 4;
            int y0 = src[mp + 0];
            int u0 = src[mp + 1];
            int y1 = src[mp + 2];
            int v0 = src[mp + 3];
            int u1 = (x + 2 < w) ? (((int)u0 + (int)src[mp + 5]) >> 1) : u0;
            int v1 = (x + 2 < w) ? (((int)v0 + (int)src[mp + 7]) >> 1) : v0;

            if (bt709)
            {
                yuv709_to_yc_pixel(y0, u0, v0, &dst[x]);
                if (x + 1 < w)
                {
                    yuv709_to_yc_pixel(y1, u1, v1, &dst[x + 1]);
                }
            }
            else
            {
                dst[x].y = clamp_s16((((y0 * 1197) >> 6) - 299));
                dst[x].cb = clamp_s16(((u0 - 128) * 4682) >> 8);
                dst[x].cr = clamp_s16(((v0 - 128) * 4682) >> 8);
                if (x + 1 < w)
                {
                    dst[x + 1].y = clamp_s16((((y1 * 1197) >> 6) - 299));
                    dst[x + 1].cb = clamp_s16(((u1 - 128) * 4682) >> 8);
                    dst[x + 1].cr = clamp_s16(((v1 - 128) * 4682) >> 8);
                }
            }
        }
    }
    return TRUE;
}

// 0x00450090, yc48 to packed yuy2
BOOL yc48_to_yuy2_ex(unsigned char *dst_yuy2, int dst_stride,
                     const PIXEL_YC *ycp, int yc_stride,
                     int w, int h, BOOL bt709)
{
    int x, y;
    if (!dst_yuy2 || !ycp || w <= 0 || h <= 0)
    {
        return FALSE;
    }
    if (yc_stride <= 0)
    {
        yc_stride = w;
    }
    if (dst_stride <= 0)
    {
        dst_stride = ((w + 1) / 2) * 4;
    }

    for (y = 0; y < h; y++)
    {
        unsigned char *dst = dst_yuy2 + (size_t)y * (size_t)dst_stride;
        const PIXEL_YC *src = ycp + (size_t)y * (size_t)yc_stride;
        for (x = 0; x < w; x += 2)
        {
            const PIXEL_YC *p0 = &src[x];
            const PIXEL_YC *p1 = (x + 1 < w) ? &src[x + 1] : p0;
            if (bt709)
            {
                int r0, g0, b0, r1, g1, b1;
                int y0, u0, y1, v0;
                yc_to_rgb_unclamped(p0, &r0, &g0, &b0);
                yc_to_rgb_unclamped(p1, &r1, &g1, &b1);
                y0 = 16 + ((187 * r0 + 629 * g0 + 63 * b0 + 512) >> 10);
                y1 = 16 + ((187 * r1 + 629 * g1 + 63 * b1 + 512) >> 10);
                u0 = 128 + ((-103 * r0 - 347 * g0 + 450 * b0 + 512) >> 10);
                v0 = 128 + ((450 * r0 - 409 * g0 - 41 * b0 + 512) >> 10);
                if (g_yuy2_limit)
                {
                    dst[(x / 2) * 4 + 0] = clamp_y_tv(y0);
                    dst[(x / 2) * 4 + 1] = clamp_uv_tv(u0);
                    dst[(x / 2) * 4 + 2] = clamp_y_tv(y1);
                    dst[(x / 2) * 4 + 3] = clamp_uv_tv(v0);
                }
                else
                {
                    dst[(x / 2) * 4 + 0] = clamp_u8(y0);
                    dst[(x / 2) * 4 + 1] = clamp_u8(u0);
                    dst[(x / 2) * 4 + 2] = clamp_u8(y1);
                    dst[(x / 2) * 4 + 3] = clamp_u8(v0);
                }
            }
            else
            {
                int y0 = (((int)clamp_s16((int)p0->y + 301) * 14016) >> 16) >> 2;
                int u0 = (((int)clamp_s16((int)p0->cb + 2350) * 14336) >> 16) >> 2;
                int y1 = (((int)clamp_s16((int)p1->y + 301) * 14016) >> 16) >> 2;
                int v0 = (((int)clamp_s16((int)p0->cr + 2350) * 14336) >> 16) >> 2;
                if (g_yuy2_limit)
                {
                    dst[(x / 2) * 4 + 0] = clamp_y_tv(y0);
                    dst[(x / 2) * 4 + 1] = clamp_uv_tv(u0);
                    dst[(x / 2) * 4 + 2] = clamp_y_tv(y1);
                    dst[(x / 2) * 4 + 3] = clamp_uv_tv(v0);
                }
                else
                {
                    dst[(x / 2) * 4 + 0] = clamp_u8(y0);
                    dst[(x / 2) * 4 + 1] = clamp_u8(u0);
                    dst[(x / 2) * 4 + 2] = clamp_u8(y1);
                    dst[(x / 2) * 4 + 3] = clamp_u8(v0);
                }
            }
        }
    }
    return TRUE;
}

BOOL yc48_to_yuy2(unsigned char *dst_yuy2, int dst_stride,
                  const PIXEL_YC *ycp, int yc_stride,
                  int w, int h)
{
    return yc48_to_yuy2_ex(dst_yuy2, dst_stride, ycp, yc_stride, w, h, FALSE);
}

DWORD yc48_normalize_format(DWORD format)
{
    unsigned int b0 = (format >> 0) & 0xffu;
    unsigned int b1 = (format >> 8) & 0xffu;
    unsigned int b2 = (format >> 16) & 0xffu;
    unsigned int b3 = (format >> 24) & 0xffu;
    DWORD norm;

    if (b0 >= 'a' && b0 <= 'z')
    {
        b0 -= 0x20u;
    }
    if (b1 >= 'a' && b1 <= 'z')
    {
        b1 -= 0x20u;
    }
    if (b2 >= 'a' && b2 <= 'z')
    {
        b2 -= 0x20u;
    }
    if (b3 >= 'a' && b3 <= 'z')
    {
        b3 -= 0x20u;
    }

    norm = (DWORD)(b0 | (b1 << 8) | (b2 << 16) | (b3 << 24));
    if (norm == 0x00424944u || norm == 0x20424944u) // "DIB"
    {
        return 0;
    }
    return norm;
}

size_t yc48_format_frame_size(int w, int h, DWORD format)
{
    DWORD norm;
    size_t row_bytes;
    if (w <= 0 || h <= 0)
    {
        return 0;
    }
    norm = yc48_normalize_format(format);
    if (norm == 0)
    {
        row_bytes = (size_t)((w * 3 + 3) & ~3);
    }
    else if (norm == 0x32595559u) // "YUY2"
    {
        row_bytes = (size_t)(((w + 1) / 2) * 4);
    }
    else if (norm == 0x38344359u) // "YC48"
    {
        row_bytes = (size_t)((w * 6 + 3) & ~3);
    }
    else
    {
        row_bytes = (size_t)((w * 4 + 3) & ~3);
    }
    return row_bytes * (size_t)h;
}

BOOL yc48_convert_to_format(void *dst, const PIXEL_YC *ycp, int yc_stride,
                            int w, int h, DWORD format)
{
    DWORD norm;
    if (!dst || !ycp || w <= 0 || h <= 0)
    {
        return FALSE;
    }
    if (yc_stride <= 0)
    {
        yc_stride = w;
    }

    norm = yc48_normalize_format(format);
    if (norm == 0x38344359u) // "YC48"
    {
        int y;
        int dst_stride = (w * 6 + 3) & ~3;
        int row_raw = w * 6;
        for (y = 0; y < h; y++)
        {
            unsigned char *drow = (unsigned char *)dst + (size_t)y * (size_t)dst_stride;
            memcpy(drow, ycp + (size_t)y * (size_t)yc_stride, (size_t)row_raw);
            if (dst_stride > row_raw)
            {
                memset(drow + row_raw, 0, (size_t)(dst_stride - row_raw));
            }
        }
        return TRUE;
    }
    if (norm == 0)
    {
        if (color_plugin_yc2pixel(dst, ycp, yc_stride, 0, w, h, TRUE))
        {
            return TRUE;
        }
        return yc2rgb_dib24((unsigned char *)dst, (w * 3 + 3) & ~3, ycp, yc_stride, w, h, TRUE);
    }
    if (color_plugin_yc2pixel(dst, ycp, yc_stride, norm, w, h, FALSE))
    {
        return TRUE;
    }
    if (norm == 0x32595559u) // "YUY2"
    {
        int stride = ((w + 1) / 2) * 4;
        return yc48_to_yuy2((unsigned char *)dst, stride, ycp, yc_stride, w, h);
    }
    return yc2rgb_dib24((unsigned char *)dst, (w * 3 + 3) & ~3, ycp, yc_stride, w, h, TRUE);
}
