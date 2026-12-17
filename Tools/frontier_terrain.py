"""Bake the Frontier ground and its shared layout before running CreateFrontier.py."""
import json
import re
from pathlib import Path
import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[1] / 'Saved' / 'Frontier'
TOWNS = [(-7410, 0), (-4270, -2690), (-3950, 1920), (120, 250), (3850, -2250), (3770, 2700), (7530, -400)]
CAMPS = [(-6890, -2240), (-7810, 2130), (-620, -3580), (70, 3420), (7150, -2830), (7010, 2430)]
globe = OUT.parents[1] / 'Source/EntireWorld/Public/EW/Frontier/EWGlobe.h'
PERIOD = int(re.search(r'Circumference = (\d+);', globe.read_text()).group(1))
WIDTH, HEIGHT = 3200, 1800
RNG = np.random.default_rng(725)


def noise(grid):
    data = RNG.normal(size=(grid*2, grid*3)).astype('float32')
    # Extend across the date line before interpolation for periodic noise.
    data = np.concatenate([data]*3,axis=1)
    return np.asarray(Image.fromarray(data).resize((WIDTH*3, HEIGHT), Image.Resampling.BICUBIC))[:,WIDTH:2*WIDTH]


def terrain():
    x, y = np.meshgrid(np.linspace(-PERIOD/2, PERIOD/2, WIDTH, endpoint=False, dtype='float32'),
                       np.linspace(-5600, 5600, HEIGHT, dtype='float32'))
    broad, leaves, grain, grit = (noise(k) for k in (14, 65, 200, 800))
    wear = 8*broad + 6*leaves + 5*grain + 6*grit
    road = np.full_like(x, 10000)
    for u,v in TOWNS:
        road = np.minimum(road, np.hypot(x-u,y-v)-365)
    for u,v in CAMPS:
        road = np.minimum(road, np.hypot(x-u,y-v)-124)
    river = abs(x-1790-310*np.sin(y/400)-106*np.sin(y/187)-17*leaves)
    d = road+wear
    def mix(a,b,f):
        return a+(b-np.array(a,dtype='float32'))*np.clip(f,0,1)[:,:,None]
    grass = mix([56,101,76],[161,164,72],.48+.12*broad+.08*leaves+.05*grain)
    grass = mix(grass,[115,78,84],np.minimum((x-3700)/3600,(PERIOD/2-x)/1500)+.13*leaves*np.clip((PERIOD/2-abs(x))/800,0,1))
    grass = mix(grass,[34,69,68],(abs(y)-3250)/1550+.1*leaves)
    path = mix([185,137,82],[228,190,127], .42+grain*.12+grit*.10)
    path = mix(path,[123,87,48],.26*np.exp(-((d-44)/10)**2))
    land = mix(grass,[144,117,63],(214-d)/122)
    land = mix(land,path,(106-d)/50)
    water = mix([24,77,105],[51,182,169],(river+wear)/157)
    water = mix(water,[198,233,196],(river+grain*12-125)/29)
    bank = mix(land,[157,136,90],(242-river+wear)/62)
    bank = mix(bank,water,(165-river+wear*.45)/20)
    board = bank
    board += (grit*4+grain*3+leaves*3+broad*3)[:,:,None]
    Image.fromarray(np.clip(board,0,255).astype('uint8')).save(OUT/'T_Frontier.png')


def track():
    # Local UVs for a single road segment, scaled between two occupied towns in UE.
    row, col = np.mgrid[0:128, 0:1024]
    edge = abs(row - 63.5 + 2*np.sin(col/24) + 1.6*np.sin(col/8))
    grit = RNG.normal(0, 8, row.shape)
    surface = 10*np.sin(col/48) + 4*np.sin(row/3) + grit - 26*np.exp(-((edge-30)/5)**2)
    surface -= np.clip(edge-40,0,20)*3
    pixels = np.empty((*row.shape,4), dtype='uint8')
    pixels[:,:,:3] = np.clip([199,158,102] + surface[:,:,None], 0, 255)
    pixels[:,:,3] = np.clip((58-edge+grit*.28)*40,0,255)
    Image.fromarray(pixels).save(OUT/'T_FrontierTrack.png')


if __name__ == '__main__':
    OUT.mkdir(parents=True,exist_ok=True)
    (OUT/'layout.json').write_text(json.dumps(dict(places=TOWNS, sites=CAMPS, width=PERIOD, height=11200)))
    terrain()
    track()
