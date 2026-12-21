#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
/* Requires a free controller and the staged actor in args[6]. The
 * parent relinquishes field648 after the child receives that actor. */
void launch_staged_projectile(Process entry)
{
    Controller *c = controller_clone_alloc(0x700, entry);
    register Controller *g __asm__("$4") = g_current_controller;
    c->field63C = g->field63C;
    c->field640 = g->field640;
    c->actor = (Actor *)g->args[6];
    c->actor->tag = 0x700;
    c->input = 0;
    g->field648 = 0;
}
