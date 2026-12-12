"""Generate sample/tone.aiff and sample/tone.wav: 16-bit mono, 8000 Hz,
4096 frames of a 440 Hz sine plus its 2nd and 3rd harmonics (amplitudes 1,
0.5, 0.25).  Both files hold the same samples.

usage: uv run python -I tests/gen_tone.py sample/tone.aiff sample/tone.wav
Only the standard library is used; the output is fully deterministic.
"""
import math
import struct
import sys
import wave

RATE = 8000
FRAMES = 4096
F0 = 440.0


def ieee_extended(x):
    """80-bit IEEE 754 extended precision, big endian (AIFF COMM sampleRate)."""
    if x == 0:
        return bytes(10)
    exp = math.frexp(x)[1] - 1          # x = m * 2**exp, 1 <= m < 2
    mant = int(x / 2.0 ** exp * 2 ** 63)  # 64-bit mantissa with explicit leading 1
    return struct.pack(">HQ", exp + 16383, mant)


def main(path, wav_path):
    samples = []
    for i in range(FRAMES):
        t = i / RATE
        v = (math.sin(2 * math.pi * F0 * t)
             + 0.5 * math.sin(2 * math.pi * 2 * F0 * t)
             + 0.25 * math.sin(2 * math.pi * 3 * F0 * t))
        samples.append(int(round(v / 1.75 * 20000)))
    pcm = struct.pack(">%dh" % FRAMES, *samples)
    comm = struct.pack(">hIh", 1, FRAMES, 16) + ieee_extended(RATE)
    ssnd = struct.pack(">II", 0, 0) + pcm
    body = (b"AIFF"
            + b"COMM" + struct.pack(">I", len(comm)) + comm
            + b"SSND" + struct.pack(">I", len(ssnd)) + ssnd)
    with open(path, "wb") as f:
        f.write(b"FORM" + struct.pack(">I", len(body)) + body)
    with wave.open(wav_path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(struct.pack("<%dh" % FRAMES, *samples))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
