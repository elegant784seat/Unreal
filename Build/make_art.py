"""Regenerate the source textures and sound effects in Build/Generated."""
import math
from pathlib import Path
import random
import struct
import wave

from PIL import Image, ImageFilter

out = Path(__file__).parent / "Generated"
out.mkdir(exist_ok=True)
rng = random.Random(147)
size = 512
noise = []
for detail in (8, 24, 96, 512):
    values = bytes(rng.randrange(256) for _ in range(detail * detail))
    field = Image.frombytes("L", (detail, detail), values)
    tiled = Image.new("L", (detail * 3, detail * 3))
    for j in range(3):
        for i in range(3):
            tiled.paste(field, (i * detail, j * detail))
    noise.append(list(tiled.resize((1536, 1536), Image.Resampling.BICUBIC)
                      .crop((512, 512, 1024, 1024)).getdata()))

for name, tile in (("T_Courtyard", 128), ("T_Basalt", 256)):
    pixels = []
    for y in range(size):
        stagger = (y // (tile // 2) % 2) * (tile // 2) if name == "T_Basalt" else 0
        for x in range(size):
            i = y * size + x
            tx = (x + stagger) % tile
            ty = y % (tile // 2 if name == "T_Basalt" else tile)
            h = tile // 2 if name == "T_Basalt" else tile
            edge = min(tx, tile - 1 - tx, ty, h - 1 - ty)
            variation = ((x + stagger) // tile * 73 + y // h * 97) % 35
            values = [field[i] - 127 for field in noise]
            shade = 144 + variation + 0.39*values[0] + 0.23*values[1] + 0.14*values[2] + 0.12*values[3]
            edge += values[2] * 0.012
            if edge < 1.7:
                shade *= 0.38 + max(0, edge) * 0.10
            elif edge < 3.8:
                shade += (4 - edge) * 8
            pixels.append(round(max(0, min(255, shade))))
    img = Image.frombytes("L", (size, size), bytes(pixels)).convert("RGB")
    img.save(out / (name + ".png"))

rate = 32000
effects = {"S_FireCast": 0.43, "S_FireHit": 0.78, "S_Frost": 0.91, "S_Roar": 1.18}
for name, duration in effects.items():
    samples = []
    phase = rough = bass = 0.0
    for i in range(round(duration * rate)):
        t = i / rate
        u = t / duration
        white = rng.uniform(-1, 1)
        rough += (white - rough) * 0.29
        bass += (white - bass) * 0.022
        edge = min(1.0, t * 65, (duration - t) * 37)
        sin = lambda f: math.sin(math.tau * f)
        if name == "S_Roar":
            phase += (81 - 23*u + 7*sin(t*9)) / rate
            voice = sin(phase + 0.05*sin(t*42)) * 0.31 + sin(phase*2.08)*0.20 + sin(phase*3.1)*0.09
            value = (voice + rough*0.52 + bass*0.55) * (0.65 + 0.35*sin(t*5)) * (1-u)**0.53
        elif name == "S_FireHit":
            phase += (93 - 63*u) / rate
            value = (0.36*sin(phase) + 1.05*bass + 0.41*rough) * (1-u)**3.2
        elif name == "S_FireCast":
            phase += (105 + 255*u) / rate
            value = (0.33*sin(phase)+0.87*rough) * math.sin(math.pi*u)**1.3
        else:
            bells = sum(sin(t*f) * math.exp(-t*(3.5+j)) for j, f in enumerate((699, 1098, 1710, 2488)))
            value = bells*0.093 + rough*0.52*(1-u)**2
        samples.append(round(max(-1, min(1, value*edge)) * 32767))
    with wave.open(str(out / (name + ".wav")), "wb") as file:
        file.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        file.writeframes(struct.pack(f"<{len(samples)}h", *samples))
