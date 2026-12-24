// Odtwarzanie dźwięku przez miniaudio (PipeWire albo PulseAudio). Brak karty dźwiękowej nie przeszkadza w locie.
#include "sound.hpp"
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_ENGINE
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>
static ma_device device; static bool started = false;
static void fill(ma_device* d, void* out, const void*, ma_uint32 n) { static_cast<Sound*>(d->pUserData)->render(static_cast<float*>(out), int(n)); }
bool soundStart(Sound& s) {
    ma_device_config c = ma_device_config_init(ma_device_type_playback); c.playback.format = ma_format_f32; c.playback.channels = 2; c.sampleRate = 48000; c.periodSizeInMilliseconds = 20; c.periods = 3;
    c.dataCallback = fill; c.pUserData = &s; c.pulse.pStreamNamePlayback = "Wszechświat";
    if (ma_device_init(nullptr, &c, &device) != MA_SUCCESS) return false;
    if (ma_device_start(&device) != MA_SUCCESS) { ma_device_uninit(&device); return false; }
    return started = true;
}
void soundStop() { if (started) ma_device_uninit(&device); started = false; }
