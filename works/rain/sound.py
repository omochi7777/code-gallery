"""Synthesize a ten-second stereo soundscape for After Rain, without samples."""
import numpy as np
from scipy.signal import butter, sosfilt
from scipy.io.wavfile import write

rate = 48000
n = rate * 10
t = np.arange(n) / rate
rng = np.random.default_rng(132)
mix = np.zeros((n, 2))


def band(low, high, size=n):
    shape = butter(2, [low, high], 'bandpass', fs=rate, output='sos')
    y = sosfilt(shape, rng.normal(size=size))
    return y / np.std(y)


def layer(low, high, volume, pan=0):
    # A shared component and diffuse reflections in the left and right channels.
    common = band(low, high)
    for side in (0, 1):
        gain = np.sqrt(1 + (2 * side - 1) * pan)
        mix[:, side] += volume * gain * (.78 * common + .62 * band(low, high))


# Distant city, hush of rain on surrounding surfaces, a little indoor resonance.
layer(45, 178, .017)
layer(175, 720, .011)
layer(750, 3300, .005)
layer(3200, 10200, .0022)
for at, direction, level in [(0.24, -1, .67), (3.1, 1, 1), (6.5, -1, .61), (9.22, 1, .89)]:
    d = t - at
    pan = np.tanh(d * 1.2) * direction * .67
    near = level / (1 + (d / 1.1)**2)
    layer(68, 275, .022 * near, pan)
    layer(390, 1350, .015 * near, pan)
    layer(1600, 4600, .007 * near**1.4, pan)
    phase = 2 * np.pi * np.cumsum((97 - 11 * np.tanh(d * 1.7))) / rate
    mix += (.008 * np.sin(phase) * near)[:, None]

# Impacts on glass and the metal ledge. Vary attack and resonance per drop.
for i in range(360):
    start = rng.integers(0, n - 5700)
    u = t[:5600]
    freq = rng.uniform(510, 2650)
    level = .003 + .047 * rng.random()**6
    attack = 1 - np.exp(-u * 3200)
    noise = band(1250, 6400, len(u)) * np.exp(-u * 395)
    ring = np.sin(2 * np.pi * freq * u) * np.exp(-u * rng.uniform(125, 320))
    tap = level * attack * (.75 * noise + .63 * ring)
    pan = rng.uniform(-.8, .8)
    mix[start:start + len(u)] += tap[:, None] * np.sqrt([1 - pan, 1 + pan])

fade = np.minimum(np.clip(t / .55, 0, 1), np.clip((10 - t) / .85, 0, 1))
mix *= (.5 - .5 * np.cos(np.pi * fade))[:, None]
write('rain.wav', rate, (np.clip(mix, -1, 1) * 32767).astype(np.int16))
