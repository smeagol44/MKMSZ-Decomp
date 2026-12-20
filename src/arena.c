/* Numeric addresses preserve 32-bit alignment and pointer arithmetic. */
typedef unsigned int u32;
enum { ARENA_WORD_BYTES = 8 };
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
    return arena_cursor + ARENA_WORD_BYTES;
}

int arena_remaining_capacity(void)
{
    /* Signed count of eight-byte units, including the next link. */
    return (int)((u32)arena_end - arena_cursor) >> 3;
}

/* The link is written at the new cursor, even for a zero-payload_bytes payload.
 * This primitive performs no bounds check. */
u32 arena_bump_alloc(u32 payload_bytes)
{
    u32 previous_cursor = arena_cursor;
    u32 payload = previous_cursor + ARENA_WORD_BYTES;
    arena_cursor = payload + ((payload_bytes + 7) / ARENA_WORD_BYTES) * ARENA_WORD_BYTES;
    *(long long *)arena_cursor = (int)previous_cursor;
    return payload;
}

void arena_rewind(u32 payload)
{
    arena_cursor = payload - ARENA_WORD_BYTES;
}

u32 arena_top_reallocate(u32 payload, u32 payload_bytes)
{
    arena_rewind(payload);
    return arena_bump_alloc(payload_bytes);
}
