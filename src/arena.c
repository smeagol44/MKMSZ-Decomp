/* Numeric addresses preserve 32-bit alignment and pointer arithmetic. */
typedef unsigned int u32;
extern u32 arena_floor;
extern u32 arena_cursor;
extern char arena_start[], arena_end[];

void arena_cold_init(void)
{
    *(long long *)arena_start = 0;
    arena_floor = (u32)arena_start;
    arena_cursor = (u32)arena_start;
}

void arena_cursor_reset(void)
{
    arena_cursor = arena_floor;
}

void arena_base_advance(u32 address)
{
    arena_floor = ((address + 7) & ~7u) + 16;
    arena_cursor_reset();
}

void arena_hard_reset(void)
{
    arena_floor = (u32)arena_start;
    arena_cursor_reset();
}

u32 arena_next_payload_peek(void)
{
    return arena_cursor + 8;
}

int arena_remaining_capacity(void)
{
    return (int)((u32)arena_end - arena_cursor) >> 3;
}

u32 arena_bump_alloc(u32 size)
{
    u32 old = arena_cursor;
    u32 payload = old + 8;
    arena_cursor = payload + ((size + 7) / 8) * 8;
    *(long long *)arena_cursor = (int)old;
    return payload;
}

void arena_rewind(u32 payload)
{
    arena_cursor = payload - 8;
}

u32 arena_top_reallocate(u32 payload, u32 size)
{
    arena_rewind(payload);
    return arena_bump_alloc(size);
}
