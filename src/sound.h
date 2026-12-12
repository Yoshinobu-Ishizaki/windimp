/*
 * sound.h
 * Reading WAV and AIFF files, writing WAV files (16-bit PCM).
 * Replaces the former aiff.c / read_aiff.c / write_aiff.c.
 */
#ifndef SOUND_H
#define SOUND_H

#include <stdio.h>

typedef short int16;

#define SOUND_MAX_COMMENT 1024  /* size of the comment buffer callers pass in */
#define SOUND_LOW_RATE 8000.0  /* write_wav() warns below this sample rate (Hz) */

typedef struct {
  int numChannels;
  unsigned long numSampleFrames;
  int sampleSize;        /* bits per sample; only 16 is supported */
  double sampleRate;     /* Hz */
} SoundInfo;

/*
 * Read a WAV (RIFF/WAVE, PCM) or AIFF (FORM/AIFF) file, detected from its
 * first bytes.  Returns the interleaved 16-bit samples (malloc'ed, the caller
 * frees them) or NULL after printing an error to stderr.  If comment is not
 * NULL it receives the text of the WAV LIST/INFO ICMT chunk or the AIFF APPL
 * chunk (empty if there is none); it must hold SOUND_MAX_COMMENT bytes.
 * Open the file in binary mode ("rb").
 */
int16* read_sound(FILE* in, SoundInfo* info, char* comment);

/*
 * Write a 16-bit PCM WAV file.  The sample rate is rounded to an integer
 * (the WAV header stores it as one); a rate below SOUND_LOW_RATE gives a
 * warning on stderr (the sound is meant to be listened to).  comment (may be
 * NULL or empty) is stored in a LIST/INFO ICMT chunk.  Open the file in binary mode ("wb").
 * Returns 0 on success, -1 on a write error.
 */
int write_wav(FILE* out, const SoundInfo* info, const int16* data,
              const char* comment);

#endif /* SOUND_H */
