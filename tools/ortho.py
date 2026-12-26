import subprocess, sys, os, concurrent.futures as cf

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORK = sys.argv[1]
SIZE, TILES = 2048, 4
BOUNDS = {2: (52.4645, 13.3800, 52.4855, 13.4245), 3: (52.5068, 13.3300, 52.5212, 13.3810)}
WMS = 'https://gdi.berlin.de/services/wms/truedop_2024?SERVICE=WMS&REQUEST=GetMap&VERSION=1.3.0&LAYERS=truedop_2024&STYLES=&CRS=EPSG:4326&FORMAT=image/jpeg'

def fetch(job):
    m, r, c = job
    s, w, n, e = BOUNDS[m]
    dy, dx = (n - s) / TILES, (e - w) / TILES
    px = SIZE // TILES
    out = f'{WORK}/o{m}_{r}{c}.jpg'
    url = f'{WMS}&BBOX={n - (r + 1) * dy:.7f},{w + c * dx:.7f},{n - r * dy:.7f},{w + (c + 1) * dx:.7f}&WIDTH={px}&HEIGHT={px}'
    subprocess.run(['curl', '-s', '-f', '--retry', '3', '-m', '60', '-A', 'osm-bake/1.0', url, '-o', out], check=True)
    return out

maps = [int(a) for a in sys.argv[2:]] or list(BOUNDS)
os.makedirs(WORK, exist_ok=True)
with cf.ThreadPoolExecutor(8) as pool:
    list(pool.map(fetch, [(m, r, c) for m in maps for r in range(TILES) for c in range(TILES)]))
for m in maps:
    files = [f'{WORK}/o{m}_{r}{c}.jpg' for r in range(TILES) for c in range(TILES)]
    layout = '|'.join(f'{c * SIZE // TILES}_{r * SIZE // TILES}' for r in range(TILES) for c in range(TILES))
    raw = f'{WORK}/ortho{m}.rgb'
    args = ['ffmpeg', '-v', 'error', '-y'] + [x for f in files for x in ('-i', f)]
    subprocess.run(args + ['-filter_complex', f'xstack=inputs={len(files)}:layout={layout}', '-pix_fmt', 'rgb24', '-f', 'rawvideo', raw], check=True)
    s, w, n, e = BOUNDS[m]
    subprocess.run([f'{WORK}/ortho', raw, str(SIZE), f'{ROOT}/assets/map{m}.bin', f'{ROOT}/assets/ortho{m}.bin'], check=True)
