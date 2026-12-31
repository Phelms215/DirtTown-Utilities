"""Makes the van's own soft sounds. models.py calls it."""
import os, wave
import numpy as np

REVS, RATE = (700, 1200, 1800, 2500), 48000

def save(folder, name, x):
    with wave.open(os.path.join(folder, name), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes((x * 32767).astype('<i2').tobytes())

def soften(x, hz):
    f = np.fft.rfftfreq(len(x), 1 / RATE)
    return np.fft.irfft(np.fft.rfft(x) / (1 + (f / hz) ** 2), len(x))

def diesel(rpm):
    """Looped over whole engine cycles: six firings every two turns, rolled off above a few hundred hertz."""
    cycle = 120 / rpm; loops = round(2.0 / cycle); n = round(RATE * cycle * loops); rng = np.random.default_rng(rpm)
    f = np.arange(n // 2 + 1) * RATE / n; spec = np.zeros(len(f), complex)
    roll = 1 / (1 + (f / 190) ** 2) * (f / 45) ** 2 / (1 + (f / 45) ** 2)
    for h in range(1, 120):
        if h * loops < len(spec): spec[h * loops] = (1.0 if h % 6 == 0 else .22 if h % 3 == 0 else .10) * np.exp(1j * rng.uniform(0, 6.283))
    spec += (rng.normal(size=len(f)) + 1j * rng.normal(size=len(f))) * .035 * np.sqrt(loops / 30)
    x = np.fft.irfft(spec * roll, n); x *= .085 / x.std()
    return np.tanh(x * 1.5) / 1.5

def make(folder):
    for rpm in REVS: save(folder, 'util_diesel_%d.wav' % rpm, diesel(rpm))
    # A soft starter and two dull thuds: without them the game plays its own, far louder.
    rng = np.random.default_rng(1); t = np.arange(int(RATE * 1.3)) / RATE
    turn = .55 + .45 * np.sin(2 * np.pi * 7.5 * t) ** 2                         # the engine's strokes loading the starter
    x = soften((np.sin(2 * np.pi * (150 * t + 12 * t ** 2)) + .4 * np.sin(2 * np.pi * (300 * t + 24 * t ** 2)) + rng.normal(size=len(t)) * .8) * turn, 260)
    x *= np.clip(t / .12, 0, 1) * np.clip((1.3 - t) / .45, 0, 1); save(folder, 'util_start.wav', x * .06 / x.std())
    for i, hz in enumerate((62, 74), 1):
        t = np.arange(int(RATE * .35)) / RATE
        x = np.sin(2 * np.pi * hz * t) * np.exp(-t * 16) + soften(rng.normal(size=len(t)), 220) * np.exp(-t * 30) * .5
        save(folder, 'util_thud_%d.wav' % i, x * np.clip(t / .006, 0, 1) * np.clip((.35 - t) / .05, 0, 1) * .3 / abs(x).max())
