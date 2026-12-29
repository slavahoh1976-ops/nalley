# Демо-лупы «Медиасервера 2» для первого запуска (как демо-композиция Resolume): 12 с, 25 к/с, 1920×1080, бесшовные.
# Фоны — H.264 (.mp4), графика поверх — VP9 с альфой (.webm, читается libvpx-vp9). Всё считается формулами (numpy):
# время входит только через фазу p = 2π·t/T с целыми частотами — последний кадр переходит в первый без шва.
# Запуск: python3 demo_loops.py <папка> [имя…]
import math, os, subprocess, sys
import numpy as np

W, H, FPS, SEC = 1920, 1080, 25, 12
N = FPS * SEC
TAU = 2 * math.pi

def grid(w, h):
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    return (x - w / 2) / h, (h / 2 - y) / h  # центр 0,0; по высоте −0.5…0.5

def pal(t, a, b, c, d):  # палитра Иñиго Килеса: a + b·cos(2π(c·t + d))
    return a + b * np.cos(TAU * (c * t[..., None] + d))

BEATS = 24  # 120 уд/мин: 24 удара за луп — бесшовно
def beat(i, sh=0., k=6.):  # вспышка на каждый удар, затухает к следующему
    return math.exp(-((i / N * BEATS + sh) % 1.0) * k)

def sstep(e0, e1, x):
    k = np.clip((x - e0) / (e1 - e0), 0, 1); return k * k * (3 - 2 * k)

# ───────── фоны (непрозрачные) ─────────
def bg_plasma(i, X, Y):
    p = TAU * i / N * 2; bt = beat(i)
    v = (np.sin(X * 5.0 + 2 * np.sin(p) + np.sin(Y * 3 + p)) + np.sin(Y * 6.0 - np.cos(p) * 2 + X * 2)
         + np.sin(np.hypot(X + .35 * np.cos(p), Y + .25 * np.sin(2 * p)) * 9 - p * 2) + np.sin(X * 3.5 - Y * 4 + p * 3))
    c = pal(v * .12 + i / N, np.array([.45, .25, .6]), np.array([.45, .3, .4]), np.array([1., 1., 1.]), np.array([.55, .75, .2]))
    b = .5 + .5 * np.sin(v * 1.6); k = .08 + .92 * b ** 2.2 + .5 * np.exp(-((b - .97) / .03) ** 2)  # глубокие тени и яркие «гребни»
    return np.clip(c * (k * (.8 + .45 * bt))[..., None], 0, 1)

def bg_tunnel(i, X, Y):
    p = i / N
    r = np.hypot(X, Y) + 1e-3; a = np.arctan2(Y, X)
    a = a + TAU * p * 2; bt = beat(i)
    z = .32 / r + p * 12         # 12 колец за луп — бесшовно
    ring = .5 + .5 * np.cos(TAU * z * 2)
    seg = .5 + .5 * np.cos(a * 8 + TAU * p * 2 + z * 2)
    hue = (a / TAU + z * .15 + p) % 1
    c = pal(hue, np.array([.5, .5, .55]), np.array([.5, .45, .5]), np.array([1., 1., 1.]), np.array([.62, .82, .0]))
    k = (ring ** 6 * .9 + seg ** 10 * ring * .6) * np.clip(r * 2.2, 0, 1) + np.exp(-r * 9) * .25
    return np.clip(c * k[..., None] * (1.05 + .6 * bt), 0, 1)

def bg_aurora(i, X, Y):
    p = TAU * i / N * 2
    acc = np.zeros(X.shape + (3,), np.float32)
    cols = [np.array([.1, 1., .55]), np.array([.55, .25, 1.]), np.array([.1, .6, 1.])]
    for k in range(3):
        cy = .05 * k - .05 + .12 * np.sin(X * (1.6 + k * .5) + p * (k + 1) + k) + .05 * np.sin(X * 5 - p * 2 + k * 2)
        d = Y - cy
        band = np.exp(-np.maximum(d, 0) * (14 + k * 3)) * np.exp(-np.maximum(-d, 0) * 60)
        rays = .55 + .45 * np.sin(X * (40 + k * 13) + np.sin(X * 3 + p * (2 - k)) * 4) ** 2
        acc += cols[k] * (band * rays * (.75 - k * .15))[..., None]
    sky = np.stack([.01 + .04 * (Y + .5), .015 + .03 * (Y + .5), .05 + .1 * (Y + .5)], -1)
    st = (np.sin(X * 913.) * np.sin(Y * 711.) > .9995).astype(np.float32) * (.5 + .5 * np.sin(p * 3 + X * 50))
    return np.clip(sky + acc + st[..., None] * .8, 0, 1)

