/*
 * sound.c
 * Reading WAV and AIFF files, writing WAV files (16-bit PCM).
 *
 * The whole file is read into memory and parsed there, so the chunk order
 * does not matter.  Supported input:
 *   WAV : RIFF/WAVE, format tag 1 (PCM) or 0xFFFE (extensible, PCM subformat)
 *   AIFF: FORM/AIFF, and FORM/AIFC with compression NONE or sowt
 * always with 16 bits per sample.
 */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "sound.h"

/* ---------------------------------------------------------------- input */

static unsigned char* slurp(FILE* in, size_t* len)
{
  size_t cap = 1 << 16, n = 0, got;
  unsigned char* buf = malloc(cap);

  if (buf == NULL)
    return NULL;
  while ((got = fread(buf + n, 1, cap - n, in)) > 0) {
    n += got;
    if (n == cap) {
      unsigned char* nb = realloc(buf, cap * 2);
      if (nb == NULL) {
        free(buf);
        return NULL;
      }
      buf = nb;
      cap *= 2;
    }
  }
  *len = n;
  return buf;
}

static unsigned long le32(const unsigned char* p)
{
  return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
         ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static unsigned int le16(const unsigned char* p)
{
  return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static unsigned long be32(const unsigned char* p)
{
  return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
         ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

static unsigned int be16(const unsigned char* p)
{
  return ((unsigned int)p[0] << 8) | (unsigned int)p[1];
}

/* 80-bit IEEE 754 extended precision, big endian (AIFF sample rate) */
static double ieee_extended(const unsigned char* p)
{
  int expon = ((p[0] & 0x7f) << 8) | p[1];
  unsigned long hi = be32(p + 2), lo = be32(p + 6);
  double v;

  if (expon == 0 && hi == 0 && lo == 0)
    v = 0.0;
  else if (expon == 0x7fff)
    v = HUGE_VAL;
  else
    v = ldexp((double)hi, expon - 16383 - 31) +
        ldexp((double)lo, expon - 16383 - 63);
  return (p[0] & 0x80) ? -v : v;
}

static void set_comment(char* comment, const unsigned char* p, size_t n)
{
  if (comment == NULL)
    return;
  if (n >= SOUND_MAX_COMMENT)
    n = SOUND_MAX_COMMENT - 1;
  memcpy(comment, p, n);
  comment[n] = '\0';
}

static int16* copy_samples(const unsigned char* p, unsigned long count,
                           int big_endian)
{
  int16* data = malloc(sizeof(int16) * (count ? count : 1));
  unsigned long i;

  if (data == NULL) {
    fprintf(stderr, "error! cannot allocate memory for %lu samples.\n", count);
    return NULL;
  }
  for (i = 0; i < count; i++, p += 2) {
    unsigned int u = big_endian ? be16(p) : le16(p);
    data[i] = (int16)(u >= 0x8000 ? (long)u - 0x10000 : (long)u);
  }
  return data;
}

static int16* parse_wav(const unsigned char* buf, size_t len, SoundInfo* info,
                        char* comment)
{
  size_t pos = 12, end = 8 + le32(buf + 4);
  const unsigned char* pcm = NULL;
  unsigned long pcm_len = 0;
  int have_fmt = 0;

  if (end > len)
    end = len;  /* tolerate a wrong RIFF size (e.g. an unfinished file) */
  while (pos + 8 <= end) {
    const unsigned char* id = buf + pos;
    unsigned long size = le32(buf + pos + 4);
    const unsigned char* body = buf + pos + 8;

    if (size > end - pos - 8)
      size = end - pos - 8;  /* truncated chunk */
    if (memcmp(id, "fmt ", 4) == 0) {
      unsigned int tag;
      if (size < 16) {
        fprintf(stderr, "error! WAV fmt chunk is too short.\n");
        return NULL;
      }
      tag = le16(body);
      if (tag == 0xFFFE && size >= 26)
        tag = le16(body + 24);  /* subformat GUID starts with the format tag */
      if (tag != 1) {
        fprintf(stderr, "error! WAV format %u is not supported (only PCM).\n", tag);
        return NULL;
      }
      info->numChannels = (int)le16(body + 2);
      info->sampleRate = (double)le32(body + 4);
      info->sampleSize = (int)le16(body + 14);
      have_fmt = 1;
    } else if (memcmp(id, "data", 4) == 0) {
      pcm = body;
      pcm_len = size;
    } else if (memcmp(id, "LIST", 4) == 0 && size >= 4 &&
               memcmp(body, "INFO", 4) == 0) {
      size_t q = 4;
      while (q + 8 <= size) {
        unsigned long sub = le32(body + q + 4);
        if (sub > size - q - 8)
          sub = size - q - 8;
        if (memcmp(body + q, "ICMT", 4) == 0) {
          size_t n = 0;
          while (n < sub && body[q + 8 + n] != '\0')
            n++;
          set_comment(comment, body + q + 8, n);
        }
        q += 8 + sub + (sub & 1);
      }
    }
    pos += 8 + size + (size & 1);
  }

  if (!have_fmt || pcm == NULL) {
    fprintf(stderr, "error! WAV file without %s chunk.\n",
            have_fmt ? "data" : "fmt");
    return NULL;
  }
  if (info->sampleSize != 16 || info->numChannels < 1) {
    fprintf(stderr, "error! only 16-bit PCM is supported (%d bit, %d channels).\n",
            info->sampleSize, info->numChannels);
    return NULL;
  }
  info->numSampleFrames = pcm_len / (2UL * (unsigned long)info->numChannels);
  return copy_samples(pcm, info->numSampleFrames * info->numChannels, 0);
}

static int16* parse_aiff(const unsigned char* buf, size_t len, SoundInfo* info,
                         char* comment)
{
  size_t pos = 12, end = 8 + be32(buf + 4);
  int aifc = memcmp(buf + 8, "AIFC", 4) == 0;
  int little = 0, have_comm = 0;
  const unsigned char* ssnd = NULL;
  unsigned long ssnd_len = 0;

  if (end > len)
    end = len;
  while (pos + 8 <= end) {
    const unsigned char* id = buf + pos;
    unsigned long size = be32(buf + pos + 4);
    const unsigned char* body = buf + pos + 8;

    if (size > end - pos - 8)
      size = end - pos - 8;
    if (memcmp(id, "COMM", 4) == 0) {
      if (size < 18) {
        fprintf(stderr, "error! AIFF COMM chunk is too short.\n");
        return NULL;
      }
      info->numChannels = (int)be16(body);
      info->numSampleFrames = be32(body + 2);
      info->sampleSize = (int)be16(body + 6);
      info->sampleRate = ieee_extended(body + 8);
      if (aifc) {
        if (size >= 22 && memcmp(body + 18, "sowt", 4) == 0) {
          little = 1;
        } else if (size < 22 || memcmp(body + 18, "NONE", 4) != 0) {
          fprintf(stderr, "error! compressed AIFC is not supported.\n");
          return NULL;
        }
      }
      have_comm = 1;
    } else if (memcmp(id, "SSND", 4) == 0 && size >= 8) {
      unsigned long offset = be32(body);
      if (offset > size - 8)
        offset = size - 8;
      ssnd = body + 8 + offset;
      ssnd_len = size - 8 - offset;
    } else if (memcmp(id, "APPL", 4) == 0 && size >= 4) {
      size_t n = 0;
      while (n < size - 4 && body[4 + n] != '\0')
        n++;
      set_comment(comment, body + 4, n);
    }
    pos += 8 + size + (size & 1);
  }

  if (!have_comm || ssnd == NULL) {
    fprintf(stderr, "error! AIFF file without %s chunk.\n",
            have_comm ? "SSND" : "COMM");
    return NULL;
  }
  if (info->sampleSize != 16 || info->numChannels < 1) {
    fprintf(stderr, "error! only 16-bit PCM is supported (%d bit, %d channels).\n",
            info->sampleSize, info->numChannels);
    return NULL;
  }
  if (info->numSampleFrames > ssnd_len / (2UL * (unsigned long)info->numChannels))
    info->numSampleFrames = ssnd_len / (2UL * (unsigned long)info->numChannels);
  return copy_samples(ssnd, info->numSampleFrames * info->numChannels, !little);
}

int16* read_sound(FILE* in, SoundInfo* info, char* comment)
{
  size_t len = 0;
  unsigned char* buf = slurp(in, &len);
  int16* data = NULL;

  if (comment != NULL)
    comment[0] = '\0';
  if (buf == NULL) {
    fprintf(stderr, "error! cannot read the sound file.\n");
    return NULL;
  }
  if (len >= 12 && memcmp(buf, "RIFF", 4) == 0 && memcmp(buf + 8, "WAVE", 4) == 0)
    data = parse_wav(buf, len, info, comment);
  else if (len >= 12 && memcmp(buf, "FORM", 4) == 0 &&
           (memcmp(buf + 8, "AIFF", 4) == 0 || memcmp(buf + 8, "AIFC", 4) == 0))
    data = parse_aiff(buf, len, info, comment);
  else
    fprintf(stderr, "error! the file is neither WAV nor AIFF.\n");
  free(buf);
  return data;
}

/* --------------------------------------------------------------- output */

static void put_le32(FILE* out, unsigned long v)
{
  putc((int)(v & 0xff), out);
  putc((int)((v >> 8) & 0xff), out);
  putc((int)((v >> 16) & 0xff), out);
  putc((int)((v >> 24) & 0xff), out);
}

static void put_le16(FILE* out, unsigned int v)
{
  putc((int)(v & 0xff), out);
  putc((int)((v >> 8) & 0xff), out);
}

int write_wav(FILE* out, const SoundInfo* info, const int16* data,
              const char* comment)
{
  unsigned long channels = (unsigned long)info->numChannels;
  unsigned long count = info->numSampleFrames * channels;
  unsigned long data_bytes = count * 2;
  unsigned long rate = (unsigned long)lround(info->sampleRate);
  size_t clen = (comment != NULL) ? strlen(comment) : 0;
  unsigned long icmt = clen ? clen + 1 : 0;            /* with the NUL */
  unsigned long list = clen ? 4 + 8 + icmt + (icmt & 1) : 0;
  unsigned long riff = 4 + (8 + 16) + (list ? 8 + list : 0) +
                       8 + data_bytes + (data_bytes & 1);
  unsigned long i;

  if (fabs(info->sampleRate - (double)rate) > 1e-6 * info->sampleRate)
    fprintf(stderr, "warning: sample rate %g Hz is written as %lu Hz in the WAV header.\n",
            info->sampleRate, rate);
  if (info->sampleRate < SOUND_LOW_RATE)
    fprintf(stderr,
            "warning: the sample rate is only %g Hz, so the sound has nothing above %g Hz.\n"
            "  The rate is twice the highest frequency of the impedance; for listening,\n"
            "  compute it up to 22050 Hz (calcimp -m 22050, then imp2impls) to get 44100 Hz.\n",
            info->sampleRate, info->sampleRate / 2);

  fputs("RIFF", out);
  put_le32(out, riff);
  fputs("WAVE", out);

  fputs("fmt ", out);
  put_le32(out, 16);
  put_le16(out, 1);                       /* PCM */
  put_le16(out, (unsigned int)channels);
  put_le32(out, rate);
  put_le32(out, rate * channels * 2);     /* bytes per second */
  put_le16(out, (unsigned int)(channels * 2));  /* block align */
  put_le16(out, 16);                      /* bits per sample */

  if (list) {
    fputs("LIST", out);
    put_le32(out, list);
    fputs("INFO", out);
    fputs("ICMT", out);
    put_le32(out, icmt);
    fwrite(comment, 1, clen + 1, out);
    if (icmt & 1)
      putc(0, out);
  }

  fputs("data", out);
  put_le32(out, data_bytes);
  for (i = 0; i < count; i++)
    put_le16(out, (unsigned int)(unsigned short)data[i]);
  if (data_bytes & 1)
    putc(0, out);

  return ferror(out) ? -1 : 0;
}
