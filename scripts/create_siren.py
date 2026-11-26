"""Generate a nuclear alarm siren WAV file (WAV, 44.1kHz, 16-bit mono, 2 min)."""
import wave, struct, math

SAMPLE_RATE = 44100
DURATION = 120  # seconds
FREQ_START = 150
FREQ_END = 900
AMPLITUDE = 32000

with wave.open("nuclear_siren.wav", "w") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(SAMPLE_RATE)
    for i in range(int(SAMPLE_RATE * DURATION)):
        t = i / SAMPLE_RATE
        # Sawtooth sweep up and down
        sweep = (math.sin(2 * math.pi * (FREQ_START + (FREQ_END - FREQ_START) * (i / (SAMPLE_RATE * DURATION))) * t)
                 + math.sin(2 * math.pi * FREQ_START * t * 1.5))
        val = int(AMPLITUDE * 0.7 * sweep / 2)
        val = max(-32768, min(32767, val))
        w.writeframes(struct.pack("<h", val))

print("Created nuclear_siren.wav")
