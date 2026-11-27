// Hexen 360: Hexen's CD music, from the CD's tracks ripped to files. Hexen plays CD tracks by number (MAPINFO gives
// each map its track, and the title, intermission and finales theirs; hexen/s_sound.c), and the files are those
// numbers, in a music folder beside the .xex:
//
//   music\track02.ogg, music\track03.ogg, ...   (or .mp3; the disc's track 1 is its data)
//
// "Track 02.ogg", "track_2.mp3" and the like are found too, any case. A track with no file plays nothing here: Hexen's
// sound code plays the map's AdLib song in its place (hexen/s_sound.c).
//
// The folder is listed once, the first time CD music is turned on, so a track without a file isn't looked for on the
// hard drive each time a map starts: on the console a file looked for and not found can wait on the drive (Heretic 360
// found that). A track's file is read whole and decoded on a thread of this file's own, on another core than the
// game's, a little ahead of the mixer: the game never waits on the drive or the decoder, and the mixer, on SDL's audio
// thread (xenon/i_sound.c), only copies what's ready. The decoded music is turned into the mixer's 48 kHz stereo from
// the file's rate (the CD's 44.1 kHz, or any other) as it's decoded.

#include "config.h"

#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <SDL3/SDL.h>

#include "xsdk/thread.h"

#include "cdmus_decode.h"
#include "doomtype.h"
#include "i_cdmus.h"
#include "m_misc.h"

int I_SoundMixRate(void);
int I_SetCDMusicGenerator(void (*generator)(int32_t *mix, int frames));

// The setting (Options > More > Music, crispy-hexen.cfg's music_cd): the CD's tracks in place of the AdLib music.
int music_cd = 0;

int cd_Error;

#define MUSIC_FOLDER "music"
// Track numbers a file may have; Hexen's CD has 2 to 22, MAPINFO no more than 99.
#define MAX_TRACKS 100
// How much decoded music waits for the mixer: about two thirds of a second at 48 kHz.
#define RING_FRAMES 32768
// How many of the file's frames the decoder takes at a time.
#define DECODE_FRAMES 2048
// The lowest file rate played (8 kHz), and so the most mixer frames a block can make: six to each of the file's.
#define MIN_FILE_RATE 8000
#define BLOCK_OUT_FRAMES (DECODE_FRAMES * 6 + 8)

typedef enum
{
    TRACK_FILE_NONE,
    TRACK_FILE_OGG,
    TRACK_FILE_MP3,
} track_file_t;

// What the folder listing found: each track's file, and its name in the folder.
static track_file_t track_files[MAX_TRACKS];
static char *track_names[MAX_TRACKS];
static boolean listed = false;
static boolean started = false;

// The request the game makes (I_CDMusPlayLoop) and the decoder thread takes, under request_lock.
static SDL_Mutex *request_lock;
static SDL_Condition *request_wake;
static int request_track;
static boolean request_loop;
static volatile unsigned int request_number;

// What the mixer reads, under ring_lock: decoded 48 kHz stereo, between ring_read and ring_write (counting frames,
// not wrapping; the ring's place is the count modulo RING_FRAMES).
static SDL_Mutex *ring_lock;
static int16_t ring[RING_FRAMES * 2];
static uint32_t ring_read;
static uint32_t ring_write;
// Whether the track is playing: false once one not looping is done and the mixer has had all of it, or stopped.
static volatile boolean playing = false;
// Hexen's pause (I_CDMusStop, I_CDMusResume): the mixer takes nothing meanwhile, and the track waits where it is.
static volatile boolean paused = false;
// Hexen's music volume, 0 to 255 (snd_MusicVolume * 16), as a gain out of 256 for the mixer.
static volatile int gain = 192;

// The mixer's side, on SDL's audio thread: adds what's decoded into the mix, silence if there isn't enough yet.
static void CDMus_Generate(int32_t *mix, int frames)
{
    if (paused)
    {
        return;
    }

    const int volume = gain;

    SDL_LockMutex(ring_lock);

    uint32_t available = ring_write - ring_read;
    const int count = (int) (available < (uint32_t) frames ? available : (uint32_t) frames);

    for (int f = 0; f < count; f++)
    {
        const int16_t *const frame = &ring[((ring_read + (uint32_t) f) % RING_FRAMES) * 2];

        mix[f * 2] += (frame[0] * volume) >> 8;
        mix[f * 2 + 1] += (frame[1] * volume) >> 8;
    }

    ring_read += (uint32_t) count;

    SDL_UnlockMutex(ring_lock);

    if (count > 0)
    {
        // The decoder may be waiting for room.
        SDL_SignalCondition(request_wake);
    }
}

