"""Pictures of her -> GBA sprites: small, one shared palette, hard edges, a dark line round her."""
import numpy as np, cv2
from scipy.cluster.vq import kmeans2
INK = np.array([26, 10, 40], np.uint8)
def lab(x): return cv2.cvtColor(np.asarray(x, np.float32).reshape(-1, 1, 3) / 255, cv2.COLOR_RGB2LAB).reshape(-1, 3)
def small(rgb, a, n):
    """n = dots from top to bottom"""
    n = (round(a.shape[1] * n / a.shape[0]), n)
    al = a.astype(np.float32) / 255; rgb = rgb.astype(np.float32); pk = np.clip((rgb[..., 0] - rgb[..., 1] - 18) / 25, 0, 1) * (rgb[..., 0] > 150); rgb = rgb + (pk * .35)[..., None] * (np.array([238, 236, 236], np.float32) - rgb)      # her blush, softer: small, it looked like a mouth
    c = cv2.resize(rgb * al[..., None], n, interpolation=cv2.INTER_AREA); m = cv2.resize(al, n, interpolation=cv2.INTER_AREA)
    c = c / np.maximum(m, 1e-3)[..., None]; b = cv2.GaussianBlur(c * m[..., None], (0, 0), .9) / np.maximum(cv2.GaussianBlur(m, (0, 0), .9), 1e-3)[..., None]
    c = np.clip(c + .55 * (c - b), 0, 255); g = c.mean(-1, keepdims=True); c = np.clip(g + (c - g) * 1.18, 0, 255)
    # her face: where her drawing has eye lines, a dot takes the line's colour instead of a grey mix
    m1 = m > .5; top = np.flatnonzero(m1.any(1))[0]; H = slice(top + 3, top + 20); area = lambda q: cv2.resize(q.astype(np.float32), n, interpolation=cv2.INTER_AREA)
    lum, sat = rgb.mean(-1), rgb.max(-1) - rgb.min(-1); skin = area((lum > 195) & (sat < 60) & (al > .5)); dk = (lum < 105) & (al > .5); fd = area(dk); face = cv2.blur(skin, (3, 3)); hole = cv2.erode(m1.astype(np.uint8), np.ones((3, 3), np.uint8)) > 0
    dc = np.stack([area(rgb[..., i] * dk) for i in range(3)], -1) / np.maximum(fd, 1e-3)[..., None]; eye = np.zeros_like(m1); eye[H] = ((fd > .30) & (face > .30) & hole)[H]; c[eye] = dc[eye] * .8
    white = np.zeros_like(m1); white[H] = ((skin > .55) & (fd < .16) & (area(pk) < .12))[H]; c[white] = c[white] * .4 + np.array([240, 238, 238]) * .6; return c, m1
def palette(cs, ms, k):
    x = np.concatenate([c[m] for c, m in zip(cs, ms)]); r = np.random.default_rng(1); x = x[r.permutation(len(x))[:60000]]; L = lab(x)
    q = np.unique((L / [6, 6, 6]).round(), axis=0, return_index=True, return_counts=True); L2 = np.repeat(L[q[1]], np.ceil(np.sqrt(q[2])).astype(int), 0)       # small colours (eyes, mouth) count too
    c, _ = kmeans2(L2.astype(np.float64), k, minit="++", seed=2, iter=40); rgb = cv2.cvtColor(c.astype(np.float32).reshape(-1, 1, 3), cv2.COLOR_LAB2RGB).reshape(-1, 3) * 255
    return ((np.clip(rgb, 0, 255) / 8.226).round() * 255 // 31).astype(np.uint8)                       # 15 bit colours, like the GBA
def index(c, m, pal):
    """0 = nothing, 1 = the line, 2.. = colours"""
    L, P = lab(c), lab(pal); i = ((L[:, None] - P[None]) ** 2).sum(-1).argmin(1).reshape(m.shape) + 2; o = np.where(m, i, 0).astype(np.uint8)
    e = cv2.dilate(m.astype(np.uint8), np.array([[0, 1, 0], [1, 1, 1], [0, 1, 0]], np.uint8)) > 0; o[e & ~m] = 1; return o
