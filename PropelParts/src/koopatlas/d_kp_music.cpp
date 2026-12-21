#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_music.hpp>
#include <constants/sound_list.h>
#include <game/bases/d_dvd.hpp>
#include <game/snd/snd_audio_mgr.hpp>
#include <nw4r/db/db_Exception.h>
#include <nw4r/snd/snd_SoundHandle.h>
#include <nw4r/snd/snd_StrmSoundHandle.h>

#define MUSIC_REPORT
//#define MUSIC_DEBUG

#ifdef MUSIC_REPORT
#define MusicReport OSReport
#else
#define MusicReport(...)
#endif

#ifdef MUSIC_DEBUG
#define MusicDebug OSReport
#else
#define MusicDebug(...)
#endif

// Hack
void startStrmSound(SndAudioMgr *, nw4r::snd::StrmSoundHandle *handle, unsigned int, unsigned long);

static nw4r::snd::SoundHandle test;
static nw4r::snd::StrmSoundHandle s_handle(&test);
static bool s_playing = false;

static nw4r::snd::SoundHandle s_starHandle;
static bool s_starPlaying = false;

static int s_song = -1;
static int s_nextSong = -1;

static int s_countdownToSwitch = -1;
static int s_countdownToFadeIn = -1;

static dDvd::loader_c s_adpcmInfoLoader;

#define FADE_OUT_LEN 30
#define FADE_IN_LEN 30
#define BUFFER_CLEAR_DELAY 60

u8 hijackMusicWithSongName(const char *songName, int themeID, bool hasFast, int channelCount, int trackCount, int *wantRealStreamID);

void dKPMusic::play(int id) {
    // Switch track
    if (s_playing) {
        MusicReport("Trying to switch to song %d (Current one is %d)...\n", id, s_song);
        if ((s_song == id && s_nextSong == -1) || s_nextSong == id) {
            MusicReport("This song is already playing or is scheduled. Not gonna do that.\n");
        } else if (s_countdownToSwitch >= 0) {
            MusicReport("We were already going to switch tracks, but the rstm hasn't been changed yet, so the next song is being changed to this one\n");
            s_nextSong = id;
        } else {
            MusicReport("Will switch; Fading out current track 2 over %d frames\n", FADE_OUT_LEN);
            if (s_handle.IsAttachedSound()) {
                s_handle.detail_GetAttachedSound()->SetTrackVolume(1 << 1, 0.0f, FADE_OUT_LEN);
            }

            s_nextSong = id;
            s_countdownToSwitch = FADE_OUT_LEN;
        }

    // New track
    } else {
        MusicReport("Playing song %d from the start.\n", id);

        int realStreamID;
        char brstmName[8];
        sprintf(brstmName, "map%d", id);
        hijackMusicWithSongName(brstmName, -1, false, 4, 2, &realStreamID);

        startStrmSound(SndAudioMgr::sInstance, &s_handle, realStreamID, 1);

        s_playing = true;
        s_song = id;
    }
}

extern "C" void AxVoice_SetADPCM(void *axVoice, void *adpcm);
extern "C" void Voice_SetADPCMLoop(void *voice, int channel, void *adpcmLoop);

bool dKPMusic::loadInfo() {
    return s_adpcmInfoLoader.request("/MapADPCMInfo.bin", 0, nullptr);
}

