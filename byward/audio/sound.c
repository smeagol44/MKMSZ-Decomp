#include <byward/sound.h>

void sound_apply(WessSequencer *seq, const Sound *s)
{
    switch (s->kind) {
    case SOUND_PLAY: wess_play_with_params(seq, s->event, s->tag, &s->params); break;
    case SOUND_STOP: wess_request(seq, WESS_STOP_EVENT, s->event, NULL); break;
    case SOUND_ALL: wess_request(seq, WESS_STOP_ALL, 0, NULL); break;
    case SOUND_TAG: wess_request(seq, WESS_STOP_TAG, s->tag, NULL); break;
    case SOUND_UPDATE: wess_request(seq, WESS_UPDATE_TAG, s->tag, &s->params); break;
    case SOUND_MUSIC_GAIN: wess_request(seq, WESS_MUSIC_LEVEL, 0, &s->params); break;
    case SOUND_EFFECT_GAIN: wess_request(seq, WESS_EFFECT_LEVEL, 0, &s->params); break;
    case SOUND_PAUSE_ALL: wess_request(seq, WESS_PAUSE_ALL, 0, NULL); break;
    case SOUND_RESUME_ALL: wess_request(seq, WESS_RESUME_ALL, 0, NULL); break;
    case SOUND_PAUSE: wess_request(seq, WESS_PAUSE_EVENT, s->event, NULL); break;
    case SOUND_RESUME: wess_request(seq, WESS_RESUME_EVENT, s->event, NULL); break;
    case SOUND_STEREO: seq->stereo = s->params.level != 0; break;
    }
}