def bg_grid(i, X, Y):
    p = i / N
    hz = -.08
    acc = np.zeros(X.shape + (3,), np.float32)
    sky = Y > hz
    yy = np.where(sky, 0, hz - Y) + 1e-4
    zz = .12 / yy; xx = X * zz
    gz = np.abs(((zz + p * 12) % 1) - .5); gx = np.abs((xx % .5) / .5 - .5)  # 3 клетки за луп — бесшовно
    w = np.clip(.02 * zz, .01, .3)
    line = np.maximum(sstep(.5 - w, .5, gz), sstep(.5 - w * 1.4, .5, gx)) * np.exp(-zz * .06) * (~sky)
    acc += np.array([1., .2, .85]) * line[..., None] * (1. + .8 * beat(i))
    acc += np.array([.25, .05, .35]) * (np.exp(-yy * 6) * (~sky))[..., None] * .6
    # солнце с полосами
    sr = np.hypot(X, Y - .14)
    sun = (sr < .26) & sky & ~((((Y - .14) * 22 + p * 2 * 0) % 1 < .35) & (Y < .12))
    sg = np.clip((Y - hz) / .45, 0, 1)
    acc += np.where(sun[..., None], np.stack([np.ones_like(sg), .75 - .55 * (1 - sg), .25 * sg + .1], -1), 0)
    acc += np.array([1., .3, .6]) * (np.exp(-np.abs(sr - .26) * 30) * .35 * sky)[..., None]
    acc += np.stack([.02 + .2 * (1 - sg), .01 + .02 * sg, .08 + .18 * sg], -1) * sky[..., None]
    return np.clip(acc, 0, 1)

# ───────── графика с альфой ─────────
def glow(d, w, g):  # тонкая линия ширины w и ореол g
    return np.exp(-(d / w) ** 2) + np.exp(-np.abs(d) / g) * .35

def a_rings(i, X, Y):
    p = i / N
    r = np.hypot(X, Y); a = np.arctan2(Y, X)
    acc = np.zeros(X.shape + (3,), np.float32)
    for k in range(6):
        rr = .07 + k * .072 + .025 * beat(i, -k * .08)
        rot = TAU * p * (1 if k % 2 else -1) * (2 + (k % 3) * 2)   # целое число оборотов за луп
        n = 6 + k * 4
        dash = sstep(.15, .35, .5 + .5 * np.cos((a + rot) * n))
        ln = glow(r - rr, .0025 + k * .0004, .012) * dash * (.6 + .9 * beat(i, -k * .08))
        col = np.array([.2, .9, 1.]) if k % 2 == 0 else np.array([1., .25, .85])
        acc += col * ln[..., None]
    return acc

def a_shapes(i, X, Y):
    p = i / N
    acc = np.zeros(X.shape + (3,), np.float32)
    for k, (n, s, c, sp) in enumerate([(3, .34, (1., .55, .15), 1), (6, .24, (.25, .85, 1.), -1), (4, .42, (.9, .3, 1.), 1), (5, .15, (1., 1., 1.), -2)]):
        ang = TAU * p * sp * 2 / n  # поворот на целое число сторон за луп — фигура совпадает с собой
        Xr = X * math.cos(ang) - Y * math.sin(ang); Yr = X * math.sin(ang) + Y * math.cos(ang)
        a = np.arctan2(Yr, Xr); r = np.hypot(Xr, Yr)
        q = TAU / n; bt = beat(i, -k * .12); dd = r * np.cos((a % q) - q / 2) - s * (1 + .12 * bt)
        acc += np.array(c) * (glow(dd, .003, .016) * (.65 + .9 * bt))[..., None]
    return acc

def a_particles(i, X, Y, _st={}):
    if 'p' not in _st:
        rg = np.random.default_rng(7); n = 260
        _st['p'] = (rg.random(n), rg.random(n), rg.integers(2, 5, n), rg.random(n), rg.random(n) * .9 + .3, rg.random(n))
    x0, y0, sp, ph, sz, hue = _st['p']; p = i / N
    acc = np.zeros((H, W, 3), np.float32)
    ys = (y0 + p * sp) % 1.0; xs = (x0 + .02 * np.sin(TAU * (p * 2 + ph))) % 1.0
    tw = (.5 + .4 * np.sin(TAU * (p * 6 + ph))) * (.75 + .6 * beat(i))
    R = 22; yy, xx = np.mgrid[-R:R + 1, -R:R + 1].astype(np.float32)
    for j in range(len(x0)):
        cx, cy = xs[j] * W, (1 - ys[j]) * H; s = 4.2 * sz[j]
        ix, iy = int(cx), int(cy); fx, fy = cx - ix, cy - iy
        spr = (np.exp(-((xx - fx) ** 2 + (yy - fy) ** 2) / (s * s)) * 1.6 + .3 * np.exp(-np.hypot(xx - fx, yy - fy) / (s * 1.6))) * tw[j]
        c = np.array([1., .75, .35]) if hue[j] < .55 else (np.array([.45, .8, 1.]) if hue[j] < .85 else np.array([1., .4, .8]))
        x1, x2, y1, y2 = ix - R, ix + R + 1, iy - R, iy + R + 1
        sx1, sy1 = max(0, -x1), max(0, -y1); x1, y1 = max(0, x1), max(0, y1); x2, y2 = min(W, x2), min(H, y2)
        if x2 <= x1 or y2 <= y1: continue
        acc[y1:y2, x1:x2] += spr[sy1:sy1 + y2 - y1, sx1:sx1 + x2 - x1, None] * c
    return acc