// The decoder thread's side.

// The track's file, read whole, and its decoder.
static void *file_data = NULL;
static cdmus_decoder_t *decoder = NULL;
static int playing_track = 0;
static boolean looping = false;
static boolean decoder_done = false;

// From the file's rate to the mixer's, a straight line between each two of the file's frames: the step from one
// output frame to the next in the file's frames (16.16), where the next output frame is between in[0] and in[1], and
// in[0] the last frame of the block before.
static uint32_t resample_step;
static uint32_t resample_position;
static int16_t in_frames[(DECODE_FRAMES + 1) * 2];
static int16_t out_frames[BLOCK_OUT_FRAMES * 2];
static boolean have_previous;

static void CloseTrack(void)
{
    CDMus_CloseDecoder(decoder);
    decoder = NULL;
    free(file_data);
    file_data = NULL;
    playing_track = 0;
}

// Reads the track's file whole and opens its decoder; false if it can't.
static boolean OpenTrack(int track)
{
    char path[64];
    FILE *file;
    long length;
    const Uint64 started_at = SDL_GetTicks();

    M_snprintf(path, sizeof(path), MUSIC_FOLDER "/%s", track_names[track]);

    file = fopen(path, "rb");
    if (file == NULL)
    {
        printf("cdmus: can't open %s\n", path);
        return false;
    }

    fseek(file, 0, SEEK_END);
    length = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (length <= 0 || (file_data = malloc((size_t) length)) == NULL)
    {
        printf("cdmus: can't read %s (%ld bytes)\n", path, length);
        fclose(file);
        return false;
    }

    const size_t got = fread(file_data, 1, (size_t) length, file);
    fclose(file);

    if (got != (size_t) length)
    {
        printf("cdmus: read %u of %s's %ld bytes\n", (unsigned) got, path, length);
        free(file_data);
        file_data = NULL;
        return false;
    }

    decoder = CDMus_OpenDecoder(file_data, (size_t) length, track_files[track] == TRACK_FILE_MP3);
    if (decoder == NULL)
    {
        printf("cdmus: %s isn't an %s file the game can play\n", path,
               track_files[track] == TRACK_FILE_MP3 ? "MP3" : "OGG Vorbis");
        free(file_data);
        file_data = NULL;
        return false;
    }

    if (CDMus_Rate(decoder) < MIN_FILE_RATE || CDMus_Rate(decoder) > 192000)
    {
        printf("cdmus: %s is at %i Hz, which the game can't play\n", path, CDMus_Rate(decoder));
        CloseTrack();
        return false;
    }

    resample_step = (uint32_t) (((uint64_t) CDMus_Rate(decoder) << 16) / (uint64_t) I_SoundMixRate());
    resample_position = 0;
    have_previous = false;
    playing_track = track;

    printf("cdmus: track %02i, %s, %i Hz, %s, %ld KB, ready in %u ms\n", track, path, CDMus_Rate(decoder),
           CDMus_Channels(decoder) == 1 ? "mono" : "stereo", length / 1024,
           (unsigned) (SDL_GetTicks() - started_at));
    return true;
}

// Decodes a block and puts it in the ring at the mixer's rate; false when there's no more (a track not looping, at
// its end). Called with room in the ring for what a block can make. A block decoded as the game asks for another
// track is dropped (request taken is no longer the newest), so not a moment of the old one is heard.
static boolean DecodeBlock(unsigned int taken)
{
    int16_t *const out = out_frames;
    int got = CDMus_Decode(decoder, in_frames + 2, DECODE_FRAMES);

    if (got <= 0 && looping)
    {
        // The end: from the start again, the line from the last frame to the first unbroken.
        if (CDMus_Rewind(decoder))
        {
            got = CDMus_Decode(decoder, in_frames + 2, DECODE_FRAMES);
        }
    }

    if (got <= 0)
    {
        return false;
    }

    if (!have_previous)
    {
        in_frames[0] = in_frames[2];
        in_frames[1] = in_frames[3];
        have_previous = true;
    }

    // in_frames[0 .. got] (got + 1 frames, the first the block before's last): each output frame between two of them.
    const uint32_t end = (uint32_t) got << 16;
    int count = 0;

    while (resample_position < end && count < BLOCK_OUT_FRAMES)
    {
        const uint32_t index = resample_position >> 16;
        const int32_t frac = (int32_t) (resample_position & 0xffff);
        const int16_t *const a = &in_frames[index * 2];
        const int16_t *const b = a + 2;

        out[count * 2] = (int16_t) (a[0] + (((b[0] - a[0]) * frac) >> 16));
        out[count * 2 + 1] = (int16_t) (a[1] + (((b[1] - a[1]) * frac) >> 16));
        count++;
        resample_position += resample_step;
    }

    resample_position -= end;
    in_frames[0] = in_frames[got * 2];
    in_frames[1] = in_frames[got * 2 + 1];

    SDL_LockMutex(ring_lock);
    if (taken != request_number)
    {
        count = 0;
    }
    for (int f = 0; f < count; f++)
    {
        int16_t *const frame = &ring[((ring_write + (uint32_t) f) % RING_FRAMES) * 2];

        frame[0] = out[f * 2];
        frame[1] = out[f * 2 + 1];
    }
    ring_write += (uint32_t) count;
    SDL_UnlockMutex(ring_lock);

    return true;
}

