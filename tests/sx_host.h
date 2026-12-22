/* SPDX-License-Identifier: GPL-3.0-only */
/* The received SysEx queue of firmware/bsp/chip/usb.c (felucca-bsp 218ff44: frames queued, not one at a time),
 * for the host tests: include after usb.c. */
#if !defined SX_HOST_H && FELUCCA_OTA
#define SX_HOST_H
static int sx_waiting(void) { return sx_made != sx_taken; }           /* frames queued, not yet done */
static void sx_reset(void)                                             /* the queue empty, as at boot */
{
    sx_pos = sx_at = sx_top = sx_w = 0;
    sx_from0 = sx_moved = 0;
    sx_made = sx_taken = sx_r = 0;
    sx_epoch = sx_ep = 0;
    sx_collect = sx_busy = 0;
}
static void sx_done(void)                                              /* the oldest frame done, if one waits */
{
    if (sx_made != sx_taken)
        ota_frame_done();
}
static int sx_oldest(const uint8_t **p, uint32_t *n)                   /* the oldest frame (ota_frame_get) */
{
    return ota_frame_get(p, n);
}
#endif
