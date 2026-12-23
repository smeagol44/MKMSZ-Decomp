#ifndef STAGE_STORAGE_H
#define STAGE_STORAGE_H

/* Queue setup and stage resets point this slot at the same byte buffer.
 * Dictionary and DMA users apply their own element types at the use site. */
extern unsigned char *decode_buffer;
/* Camera storage at +0, +4 and +8. The latter two words also have
 * independent linker labels for sites using absolute stores. */
extern int trigger_window_min_x[3], trigger_window_max_x, trigger_window_min_y, trigger_window_max_y;

#endif
