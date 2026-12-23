/* Call signatures reflect the words consumed and returned at these sites. */
typedef unsigned int u32;
extern u32 field_800B43C0;
extern void osWritebackDCacheAll(void);
extern int osPfsRepairId(void *);
extern void osSpTaskLoad(void *), osSpTaskStartGo(void *);
extern void display_submit_list(void), display_setup_tasks(void);
extern u32 draw_node_cursor;

void display_set_frame_callback(u32 value) { field_800B43C0 = value; }

void display_start_sp_task(void *task)
{
    osWritebackDCacheAll();
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}

int pad_repair_id(void *arg) { return osPfsRepairId(arg); }

void draw_submit_display_list(void) { display_submit_list(); }
void draw_initialize_display(void) { display_setup_tasks(); }
u32 draw_peek_node(void) { return draw_node_cursor; }