def a_scan(i, X, Y):
    p = i / N
    acc = np.zeros(X.shape + (3,), np.float32)
    for k in range(4):
        ang = .35 + k * .8; d = X * math.cos(ang) + Y * math.sin(ang)
        span = 1.3; pos = ((p * (3 + k % 3) + k * .25) % 1) * span * 2 - span   # целое число проходов за луп
        b = d - pos
        bar = np.exp(-(b / .004) ** 2) + np.exp(-np.abs(b) / .03) * .4 + np.where(b > 0, np.exp(-b / .12) * .12, 0)
        col = [np.array([1., 1., 1.]), np.array([.3, .85, 1.]), np.array([1., .3, .7]), np.array([1., .8, .3])][k]
        acc += col * bar[..., None] * .8
    return acc

def a_pulse(i, X, Y):
    p = i / N
    r = np.hypot(X * 1.0, Y); acc = np.zeros(X.shape + (3,), np.float32)
    for k in range(4):
        ph = (p * 12 + k / 4) % 1       # 12 волн за луп, 4 в полёте
        rr = ph * .95; f = (1 - ph) ** 1.5
        acc += np.array([.35, .95, 1.]) * (glow(r - rr, .003 + ph * .006, .02) * f)[..., None]
    core = np.exp(-r * 18) * (.4 + 1.2 * beat(i))
    acc += np.array([1., 1., 1.]) * core[..., None] * .7
    return acc

def a_rays(i, X, Y):
    p = i / N
    r = np.hypot(X, Y); a = np.arctan2(Y, X)
    n = 12; rot = TAU * p / n * 6      # поворот на 6 лучей за луп
    m = .5 + .5 * np.cos((a - rot) * n)
    ray = m ** 18 * np.exp(-r * 1.2) * sstep(.02, .12, r)
    m2 = .5 + .5 * np.cos((a + rot * 1.5) * 7)
    ray2 = m2 ** 30 * np.exp(-r * .8) * sstep(.05, .2, r) * .7
    bt = beat(i); return (np.array([1., .85, .45]) * ray[..., None] + np.array([1., .4, .9]) * ray2[..., None]) * (.55 + .9 * bt)

CRF = {'Кольца': '50', 'Частицы': '38'}  # тонкие линии сжимаются плохо — сильнее
CLIPS = {  # имя файла: (функция, альфа?, считать в половине размера?)
    'Неоновая плазма': (bg_plasma, False, True), 'Туннель': (bg_tunnel, False, True), 'Аврора': (bg_aurora, False, True), 'Ретро-сетка': (bg_grid, False, False),
    'Кольца': (a_rings, True, False), 'Геометрия': (a_shapes, True, False), 'Частицы': (a_particles, True, False),
    'Световые полосы': (a_scan, True, False), 'Пульс': (a_pulse, True, False), 'Лучи': (a_rays, True, True),
}

def render(name, outdir):
    fn, alpha, half = CLIPS[name]
    w, h = (W // 2, H // 2) if half else (W, H)
    X, Y = grid(w, h)
    out = os.path.join(outdir, name + ('.webm' if alpha else '.mp4'))
    vf = ['-vf', 'scale=1920:1080:flags=lanczos'] if half else []
    if alpha:
        enc = ['-c:v', 'libvpx-vp9', '-pix_fmt', 'yuva420p', '-b:v', '0', '-crf', CRF.get(name, '40'), '-row-mt', '1', '-tile-columns', '2', '-auto-alt-ref', '0', '-g', '25', '-deadline', 'good', '-cpu-used', '3', '-metadata:s:v:0', 'alpha_mode=1']
    else:
        enc = ['-c:v', 'libx264', '-preset', 'slow', '-crf', '23', '-tune', 'animation', '-pix_fmt', 'yuv420p', '-g', '25', '-movflags', '+faststart']
    cmd = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgba' if alpha else 'rgb24', '-s', f'{w}x{h}', '-r', str(FPS), '-i', '-'] + vf + enc + ['-an', out]
    pr = subprocess.Popen(cmd, stdin=subprocess.PIPE)
    for i in range(N):
        c = fn(i, X, Y).astype(np.float32)
        if alpha:  # альфа = яркость света (как «сложение»), цвет — делённый на альфу (без тёмной каймы)
            a = np.clip(c.max(-1), 0, 1); col = np.clip(c / np.maximum(a, 1e-3)[..., None], 0, 1)
            px = np.concatenate([col, a[..., None]], -1)
        else: px = np.clip(c, 0, 1)
        if half and fn is not a_particles: px = px.reshape(h, w, -1)
        pr.stdin.write((px * 255 + .5).astype(np.uint8).tobytes())
    pr.stdin.close(); pr.wait()
    return out, os.path.getsize(out)

if __name__ == '__main__':
    d = sys.argv[1]; os.makedirs(d, exist_ok=True)
    for n in (sys.argv[2:] or CLIPS):
        o, sz = render(n, d); print(f'{n}: {sz / 1e6:.2f} МБ')
