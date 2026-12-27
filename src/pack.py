"""part0..3.npz -> build/sprites.h, sprites.bin, pet.ico (and check pictures).   python src/pack.py"""
# Makes sprites/ from her full-size dance renders (frames/part0..3.npz, not in this repo).
import numpy as np, cv2, sprite as S, sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
from pathlib import Path
HERE = Path(__file__).resolve().parents[1]; O = HERE / "build"; O.mkdir(exist_ok=True); BPM, PER, N, K = 126, 8, 112, 28          # 28 colours + the line: two GBA palettes
ds = [np.load(HERE / "frames" / f"part{i}.npz") for i in range(4)]; n = sum(len(d["b"]) for d in ds); fr = [None] * n
for d in ds:
    rgb, a = d["rgb"], d["a"]
    with ThreadPoolExecutor(4) as ex: r = list(ex.map(lambda j: S.small(rgb[j], a[j], N), range(len(a))))
    for b, x in zip(d["b"], r): fr[int(round(b * PER))] = x
assert all(x is not None for x in fr)
def tidy(m):
    """no loose dots: only her, and anything of 6 dots or more"""
    k, l, st, _ = cv2.connectedComponentsWithStats(m.astype(np.uint8), connectivity=8); return m & np.isin(l, [i for i in range(1, k) if st[i, 4] >= 6])
fr = [(c, tidy(m)) for c, m in fr]; pal = S.palette([c for c, _ in fr[::4]], [m for _, m in fr[::4]], K); ix = np.stack([S.index(c, m, pal) for c, m in fr])
low = np.array([np.flatnonzero(f.any(1))[-1] for f in ix]); to = low.max(); from scipy import ndimage as nd
up = to - low; sm = nd.gaussian_filter1d(nd.minimum_filter1d(up.astype(float), 5, mode="wrap"), .9, mode="wrap", radius=2); mv = np.zeros(len(up), int); cur = int(sm[0])      # one floor for every picture: smooth, and never a boot below it
for i in [*range(len(up)), *range(len(up))]: cur = int(np.floor(sm[i])) if sm[i] < cur or sm[i] > cur + 1.15 else cur; mv[i] = cur
assert (mv <= up).all(); dl = np.abs(np.diff(np.r_[mv[-1], mv])); print("height changes: 1 dot", int((dl == 1).sum()), "more", int((dl > 1).sum()), "| boots above the floor, dots:", np.bincount(up - mv)); ix = np.stack([np.roll(f, m, 0) for f, m in zip(ix, mv)])
on = ix.any(0); ys, xs = np.flatnonzero(on.any(1)), np.flatnonzero(on.any(0)); assert ys[0] > 0 and ys[-1] < ix.shape[1] and xs[0] > 0 and xs[-1] < ix.shape[2] - 1, "cut off"
ix = ix[:, ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1]; nf, h, w = ix.shape; low = [int(np.flatnonzero(f.any(1))[-1]) for f in ix]; foot = h; mid = fr[0][1].shape[1] // 2 - int(xs[0])
print("sprite", w, h, "frames", nf, "feet at", foot, "lowest row min/max", min(low), max(low), "middle", mid)
out, at = bytearray(), [0]
for f in ix:
    v = f.ravel(); cut = np.flatnonzero(np.diff(v)) + 1; st = np.concatenate([[0], cut]); ln = np.diff(np.concatenate([st, [len(v)]]))
    for s_, l_ in zip(st, ln):
        while l_ > 0: q = min(255, int(l_)); out += bytes((q, int(v[s_]))); l_ -= q
    at.append(len(out))
(O / "sprites.bin").write_bytes(out); full = [0] + [0xFF000000 | int(r) << 16 | int(g) << 8 | int(b) for r, g, b in [S.INK, *pal]]
(O / "sprites.h").write_text(f"// made by pack.py\n#define SW {w}\n#define SH {h}\n#define NFRAMES {nf}\n#define FRAME_US {round(60e6 / BPM / PER)}\n#define FOOT_Y {foot}\n#define MID_X {mid}\nstatic const uint32_t spritePal[] = {{{','.join(hex(x) for x in full)}}};\nstatic const uint32_t spriteAt[NFRAMES + 1] = {{{','.join(map(str, at))}}};\n")
rgba = np.array([[0, 0, 0, 0], [*S.INK, 255], *[[*p, 255] for p in pal]], np.uint8); np.savez_compressed(O / "sprites.npz", ix=ix, pal=rgba)
# tray icon: her head
f = ix[int(sys.argv[1]) if len(sys.argv) > 1 else 40]; r0 = np.flatnonzero(f.any(1))[0]; row = np.flatnonzero(f[r0 + 8]); cx = int(row.mean()); H = 24; g = np.pad(f, 24)[r0 + 24 - 1:r0 + 24 - 1 + H, cx + 24 - H // 2:cx + 24 + H // 2]; im = Image.fromarray(rgba[g]).resize((H * 10, H * 10), Image.NEAREST)
im.resize((256, 256), Image.NEAREST).save(O / "pet.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48)], bitmap_format="bmp"); print("bytes", len(out))
