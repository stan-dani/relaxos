#!/usr/bin/env python3
"""Turn a manga or comic (CBZ/ZIP, or a folder of images) into a RelaxOS .rlx book.

A whole page is unreadable on the Sticky's 3.97" screen, so each page is cut into its panels
(white gutters, recursive X-Y cut), put in reading order (right to left for manga), scaled to fill
the screen below the status pill (480 x 740) and made black and white for e-paper. Big panels are
split in two. The Sticky only has to show the result: no image work there.

    python3 rlx_manga.py Black_Jack_01.cbz --out ../books
    python3 rlx_manga.py my_comic_folder --ltr --title "My comic" --author "Someone"

Writes one file, <Title>.rlx: the panels, the title and author, and the cover for the shelf.
Needs Pillow and numpy.
"""
import argparse, io, os, re, struct, sys, zipfile
import numpy as np
from PIL import Image, ImageOps

W, H = 480, 740            # a panel on the Sticky (the status pill is above it)
COV_W, COV_H = 274, 414    # the shelf's large cover, inside its border
IMAGE_EXT = ('.jpg', '.jpeg', '.png', '.webp', '.gif', '.bmp')


def natural(s):
    return [int(t) if t.isdigit() else t.lower() for t in re.split(r'(\d+)', s)]


def load_pages(src):
    """The page images, in order."""
    if os.path.isdir(src):
        names = sorted((n for n in os.listdir(src) if n.lower().endswith(IMAGE_EXT)), key=natural)
        return [Image.open(os.path.join(src, n)) for n in names]
    with zipfile.ZipFile(src) as z:
        names = sorted((n for n in z.namelist() if n.lower().endswith(IMAGE_EXT) and not n.startswith('__MACOSX')),
                       key=natural)
        return [Image.open(io.BytesIO(z.read(n))) for n in names]


def gray(img):
    img = ImageOps.exif_transpose(img)
    if img.mode in ('RGBA', 'LA', 'P'):
        bg = Image.new('RGB', img.size, 'white')
        img = img.convert('RGBA')
        bg.paste(img, mask=img.split()[-1])
        img = bg
    return img.convert('L')


def ink_mask(a):
    return a < 200  # dark enough to be drawing, not paper


def trim(a, box):
    """The box shrunk to the ink inside it (None if it is empty)."""
    x0, y0, x1, y1 = box
    m = ink_mask(a[y0:y1, x0:x1])
    rows, cols = np.where(m.any(axis=1))[0], np.where(m.any(axis=0))[0]
    if len(rows) == 0:
        return None
    return (x0 + cols[0], y0 + rows[0], x0 + cols[-1] + 1, y0 + rows[-1] + 1)


def gutters(profile, min_gap):
    """Runs of empty lines at least min_gap long: (start, end) pairs, not touching the edges."""
    out, start = [], None
    for i, empty in enumerate(profile):
        if empty and start is None:
            start = i
        elif not empty and start is not None:
            if i - start >= min_gap and start > 0:
                out.append((start, i))
            start = None
    return out


def longest_runs(m):
    """For each row of a boolean array, its longest run of True."""
    out = np.zeros(m.shape[0], dtype=int)
    for i, row in enumerate(m):
        if not row.any():
            continue
        d = np.diff(np.concatenate(([0], row.view(np.int8), [0])))
        starts, ends = np.where(d == 1)[0], np.where(d == -1)[0]
        out[i] = (ends - starts).max()
    return out


def frame_gaps(m, min_gap):
    """Gutters a speech bubble crosses: a panel's bottom frame line, a band with little ink, the
    next panel's top frame line. Returns (start, end) of such bands."""
    n, width = m.shape
    frame = longest_runs(m) >= 0.25 * width
    ink = m.mean(axis=1)
    out, last = [], None
    for i in range(n):
        if frame[i]:
            if last is not None and min_gap <= i - last - 1 <= 60 and ink[last + 1:i].max() < 0.4 and ink[last + 1:i].mean() < 0.2:
                out.append((last + 1, i))
            last = i
    return out


