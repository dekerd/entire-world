"""Bake the Frontier ground and its shared layout before running CreateFrontier.py."""
import json
from pathlib import Path
import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[1] / 'Saved' / 'Frontier'
TOWNS = [(-4600, 0), (-2530, -1480), (-2520, 1410), (0, -60),
         (2420, -1510), (2340, 1470), (4570, -35)]
ROADS = [(0,1),(0,2),(1,3),(2,3),(1,4),(2,5),(3,4),(3,5),(4,6),(5,6)]
CAMPS = [(-4490,-1680),(-4490,1510),(0,-2250),(0,2120),(4400,-1700),(4400,1560)]
WIDTH, HEIGHT = 2400, 1600
RNG = np.random.default_rng(725)


def noise(grid):
    data = RNG.normal(size=(grid*2, grid*3)).astype('float32')
    return np.array(Image.fromarray(data).resize((WIDTH, HEIGHT), Image.Resampling.BICUBIC))


def terrain():
    x, y = np.meshgrid(np.linspace(-8400, 8400, WIDTH, dtype='float32'),
                       np.linspace(-5600, 5600, HEIGHT, dtype='float32'))
    broad, leaves, grain, grit = (noise(k) for k in (14, 65, 200, 800))
    wear = 8*broad + 6*leaves + 5*grain + 6*grit
    road = np.full_like(x, 10000)
    for a,b in ROADS:
        u,v = TOWNS[a]
        dx,dy = np.subtract(TOWNS[b], TOWNS[a])
        t = np.clip(((x-u)*dx+(y-v)*dy)/(dx*dx+dy*dy), 0, 1)
        road = np.minimum(road, np.hypot(x-u-dx*t,y-v-dy*t))
    for u,v in TOWNS:
        road = np.minimum(road, np.hypot(x-u,y-v)-365)
    for u,v in CAMPS:
        road = np.minimum(road, np.hypot(x-u,y-v)-124)
    river = abs(x-1180-210*np.sin(y/400)-106*np.sin(y/187)-17*leaves)
    d = road+wear
    def mix(a,b,f):
        return a+(b-np.array(a,dtype='float32'))*np.clip(f,0,1)[:,:,None]
    grass = mix([56,101,76],[161,164,72],.48+.12*broad+.08*leaves+.05*grain)
    grass = mix(grass,[115,78,84],(x-2300)/3200+.13*leaves)
    grass = mix(grass,[34,69,68],(abs(y)-2250)/1250+.1*leaves)
    path = mix([185,137,82],[228,190,127], .42+grain*.12+grit*.10)
    path = mix(path,[123,87,48],.26*np.exp(-((d-44)/10)**2))
    land = mix(grass,[144,117,63],(214-d)/122)
    land = mix(land,path,(106-d)/50)
    water = mix([24,77,105],[51,182,169],(river+wear)/157)
    water = mix(water,[198,233,196],(river+grain*12-125)/29)
    bank = mix(land,[157,136,90],(242-river+wear)/62)
    bank = mix(bank,water,(165-river+wear*.45)/20)
    # Planks and rails across the river at the two east-west crossings.
    wood = mix([96,54,33],[191,129,69],(x%45)/22)
    wood = mix(wood,[72,47,31],(road-84)/9)
    board = mix(bank,wood,np.minimum((245-river)/10,(106-road)/4))
    board += (grit*4+grain*3+leaves*3+broad*3)[:,:,None]
    Image.fromarray(np.clip(board,0,255).astype('uint8')).save(OUT/'T_Frontier.png')


if __name__ == '__main__':
    OUT.mkdir(parents=True,exist_ok=True)
    (OUT/'layout.json').write_text(json.dumps(dict(places=TOWNS, routes=ROADS, sites=CAMPS)))
    terrain()
