/* ins_screen.h - tela do instalador do AutoFan (Tiny3D, sem libfont).
 * Coordenadas em 1920x1080; o Tiny3D desenha em 848x512 e ajusta a resolucao da TV. */
#ifndef INS_SCREEN_H
#define INS_SCREEN_H

#include <tiny3d.h>
#include "ins_font.h"

#define SCR_X          150.0f
#define SCR_COL_WHITE  0xF0F4FFFFU
#define SCR_COL_DIM    0x9AA3BAFFU
#define SCR_COL_ACCENT 0x66D9FFFFU
#define SCR_COL_ERROR  0xFF7A7AFFU

static u32 g_scr_font_off = 0U;

/* y = linha de base das letras */
static void scr_text(float x, float y, float px, u32 col, const char *s) {
    const float sc = px / (float)INS_FONT_PX, kx = 848.0f / 1920.0f, ky = 512.0f / 1080.0f;
    if (!s || !*s) return;
    tiny3d_SetTexture(0, g_scr_font_off, INS_FONT_W, INS_FONT_H_, INS_FONT_W * 4, TINY3D_TEX_FORMAT_A8R8G8B8, 1);
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (; *s; s++, x += (float)INS_FONT_ADV * sc) {
        u32 c = (u32)(u8)*s - 32U;
        float x0, y0, x1, y1, u0, v0, u1, v1;
        if (c == 0U || c > 94U) continue;
        /* celula inteira menos 1 ponto de cada borda, para a vizinha nao aparecer */
        x0 = (x - 3.0f * sc) * kx;
        x1 = (x + (float)(INS_FONT_CW - 5) * sc) * kx;
        y0 = (y - (float)(INS_FONT_BASE - 1) * sc) * ky;
        y1 = (y + (float)(INS_FONT_CH - INS_FONT_BASE - 1) * sc) * ky;
        u0 = (float)((c % 16U) * INS_FONT_CW + 1U) / INS_FONT_W;
        u1 = (float)((c % 16U + 1U) * INS_FONT_CW - 1U) / INS_FONT_W;
        v0 = (float)((c / 16U) * INS_FONT_CH + 1U) / INS_FONT_H_;
        v1 = (float)((c / 16U + 1U) * INS_FONT_CH - 1U) / INS_FONT_H_;
        tiny3d_VertexPos(x0, y0, 0.0f); tiny3d_VertexColor(col); tiny3d_VertexTexture(u0, v0);
        tiny3d_VertexPos(x1, y0, 0.0f); tiny3d_VertexColor(col); tiny3d_VertexTexture(u1, v0);
        tiny3d_VertexPos(x1, y1, 0.0f); tiny3d_VertexColor(col); tiny3d_VertexTexture(u1, v1);
        tiny3d_VertexPos(x0, y1, 0.0f); tiny3d_VertexColor(col); tiny3d_VertexTexture(u0, v1);
    }
    tiny3d_End();
}

static int scr_init(void) {
    u32 *tex;
    int i;
    if (tiny3d_Init(1024 * 1024) < 0) return -1;
    tiny3d_Project2D();
    tiny3d_UserViewport(1, 0.0f, 0.0f,
                        (float)Video_Resolution.width / 848.0f, (float)Video_Resolution.height / 512.0f,
                        (float)Video_Resolution.width / 1920.0f, (float)Video_Resolution.height / 1080.0f);
    tex = (u32 *)tiny3d_AllocTexture(INS_FONT_W * INS_FONT_H_ * 4);
    if (!tex) return -1;
    for (i = 0; i < INS_FONT_W * INS_FONT_H_; i++) {
        u32 a = (u32)((k_ins_font[i >> 1] >> ((i & 1) ? 0 : 4)) & 0x0F) * 17U;
        tex[i] = (a << 24) | 0x00FFFFFFU;
    }
    g_scr_font_off = tiny3d_TextureOffset(tex);
    return 0;
}

static void scr_begin(void) {
    tiny3d_Clear(0xFF0B0E17U, TINY3D_CLEAR_ALL);
    tiny3d_AlphaTest(1, 0x04, TINY3D_ALPHA_FUNC_GEQUAL);
    tiny3d_BlendFunc(1, TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
                     TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ZERO,
                     TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD);
}

#endif
