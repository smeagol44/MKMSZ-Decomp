#ifndef AZ_POOLS_H
#define AZ_POOLS_H
#include <byward/machine.h>

/* A native requester may replenish an empty list once per stock pool
 * lifetime. The stock allocator, scheduler and removal paths keep sole
 * ownership of records once linked. No host pointers in saved state. */
typedef enum { ACTOR_POOL, CONTROLLER_POOL, POOL_KINDS } PoolKind;
typedef struct {
    Word base;
    bool linked;
} PoolStorage;
typedef struct {
    PoolStorage pool[POOL_KINDS];
} ExtraPools;

enum { ACTOR_RESET = 0x24520, CONTROLLER_RESET = 0x28280 };
void pool_request(Machine *s, ExtraPools *extra, PoolKind kind);
#endif
