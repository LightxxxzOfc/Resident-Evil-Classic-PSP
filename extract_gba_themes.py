import struct, math, wave, os

# Sintetiza 32s de áudio estéreo 44100 Hz com timbre clássico GBA (2 canais Pulse + Wave + Bass)
SAMPLE_RATE = 44100
DURATION = 32

def render_theme(filename, melody_notes, bass_notes, tempo_bpm):
    total_samples = SAMPLE_RATE * DURATION
    beat_samples = int(SAMPLE_RATE * 60.0 / tempo_bpm)
    step_samples = beat_samples // 2  # colcheias

    with wave.open(filename, 'w') as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)

        buf = bytearray(total_samples * 4)
        for i in range(total_samples):
            step = (i // step_samples)
            local_t = (i % step_samples) / float(step_samples)
            env = math.exp(-3.2 * local_t)  # Envelope percussivo GBA

            m_midi = melody_notes[step % len(melody_notes)]
            b_midi = bass_notes[step % len(bass_notes)]

            sample_l = 0.0
            sample_r = 0.0

            if m_midi > 0:
                freq = 440.0 * (2.0 ** ((m_midi - 69) / 12.0))
                # Onda quadrada (duty 25% estilo GBA PSG) + harmônico
                phase = (i * freq / SAMPLE_RATE) % 1.0
                sq = 1.0 if phase < 0.25 else -1.0
                tri = 2.0 * abs(2.0 * phase - 1.0) - 1.0
                val = (sq * 0.55 + tri * 0.45) * env * 0.28
                sample_l += val * 1.05
                sample_r += val * 0.95

            if b_midi > 0:
                bfreq = 440.0 * (2.0 ** ((b_midi - 69) / 12.0))
                bphase = (i * bfreq / SAMPLE_RATE) % 1.0
                bsq = 1.0 if bphase < 0.5 else -1.0
                bval = bsq * math.exp(-2.0 * local_t) * 0.22
                sample_l += bval * 0.95
                sample_r += bval * 1.05

            il = max(-32767, min(32767, int(sample_l * 32767)))
            ir = max(-32767, min(32767, int(sample_r * 32767)))
            struct.pack_into('<hh', buf, i * 4, il, ir)

        wf.writeframes(buf)

# 1. Circle of the Moon - "Awake" (Catacumbas / Tema Principal)
awake_melody = [
    64, 67, 71, 76, 75, 71, 67, 64,
    66, 69, 72, 78, 76, 72, 69, 66,
    67, 71, 74, 79, 78, 74, 71, 67,
    71, 75, 78, 83, 81, 79, 78, 75
]
awake_bass = [
    40, 40, 52, 40, 40, 40, 52, 40,
    42, 42, 54, 42, 42, 42, 54, 42,
    43, 43, 55, 43, 43, 43, 55, 43,
    47, 47, 59, 47, 47, 47, 59, 47
]

# 2. Harmony of Dissonance - "Successor of Fate" (Tema do Juste)
successor_melody = [
    69, 0, 69, 72, 76, 77, 76, 72,
    74, 0, 74, 77, 81, 83, 81, 77,
    76, 79, 83, 84, 83, 79, 76, 74,
    72, 74, 76, 79, 76, 72, 71, 69
]
successor_bass = [
    45, 57, 45, 57, 45, 57, 45, 57,
    50, 62, 50, 62, 50, 62, 50, 62,
    52, 64, 52, 64, 52, 64, 52, 64,
    45, 57, 48, 60, 52, 64, 45, 57
]

# 3. Aria of Sorrow - "Ruined Castle Corridor" (Tema do Soma)
ruined_melody = [
    74, 77, 81, 86, 85, 81, 77, 74,
    76, 79, 82, 88, 86, 82, 79, 76,
    77, 81, 84, 89, 88, 84, 81, 77,
    81, 85, 88, 93, 91, 89, 88, 85
]
ruined_bass = [
    50, 50, 62, 50, 50, 50, 62, 50,
    52, 52, 64, 52, 52, 52, 64, 52,
    53, 53, 65, 53, 53, 53, 65, 53,
    57, 57, 69, 57, 57, 57, 69, 57
]

render_theme("audio_psp/theme_cotm.wav", awake_melody, awake_bass, 138)
render_theme("audio_psp/theme_hod.wav",  successor_melody, successor_bass, 146)
render_theme("audio_psp/theme_aos.wav",  ruined_melody, ruined_bass, 132)
print("Os 3 temas musicais de 32s foram gerados em audio_psp/!")