static uint32_t RingFree(void)
{
    SDL_LockMutex(ring_lock);
    const uint32_t used = ring_write - ring_read;
    SDL_UnlockMutex(ring_lock);
    return RING_FRAMES - used;
}

static void FlushRing(void)
{
    SDL_LockMutex(ring_lock);
    ring_read = ring_write;
    SDL_UnlockMutex(ring_lock);
}

static int SDLCALL DecoderThread(void *unused)
{
    unsigned int taken = 0;
    // What a block can make at most at the mixer's rate, from a file of any rate down to 8 kHz.
    const uint32_t block_room = BLOCK_OUT_FRAMES;

    (void) unused;

    // Off the game's hardware thread, onto another core's: the thread starts on its creator's (xsdk/thread.h).
    {
        const uint32_t here = xsdk_thread_hardware_thread();
        const uint32_t there = (here + 2) % XSDK_HARDWARE_THREADS;

        if (NT_SUCCESS(xsdk_thread_move(there)))
        {
            printf("cdmus: decoding on hardware thread %u\n", (unsigned) there);
        }
    }

    for (;;)
    {
        int track;
        boolean loop;
        boolean new_request;

        SDL_LockMutex(request_lock);
        for (;;)
        {
            new_request = request_number != taken;

            if (new_request || (decoder != NULL && !decoder_done && RingFree() >= block_room))
            {
                break;
            }

            // Waits for a request, or the mixer making room; looks again now and then in any case.
            SDL_WaitConditionTimeout(request_wake, request_lock, 50);
        }
        track = request_track;
        loop = request_loop;
        taken = request_number;
        SDL_UnlockMutex(request_lock);

        if (new_request)
        {
            CloseTrack();
            FlushRing();
            decoder_done = false;
            looping = loop;

            if (track > 0 && OpenTrack(track))
            {
                playing = true;
            }
            else
            {
                if (track > 0)
                {
                    // A file the game can't play is taken as no file from now on: Hexen's sound code sees the track
                    // stop, and plays the AdLib song in its place (hexen/s_sound.c, S_UpdateSounds).
                    track_files[track] = TRACK_FILE_NONE;
                    printf("cdmus: track %02i's AdLib song plays instead\n", track);
                }
                playing = false;
            }
            continue;
        }

        if (!DecodeBlock(taken))
        {
            decoder_done = true;
            printf("cdmus: track %02i ended\n", playing_track);
        }
    }

    return 0;
}

// Lists the music folder: trackNN.ogg or .mp3, the disc's numbering, OGG where a track has both.
static void ListTracks(void)
{
    DIR *dir = opendir(MUSIC_FOLDER);
    struct dirent *entry;
    int count = 0;
    int lowest = MAX_TRACKS;
    int highest = 0;

    listed = true;

    if (dir == NULL)
    {
        printf("cdmus: no %s folder beside the game, so the AdLib music plays\n", MUSIC_FOLDER);
        return;
    }

    while ((entry = readdir(dir)) != NULL)
    {
        const char *name = entry->d_name;
        const char *p = name;
        const char *dot = strrchr(name, '.');
        int number = 0;
        int digits = 0;
        track_file_t type;

        if (strncasecmp(p, "track", 5) != 0 || dot == NULL)
        {
            continue;
        }
        p += 5;
        while (*p == ' ' || *p == '_' || *p == '-')
        {
            p++;
        }
        while (isdigit((unsigned char) *p) && digits < 3)
        {
            number = number * 10 + (*p - '0');
            p++;
            digits++;
        }
        if (digits == 0 || p != dot || number <= 0 || number >= MAX_TRACKS)
        {
            continue;
        }

        if (!strcasecmp(dot, ".ogg"))
        {
            type = TRACK_FILE_OGG;
        }
        else if (!strcasecmp(dot, ".mp3"))
        {
            type = TRACK_FILE_MP3;
        }
        else
        {
            continue;
        }

        // OGG over MP3, for its clean loop.
        if (track_files[number] == TRACK_FILE_OGG && type == TRACK_FILE_MP3)
        {
            continue;
        }

        if (track_files[number] == TRACK_FILE_NONE)
        {
            count++;
        }
        track_files[number] = type;
        free(track_names[number]);
        track_names[number] = M_StringDuplicate(name);

        if (number < lowest) lowest = number;
        if (number > highest) highest = number;
    }

    closedir(dir);

    if (count == 0)
    {
        printf("cdmus: no trackNN.ogg or .mp3 files in %s, so the AdLib music plays\n", MUSIC_FOLDER);
    }
    else
    {
        printf("cdmus: %i tracks in %s, %i to %i\n", count, MUSIC_FOLDER, lowest, highest);
        if (track_files[1] != TRACK_FILE_NONE && track_files[2] == TRACK_FILE_NONE)
        {
            // A ripper that counts the audio tracks from 1, where the disc's first is its data track.
            printf("cdmus: there's a track 1 but no track 2: the disc's music starts at track 2, so the files may "
                   "need renumbering, each one up\n");
        }
    }
}

