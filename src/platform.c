/* Call signatures reflect the words consumed and returned at these sites. */
typedef unsigned int u32;
extern u32 field_800B43C0;
extern void func_8008EC70(void);
extern int func_8008CD10(void *);
extern void osSpTaskLoad(void *), osSpTaskStartGo(void *);
extern void display_submit_list(void), display_setup_tasks(void);
extern u32 field_802C1BB8;

void display_set_frame_callback(u32 value) { field_800B43C0 = value; }

void display_start_sp_task(void *task)
{
    func_8008EC70();
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}

int func_80001CE8(void *arg) { return func_8008CD10(arg); }

void draw_submit_display_list(void) { display_submit_list(); }
void draw_initialize_display(void) { display_setup_tasks(); }
u32 draw_peek_node(void) { return field_802C1BB8; }
