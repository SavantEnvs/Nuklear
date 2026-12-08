/* Event-driven widget frames (gui_frame.h) followed by nk_convert into vertex/element buffers
 * (nuklear_vertex.c draw-list tessellation) and a walk over the draw commands. */
#include "gui_frame.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    static const struct nk_draw_vertex_layout_element layout[] = {
        {NK_VERTEX_POSITION, NK_FORMAT_FLOAT, 0},
        {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, 8},
        {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, 16},
        {NK_VERTEX_LAYOUT_END}
    };
    struct nk_context ctx;
    struct gui_state st;
    struct nk_convert_config cfg;
    struct nk_buffer cmds, verts, elems;
    struct fz f;
    int frames = 0;
    uint8_t aa;
    if (size < 4) return -1;
    fz_font_init();
    f.d = data; f.n = size; f.p = 0;
    aa = fz_u8(&f);
    gui_state_init(&st, &f);
    nk_init_default(&ctx, &fz_font->handle);
    memset(&cfg, 0, sizeof(cfg));
    cfg.vertex_layout = layout;
    cfg.vertex_size = 20;
    cfg.vertex_alignment = 4;
    cfg.tex_null = fz_null;
    cfg.circle_segment_count = 6 + (aa >> 3) % 22;
    cfg.curve_segment_count = 6 + (aa >> 3) % 22;
    cfg.arc_segment_count = 6 + (aa >> 3) % 22;
    cfg.global_alpha = 1.0f;
    cfg.shape_AA = (aa & 1) ? NK_ANTI_ALIASING_ON : NK_ANTI_ALIASING_OFF;
    cfg.line_AA = (aa & 2) ? NK_ANTI_ALIASING_ON : NK_ANTI_ALIASING_OFF;
    nk_buffer_init_default(&cmds);
    nk_buffer_init_default(&verts);
    nk_buffer_init_default(&elems);
    while (fz_left(&f) && frames++ < 48) {
        const struct nk_draw_command *cmd;
        unsigned long total = 0;
        fz_feed_events(&ctx, &f);
        gui_frame(&ctx, &st);
        nk_convert(&ctx, &cmds, &verts, &elems, &cfg);
        nk_draw_foreach(cmd, &ctx, &cmds) total += cmd->elem_count;
        (void)total;
        nk_clear(&ctx);
        nk_buffer_clear(&cmds); nk_buffer_clear(&verts); nk_buffer_clear(&elems);
    }
    nk_buffer_free(&cmds); nk_buffer_free(&verts); nk_buffer_free(&elems);
    nk_free(&ctx);
    return 0;
}