void dKPMusic::execute() {
    if (!s_playing) {
        return;
    }

    if (s_handle.detail_GetAttachedSound() == nullptr) {
        MusicDebug("SOUND IS NOT PLAYING!\n");
        return;
    }

    if (s_countdownToSwitch >= 0) {
        s_countdownToSwitch--;
        if (s_countdownToSwitch == 0) {
            MusicDebug("Switching brstm files to song %d.\n", s_nextSong);

            char brstmPath[48];
            sprintf(brstmPath, "/Sound/new/map%d.er", s_nextSong);

            // TODO: Use proper headers for this
            u8 *sound = (u8*)(s_handle.detail_GetAttachedSound());
            u8 *player = sound + 0x110;
            u8 **fileStreamPointer = (u8**)(player + 0x808);
            u8 *fileStream = *fileStreamPointer;
            DVDFileInfo *fileInfo = (DVDFileInfo*)(fileStream + 0x28);

            if (fileInfo->block.state == 1) {
                MusicReport("Was reading chunk, will try again next frame...\n");
                s_countdownToSwitch++;
                return;
            }

            if (s_nextSong > 0) {
                s_countdownToFadeIn = BUFFER_CLEAR_DELAY;
            }

            DVDCancel(&fileInfo->block);
            bool result = DVDFastOpen(DVDConvertPathToEntrynum(brstmPath), fileInfo);

            MusicDebug("StrmSound is at %p, StrmPlayer is at %p, FileStream pointer is at %p, FileStream is at %p, FileInfo is at %p\n", sound, player, fileStreamPointer, fileStream, fileInfo);
            MusicDebug("Changed to name %s. FastOpen returned: %d\n", brstmPath, result);

            u8 *trackArray = player + 0xB58;
            u8 *track = (trackArray + (0x38 * 1));
            u8 **voicePointer = (u8**)(track + 4);
            u8 *voice = *voicePointer;
            MusicDebug("Track Array: %p; Track: %p; Voice Pointer: %p; Voice: %p\n", trackArray, track, voicePointer, voice);

            for (int i = 0; i < 2; i++) {
                int sourceBlockID = (s_nextSong * 2) + i;
                u8 *sourceData = ((u8*)(s_adpcmInfoLoader.getBuffer())) + (0x30 * sourceBlockID);
                MusicDebug("Using ADPCM data for channel %d from block %d, data at %p\n", i, sourceBlockID, sourceData);

                if (!voice) {
                    continue;
                }

                Voice_SetADPCMLoop(voice, i, sourceData + 0x28);

                // Loop through all axVoices
                for (int j = 0; j < 4; j++) {
                    int axVoiceID = (i * 4) + j;
                    u8 **axVoicePointer = (u8**)(voice + 0xC + (axVoiceID * 4));
                    u8 *axVoice = *axVoicePointer;
                    MusicDebug("Setting AxVoice ID %d, with pointer at %p, located at %p\n", axVoiceID, axVoicePointer, axVoice);

                    if (axVoice) {
                        AxVoice_SetADPCM(axVoice, sourceData);
                    }
                }
            }

            MusicReport("All done\n");
            s_song = s_nextSong;
            s_nextSong = -1;
        }

    } else if (s_countdownToFadeIn >= 0) {
        s_countdownToFadeIn--;
        if (s_countdownToFadeIn == 0) {
            MusicReport("Going to fade in the second track now!\n");
            if (s_handle.IsAttachedSound()) {
                s_handle.detail_GetAttachedSound()->SetTrackVolume(1 << 1, 1.0f, FADE_OUT_LEN);
            }
        }
    }
}

void dKPMusic::stop() {
    if (!s_playing) {
        return;
    }

    MusicReport("Stopping song\n");

    s_playing = false;
    s_song = -1;
    s_nextSong = -1;
    s_countdownToSwitch = -1;
    s_countdownToFadeIn = -1;

    if (s_handle.IsAttachedSound()) {
        s_handle.Stop(30);
    }

    if (s_starHandle.IsAttachedSound()) {
        s_starHandle.Stop(15);
    }
}

void dKPMusic::playStarMusic() {
    if (s_starPlaying) {
        return;
    }

    SndAudioMgr::sInstance->startSound(&s_starHandle, SE_BGM_CS_STAR, 1);
    s_starPlaying = true;
}

void dKPMusic::stopStarMusic() {
	if (!s_starPlaying) {
		return;
    }

	if (s_starHandle.IsAttachedSound()) {
		s_starHandle.Stop(15);
    }

	s_starPlaying = false;
}
#endif