def cut(a, box, page_w, page_h, rtl, depth=0):
    """Recursive X-Y cut along white gutters. Returns panel boxes in reading order."""
    box = trim(a, box)
    if box is None:
        return []
    x0, y0, x1, y1 = box
    if depth > 6:
        return [box]
    m = ink_mask(a[y0:y1, x0:x1])
    gap = max(4, int(min(page_w, page_h) * 0.008))
    # A line is a gutter if (almost) no ink crosses it.
    row_empty = m.mean(axis=1) < 0.004
    col_empty = m.mean(axis=0) < 0.004
    rows = gutters(row_empty, gap) or frame_gaps(m, gap)
    if rows:  # top to bottom first
        cuts = [y0] + [y0 + (s + e) // 2 for s, e in rows] + [y1]
        parts = [(x0, cuts[i], x1, cuts[i + 1]) for i in range(len(cuts) - 1)]
        return [p for part in parts for p in cut(a, part, page_w, page_h, rtl, depth + 1)]
    cols = gutters(col_empty, gap)
    if cols:
        cuts = [x0] + [x0 + (s + e) // 2 for s, e in cols] + [x1]
        parts = [(cuts[i], y0, cuts[i + 1], y1) for i in range(len(cuts) - 1)]
        if rtl:
            parts.reverse()  # manga: the right-hand panel comes first
        return [p for part in parts for p in cut(a, part, page_w, page_h, rtl, depth + 1)]
    return [box]


def blobs(a):
    """Separate drawings on the page: connected ink (slightly thickened so a frame's gaps close)."""
    from scipy import ndimage
    m = ndimage.binary_dilation(ink_mask(a), iterations=2)
    lab, n = ndimage.label(m)
    return [(sl[1].start, sl[0].start, sl[1].stop, sl[0].stop) for sl in ndimage.find_objects(lab) if sl]


def reading_order(boxes, rtl, tol):
    """Orders panel boxes like a reader: split into bands no panel crosses (top first), else into
    columns (right first for manga), and so on inside each."""
    if len(boxes) <= 1:
        return boxes
    for axis in (1, 0):  # rows, then columns
        b = sorted(boxes, key=lambda q: q[axis])
        groups, cur, end = [], [b[0]], b[0][axis + 2]
        for q in b[1:]:
            if q[axis] >= end - tol:
                groups.append(cur)
                cur, end = [q], q[axis + 2]
            else:
                cur.append(q)
                end = max(end, q[axis + 2])
        groups.append(cur)
        if len(groups) > 1:
            if axis == 0 and rtl:
                groups.reverse()
            return [q for g in groups for q in reading_order(g, rtl, tol)]
    return sorted(boxes, key=lambda q: (q[1], -q[0] if rtl else q[0]))


def panels_of(img, rtl):
    """The panels of one page, in reading order; small bits (page numbers, specks) are dropped.
    Panels are the big separate drawings on the page (a speech bubble that crosses a gutter stays
    with its panel); ones still joined are cut along clean white gutters."""
    a = np.asarray(img)
    h, w = a.shape
    big = 0.02 * w * h
    found = [b for b in blobs(a) if (b[2] - b[0]) * (b[3] - b[1]) >= big]
    # Drop boxes inside another one (a bubble drawn over a panel's frame).
    found = [b for b in found if not any(o != b and o[0] <= b[0] and o[1] <= b[1] and o[2] >= b[2] and o[3] >= b[3] for o in found)]
    boxes = [p for b in found for p in cut(a, b, w, h, rtl)]
    min_side = 0.06 * min(w, h)
    boxes = [b for b in boxes if (b[2] - b[0]) >= min_side and (b[3] - b[1]) >= min_side
             and ink_mask(a[b[1]:b[3], b[0]:b[2]]).mean() >= 0.03]  # not a near-empty strip
    if not boxes:
        t = trim(a, (0, 0, w, h))
        return [t] if t else []
    return reading_order(boxes, rtl, tol=int(0.02 * h))


def fit_parts(box, rtl):
    """Splits a panel that would be shown small: a wide one (it would fill under half the screen's
    height) into a right and a left part, a very tall one into top and bottom, with some overlap."""
    x0, y0, x1, y1 = box
    bw, bh = x1 - x0, y1 - y0
    if bw / bh > 2.2 and W / bw < 0.6:  # wide, and shown at under 60%: text would be too small
        n = 3 if bw / bh > 3.6 else 2
        step, ov = bw / n, bw // 10
        parts = [(max(x0, int(x0 + k * step) - ov), y0, min(x1, int(x0 + (k + 1) * step) + ov), y1) for k in range(n)]
        return parts[::-1] if rtl else parts
    if bh / bw > 2.4 * H / W:  # very tall
        mid, ov = y0 + bh // 2, bh // 12
        return [(x0, y0, x1, mid + ov), (x0, mid - ov, x1, y1)]
    return [box]


GAP = 18  # between panels stacked on one screen


def screens(crops):
    """Groups a page's panels into screens: wide panels that fill only part of the screen's height
    are stacked (in reading order) while they fit, so there is less tapping and white space."""
    out, cur, used = [], [], 0
    for im in crops:
        s = min(W / im.width, 2.0)
        hh = im.height * s
        stackable = hh <= 0.62 * H and s <= H / im.height
        if stackable and cur and used + GAP + hh <= H:
            cur.append(im); used += GAP + hh
            continue
        if cur:
            out.append(cur)
        cur, used = [im], hh if stackable else H + 1
    if cur:
        out.append(cur)
    return out


def screen_bits(group):
    """One screen: a single panel fitted to it, or several stacked, each as wide as the screen."""
    if len(group) == 1:
        return to_bits(group[0], W, H)
    sized = []
    for im in group:
        s = min(W / im.width, 2.0)
        sized.append(im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS))
    total = sum(i.height for i in sized) + GAP * (len(sized) - 1)
    canvas = Image.new('L', (W, H), 255)
    y = max(0, (H - total) // 2)
    for i in sized:
        canvas.paste(i, ((W - i.width) // 2, y))
        y += i.height + GAP
    return to_bits(canvas, W, H)


def to_bits(img, w, h):
    """Fits img into w x h on white, adds contrast, dithers to black and white: packed 1-bit rows."""
    s = min(w / img.width, h / img.height)
    nw, nh = max(1, round(img.width * s)), max(1, round(img.height * s))
    small = img.resize((nw, nh), Image.LANCZOS)
    canvas = Image.new('L', (w, h), 255)
    canvas.paste(small, ((w - nw) // 2, (h - nh) // 2))
    # Line art stays crisp; light screentones become dots rather than mush.
    canvas = canvas.point(lambda v: 0 if v < 40 else 255 if v > 225 else int((v - 40) * 255 / 185))
    bw = canvas.convert('1')  # Floyd-Steinberg
    a = ~np.asarray(bw, dtype=bool)  # True = black
    return np.packbits(a, axis=1).tobytes()


def cover_bits(img):
    """The shelf cover: fill COV_W x COV_H (crop the longer side), dithered."""
    s = max(COV_W / img.width, COV_H / img.height)
    big = img.resize((max(COV_W, round(img.width * s)), max(COV_H, round(img.height * s))), Image.LANCZOS)
    left, top = (big.width - COV_W) // 2, (big.height - COV_H) // 2
    c = big.crop((left, top, left + COV_W, top + COV_H))
    c = c.point(lambda v: max(0, min(255, int((v - 128) * 1.25 + 140))))
    a = ~np.asarray(c.convert('1'), dtype=bool)
    return np.packbits(a, axis=1).tobytes()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('source', nargs='+', help='a .cbz/.zip of page images, or a folder of them')
    ap.add_argument('--out', default='.', help='folder to write to (default: here)')
    ap.add_argument('--title', help='default: the file name')
    ap.add_argument('--author', default='')
    ap.add_argument('--ltr', action='store_true', help='read left to right (western comics); manga is right to left')
    ap.add_argument('--no-split', action='store_true', help='do not split two-page spreads')
    args = ap.parse_args()
    args.source = ' '.join(args.source)  # a name with spaces typed without quotes
    if not os.path.exists(args.source):
        sys.exit('Not found: ' + args.source)

    rtl = not args.ltr
    title = args.title or re.sub(r'[_]+', ' ', os.path.splitext(os.path.basename(args.source.rstrip('/')))[0])
    safe = re.sub(r'[^A-Za-z0-9.-]+', '_', title).strip('_')[:40] or 'Manga'
    pages = load_pages(args.source)
    if not pages:
        sys.exit('No images found in ' + args.source)

    os.makedirs(args.out, exist_ok=True)
    table, blobs, cover = [], [], None
    for n, page in enumerate(pages):
        g = gray(page)
        if cover is None:
            cover = cover_bits(g)
        halves = [g]
        if not args.no_split and g.width > g.height * 1.15:  # a two-page spread
            l, r = g.crop((0, 0, g.width // 2, g.height)), g.crop((g.width // 2, 0, g.width, g.height))
            halves = [r, l] if rtl else [l, r]
        for half in halves:
            boxes = [p for b in panels_of(half, rtl) for p in fit_parts(b, rtl)]
            if n == 0 and len(boxes) > 1:  # the cover is one picture, not panels
                boxes = [trim(np.asarray(half), (0, 0, half.width, half.height))]
            first = len(blobs)
            groups = screens([half.crop(b) for b in boxes])
            for g in groups:
                blobs.append(screen_bits(g))
            table.append((first, len(groups)))
        print(f'\rpage {n + 1}/{len(pages)}: {len(blobs)} screens', end='', flush=True)
    print()

    rlx = os.path.join(args.out, safe + '.rlx')
    # One file: the panels, then the title, author and shelf cover (the Sticky makes its
    # .meta and .cov from these the first time it opens the manga).
    head = 16 + 4 * len(table)
    extras = head + len(blobs) * len(blobs[0])
    clean = lambda s: s.replace('\n', ' ').replace('\r', ' ')
    with open(rlx, 'wb') as f:
        f.write(b'RLX1' + struct.pack('<HHHHI', len(table), len(blobs), W, H, extras))
        for first, count in table:
            f.write(struct.pack('<HH', first, count))
        for b in blobs:
            f.write(b)
        text = f'{clean(title)}\n{clean(args.author)}\n'.encode('utf-8')
        f.write(struct.pack('<H', len(text)) + text)
        f.write(b'RCV1' + struct.pack('<HH', COV_W, COV_H) + cover)
    size = os.path.getsize(rlx)
    print(f'{rlx}: {len(table)} pages, {len(blobs)} screens, {size / 1e6:.1f} MB')


if __name__ == '__main__':
    main()
