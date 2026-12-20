/* Queue opcodes and stream commands have separate number spaces.
 * Ramped stops carry the duration before the sequence or tag word. */
enum {
    WESS_MSG_STOP_ALL = 0,
    WESS_MSG_STOP_SEQUENCE = 1,
    WESS_MSG_SFX_LEVEL = 2,
    WESS_MSG_MUSIC_LEVEL = 3,
    WESS_MSG_TRACK_CHANGE = 4,
    WESS_MSG_NOTE_ON = 5,
    WESS_MSG_PAUSE_SEQUENCE = 6,
    WESS_MSG_RESUME_SEQUENCE = 7,
    WESS_MSG_PAUSE_ALL = 8,
    WESS_MSG_RESUME_ALL = 9,
    WESS_MSG_STOP_TAG = 10,
    WESS_MSG_UPDATE_TAG = 11,
    WESS_MSG_RAMP_ALL = 12,
    WESS_MSG_RAMP_SEQUENCE = 13,
    WESS_MSG_RAMP_TAG = 14
};

/* Commands observed between the same pair of calls. The second helper
 * appends a byte count from the caller's stack or a supplied record. */
extern void wess_enter_critical(void), wess_leave_critical(void);
extern void wess_append_opcode(int), wess_append_payload(void *, int);