// Lists the folder, and starts the decoder thread and the mixer's part; -1 if there's no mixer.
int I_CDMusInit(void)
{
    if (!listed)
    {
        ListTracks();
    }

    if (started)
    {
        return 0;
    }

    if (I_SoundMixRate() <= 0)
    {
        printf("cdmus: no sound, so no CD music\n");
        return -1;
    }

    request_lock = SDL_CreateMutex();
    request_wake = SDL_CreateCondition();
    ring_lock = SDL_CreateMutex();

    if (request_lock == NULL || request_wake == NULL || ring_lock == NULL
        || SDL_CreateThread(DecoderThread, "hexen360 cd music", NULL) == NULL)
    {
        printf("cdmus: can't start: %s\n", SDL_GetError());
        return -1;
    }

    if (!I_SetCDMusicGenerator(CDMus_Generate))
    {
        printf("cdmus: no mixer\n");
        return -1;
    }

    started = true;
    return 0;
}

void I_CDMusPrintStartup(void)
{
}

int I_CDMusPlayLoop(int track, boolean loop)
{
    if (!started)
    {
        return -1;
    }

    if (track > 0 && (track >= MAX_TRACKS || track_files[track] == TRACK_FILE_NONE))
    {
        printf("cdmus: no file for track %02i in %s, so its AdLib song plays\n", track, MUSIC_FOLDER);
        return -1;
    }

    SDL_LockMutex(request_lock);
    request_track = track;
    request_loop = loop;
    request_number++;
    // What's playing stops now, not when the decoder gets to the request.
    playing = track > 0;
    paused = false;
    SDL_SignalCondition(request_wake);
    SDL_UnlockMutex(request_lock);

    FlushRing();
    return 0;
}

int I_CDMusPlay(int track)
{
    return I_CDMusPlayLoop(track, true);
}

boolean I_CDMusIsPlaying(void)
{
    if (!started || !playing)
    {
        return false;
    }

    if (decoder_done)
    {
        // A track not looping is over once the mixer has had all of it.
        SDL_LockMutex(ring_lock);
        const boolean left = ring_write != ring_read;
        SDL_UnlockMutex(ring_lock);
        if (!left)
        {
            playing = false;
        }
    }

    return playing;
}

// Hexen pauses the CD with these when the game pauses, and when it quits.
int I_CDMusStop(void)
{
    paused = true;
    return 0;
}

int I_CDMusResume(void)
{
    paused = false;
    return 0;
}

// volume is 0 to 255 (Hexen's music volume, 0 to 15, times 16). The CD's tracks are mastered loud, so the loudest
// gives three quarters of their level, to sit beside the sound effects as the AdLib music does.
int I_CDMusSetVolume(int volume)
{
    if (volume < 0)
    {
        volume = 0;
    }
    if (volume > 240)
    {
        volume = 240;
    }

    gain = volume * 192 / 240;
    return 0;
}

int I_CDMusFirstTrack(void)
{
    for (int t = 1; t < MAX_TRACKS; t++)
    {
        if (track_files[t] != TRACK_FILE_NONE)
        {
            return t;
        }
    }
    return 0;
}

int I_CDMusLastTrack(void)
{
    for (int t = MAX_TRACKS - 1; t > 0; t--)
    {
        if (track_files[t] != TRACK_FILE_NONE)
        {
            return t;
        }
    }
    return 0;
}

// Hexen's own loop (s_sound.c) timed tracks by their length; the decoder loops them here, so it isn't used.
int I_CDMusTrackLength(int track)
{
    (void) track;
    return 0;
}
