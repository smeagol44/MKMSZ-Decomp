#ifndef STAGE_STORAGE_H
#define STAGE_STORAGE_H

/* Queue setup and stage resets point this slot at the same byte buffer.
 * Dictionary and DMA users apply their own element types at the use site. */
extern unsigned char *field_80112014;
/* Camera storage at +0, +4 and +8. The latter two words also have
 * independent linker labels for sites using absolute stores. */
extern int field_80111E10[3], field_80111E14, field_80111E1C, field_80111E20;

#endif
