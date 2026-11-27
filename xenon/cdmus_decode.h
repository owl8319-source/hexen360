// Hexen 360: the CD music's decoders (xenon/cdmus_decode.c), for xenon/i_cdmus.c.

#ifndef CDMUS_DECODE_H
#define CDMUS_DECODE_H

#include <stddef.h>
#include <stdint.h>

typedef struct cdmus_decoder_s cdmus_decoder_t;

// A decoder for an OGG Vorbis (is_mp3 0) or MP3 file in memory, which must stay there until it's closed; NULL if the
// file isn't one.
cdmus_decoder_t *CDMus_OpenDecoder(const void *data, size_t size, int is_mp3);
// The file's sample rate and channel count.
int CDMus_Rate(const cdmus_decoder_t *d);
int CDMus_Channels(const cdmus_decoder_t *d);
// Up to frames stereo frames, 16-bit, at the file's rate; 0 at its end.
int CDMus_Decode(cdmus_decoder_t *d, int16_t *stereo, int frames);
// Back to the start, for a looping track; 0 if it can't.
int CDMus_Rewind(cdmus_decoder_t *d);
void CDMus_CloseDecoder(cdmus_decoder_t *d);

#endif
