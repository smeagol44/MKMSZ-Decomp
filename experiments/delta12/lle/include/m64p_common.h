/* Empty stand-in. cxd4's module.c includes this mupen64plus header
 * unconditionally but uses nothing from it outside M64P_PLUGIN_API builds,
 * which lle_task does not use. Keeping our own empty file avoids compiling
 * the mupen64plus-core API headers into the reference tool. */
