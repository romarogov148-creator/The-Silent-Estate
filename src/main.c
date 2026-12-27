#include <tamtypes.h>
#include <kernel.h>
#include <gsKit.h>
#include <dmaKit.h>

int main(void) {
    GSGLOBAL *gs = gsKit_init_global();
    if (!gs) return 1;

    gs->Mode = GS_MODE_NTSC;
    gs->Width = 640;
    gs->Height = 448;
    gs->Interlace = GS_INTERLACED;
    gs->Field = GS_FIELD;
    gs->PSM = GS_PSM_CT32;
    gs->ZBuffering = GS_SETTING_OFF;

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF,
        D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF,
        D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);

    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);

    for (;;) {
        gsKit_clear(gs,
            GS_SETREG_RGBAQ(20,20,20,128,0));

        gsKit_prim_sprite(gs,20,20,620,140,1,
            GS_SETREG_RGBAQ(220,30,30,128,0));

        gsKit_prim_sprite(gs,20,160,620,280,1,
            GS_SETREG_RGBAQ(30,220,30,128,0));

        gsKit_prim_sprite(gs,20,300,620,420,1,
            GS_SETREG_RGBAQ(30,30,220,128,0));

        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}
