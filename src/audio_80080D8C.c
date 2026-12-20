#include "track_params.h"
#include "audio_read.h"

void wess_receive_tag_update(void)
{
    int tag;
    TrackParams params;

    wess_read_payload(&tag, 4);
    wess_read_payload(&params, sizeof(params));
    wess_apply_tag_update(tag, &params);
}
