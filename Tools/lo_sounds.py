"""LAST OUT original ambient loops, synthesised from scratch (no samples). Plain Python, no Unreal needed.

Every loop is seamless: tones use whole cycles per loop, and noise is cross-faded end to start.
"""
import array
import math
import os
import random
import wave

RATE = 22050


def _tone(n, parts):
    """parts: (frequency, volume, wobble cycles per loop). Frequencies snap to whole cycles."""
    seconds = n / RATE
    out = [0.0] * n
    for freq, vol, wobble in parts:
        w = 2 * math.pi * round(freq * seconds) / n
        m = 2 * math.pi * wobble / n
        for i in range(n):
            out[i] += vol * math.sin(w * i) * (1.0 - 0.35 * (0.5 + 0.5 * math.sin(m * i)) if wobble else 1.0)
    return out


def _noise(n, smooth, seed):
    """Low-passed noise. smooth: 0..1, lower is darker."""
    rng = random.Random(seed)
    fade = RATE
    raw, y = [], 0.0
    for _ in range(n + fade):
        y += smooth * (rng.uniform(-1, 1) - y)
        raw.append(y)
    out = raw[:n]
    for i in range(fade):
        t = i / fade
        out[i] = raw[i] * math.sqrt(t) + raw[n + i] * math.sqrt(1 - t)
    peak = max(abs(v) for v in out) or 1.0
    return [v / peak for v in out]


def _hit(out, start, freq, length, vol, decay):
    n = len(out)
    for i in range(int(length * RATE)):
        t = i / RATE
        out[(start + i) % n] += vol * math.exp(-decay * t) * math.sin(2 * math.pi * freq * t)


def generator(n):
    hiss = _noise(n, 0.2, 1)
    return [a + 0.12 * b for a, b in zip(_tone(n, [(50, 0.5, 0), (100, 0.3, 3), (150, 0.16, 5), (300, 0.05, 0)]), hiss)]


def wind(n):
    low, high = _noise(n, 0.012, 2), _noise(n, 0.08, 3)
    return [0.8 * low[i] * (0.65 + 0.35 * math.sin(4 * math.pi * i / n)) + 0.2 * high[i] * (0.5 + 0.5 * math.sin(6 * math.pi * i / n + 1)) for i in range(n)]


def spire(n):
    out = [a + 0.1 * b for a, b in zip(_tone(n, [(220, 0.2, 2), (221, 0.2, 0), (440, 0.07, 4), (60, 0.25, 0)]), _noise(n, 0.5, 4))]
    for k in range(5):
        _hit(out, int(n * (0.12 + 0.05 * k)), 1180 if k % 2 else 940, 0.07, 0.22, 8)
    return out


def underworks(n):
    out = [0.6 * a + b for a, b in zip(_noise(n, 0.006, 5), _tone(n, [(38, 0.35, 2), (57, 0.15, 3)]))]
    rng = random.Random(6)
    for _ in range(7):
        start, freq = rng.randrange(n), rng.uniform(900, 1700)
        for echo in range(3):
            _hit(out, start + int(echo * 0.19 * RATE), freq, 0.12, 0.4 / (1 + 2 * echo), 40)
    return out


def fire(n):
    out = [0.35 * v for v in _noise(n, 0.05, 7)]
    rng = random.Random(8)
    for _ in range(130):
        _hit(out, rng.randrange(n), rng.uniform(600, 3000), 0.012, rng.uniform(0.15, 0.7), 350)
    return out


def sea(n):
    """Two long swells per loop: a dark roar with a bright hiss as each one breaks."""
    low, high = _noise(n, 0.02, 11), _noise(n, 0.45, 12)
    out = []
    for i in range(n):
        p = (2.0 * i / n) % 1.0
        swell = math.sin(math.pi * p) ** 2
        hiss = math.exp(-((p - 0.62) / 0.16) ** 2)
        out.append(0.75 * low[i] * (0.35 + 0.65 * swell) + 0.4 * high[i] * (0.08 + hiss))
    return out


def shot(n):
    """Crack, body and a short outdoor tail. Plays once."""
    rng = random.Random(9)
    out, low, dark = [0.0] * n, 0.0, 0.0
    for i in range(n):
        t, r = i / RATE, rng.uniform(-1, 1)
        low += 0.35 * (r - low)
        dark += 0.05 * (r - dark)
        out[i] = r * math.exp(-90 * t) + 1.3 * low * math.exp(-22 * t) + 1.8 * dark * math.exp(-6 * t) + 0.9 * math.sin(2 * math.pi * (55 + 90 * math.exp(-30 * t)) * t) * math.exp(-18 * t)
    return out


def step(n):
    """Boot on grit: a soft thump, then a scrape."""
    rng = random.Random(10)
    out, y = [0.0] * n, 0.0
    for i in range(n):
        t = i / RATE
        y += 0.18 * (rng.uniform(-1, 1) - y)
        out[i] = math.sin(2 * math.pi * 70 * t) * math.exp(-45 * t) + 0.9 * y * math.exp(-28 * t) + 0.7 * y * math.exp(-((t - 0.07) / 0.025) ** 2)
    return out


def alarm(n):
    """Electric alarm bell: a hammered gong with a short breath every two seconds."""
    out = []
    for i in range(n):
        t = i / RATE
        hammer = max(0.0, math.sin(2 * math.pi * 16 * t)) ** 0.6
        breath = 0.25 if (t % 2.0) > 1.75 else 1.0
        out.append(hammer * breath * (math.sin(2 * math.pi * 950 * t) + 0.45 * math.sin(2 * math.pi * 2375 * t) + 0.2 * math.sin(2 * math.pi * 3800 * t)))
    return out


def drill(n):
    """Heavy core drill biting steel: motor hum, grinding grit and a high whine."""
    return [a + 0.32 * b for a, b in zip(_tone(n, [(120, 0.4, 4), (240, 0.28, 6), (360, 0.12, 0), (1850, 0.07, 8)]), _noise(n, 0.6, 13))]


ONCE = {"S_LO_Shot": (shot, 1.1), "S_LO_Step": (step, 0.22)}
LOOPS = {"S_LO_Generator": generator, "S_LO_Wind": wind, "S_LO_Spire": spire, "S_LO_Underworks": underworks, "S_LO_Fire": fire, "S_LO_Sea": sea, "S_LO_Alarm": alarm, "S_LO_Drill": drill}


def write_all(folder, seconds=8):
    """Writes missing WAV files only, so a replaced file is kept. Returns {name: path}."""
    os.makedirs(folder, exist_ok=True)
    result = {}
    for name, (make, length) in list(ONCE.items()) + [(k, (v, seconds)) for k, v in LOOPS.items()]:
        path = os.path.join(folder, name + ".wav")
        if not os.path.exists(path):
            data = make(int(length * RATE))
            if name in ONCE:
                ramp = 24  # About a millisecond in and 10 out, so it never clicks.
                for i in range(ramp):
                    data[i] *= i / ramp
                for i in range(ramp * 10):
                    data[-1 - i] *= i / (ramp * 10)
            peak = max(abs(v) for v in data) or 1.0
            with wave.open(path, "wb") as f:
                f.setnchannels(1)
                f.setsampwidth(2)
                f.setframerate(RATE)
                f.writeframes(array.array("h", [int(v / peak * 22000) for v in data]).tobytes())
        result[name] = path
    return result
