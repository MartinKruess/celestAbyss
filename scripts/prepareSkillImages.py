"""Split the reviewed source layouts into unassigned, lossless icon candidates."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parents[1] / 'SkillImages'


def runs(mask, minimum=150):
    edges = np.diff(np.r_[False, mask, False].astype(int))
    return [(int(a), int(b)) for a, b in zip(np.where(edges == 1)[0], np.where(edges == -1)[0]) if b-a >= minimum]


def panels(image):
    if image.size != (1536, 1024):
        return [(0, 0, image.width, image.height)]
    bright = np.asarray(image.convert('RGB')).max(axis=2) > 45
    boxes = []
    for top, bottom in [(0, 510), (510, 1024)]:
        row_boxes = []
        columns = runs(bright[top+40:bottom-35].sum(axis=0) >= 25)
        for left, right in columns:
            rows = runs(bright[top:bottom, left+10:right-10].sum(axis=1) >= 25)
            if len(rows) != 1:
                raise ValueError(f'Ambiguous panel rows: {rows}')
            y0, y1 = rows[0]
            row_boxes.append((left, top+y0, right, top+y1))
        # Use the shared frame height: a dark corner must not shorten one panel.
        y0 = min(b[1] for b in row_boxes)
        y1 = max(b[3] for b in row_boxes)
        for left, _, right, _ in row_boxes:
            boxes.append((max(0, left-3), max(0, y0-3), min(image.width, right+3), min(image.height, y1+3)))
    if len(boxes) not in (5, 6):
        raise ValueError(f'Unexpected panel count: {len(boxes)}')
    return boxes


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--plan', action='store_true')
    args = parser.parse_args()
    sources = sorted((ROOT / 'Quellen').glob('*.png'))
    plan = []
    for source in sources:
        with Image.open(source) as image:
            boxes = panels(image)
            plan.append((source, boxes))
            print(f'{source.name}: {len(boxes)} | {boxes}')
    if args.plan:
        return
    destination = ROOT / 'Unzugeordnet'
    if destination.exists():
        raise FileExistsError(f'Output already exists: {destination}')
    destination.mkdir()
    records = []
    for source, boxes in plan:
        with Image.open(source) as image:
            for index, box in enumerate(boxes, 1):
                name = f'{source.stem}__{index:02d}.png'
                path = destination / name
                if len(boxes) == 1:
                    shutil.copy2(source, path)
                    padding = (0, 0)
                    size = image.size
                    method = 'Original single image copied unchanged'
                else:
                    crop = image.crop(box)
                    side = max(512, crop.width, crop.height)
                    padding = ((side-crop.width)//2, (side-crop.height)//2)
                    canvas = Image.new(image.mode, (side, side), 'black')
                    canvas.paste(crop, padding)
                    canvas.save(path)
                    size = canvas.size
                    method = 'Exact panel crop; centred black padding; no resampling'
                with Image.open(path) as saved:
                    check = saved.crop((padding[0], padding[1], padding[0]+box[2]-box[0], padding[1]+box[3]-box[1]))
                    if check.mode != image.mode or check.tobytes() != image.crop(box).tobytes():
                        raise ValueError(f'Source pixel mismatch: {name}')
                records.append(dict(reviewNumber=len(records)+1, file=name, source=f'Quellen/{source.name}', sourceSha256=sha(source),
                                    position=index, crop=box, padding=padding, size=size, method=method,
                                    sha256=sha(path), status='unassigned', skillNumber=None))
    (destination / 'inventory.json').write_text(json.dumps(dict(images=records), ensure_ascii=False, indent=2), encoding='utf-8')
    # Small, numbered previews for the joint selection. Originals stay at native quality.
    font = ImageFont.truetype('C:/Windows/Fonts/arial.ttf', 14)
    page_size = 24
    for start in range(0, len(records), page_size):
        group = records[start:start+page_size]
        sheet = Image.new('RGB', (1200, 6*240), '#202020')
        draw = ImageDraw.Draw(sheet)
        for offset, record in enumerate(group):
            x, y = (offset % 4)*300, (offset//4)*240
            with Image.open(destination / record['file']) as icon:
                thumb = ImageOps.contain(icon.convert('RGB'), (290, 210))
                sheet.paste(thumb, (x+(300-thumb.width)//2, y))
            label = f"{start+offset+1:03d}  {Path(record['source']).stem} / {record['position']:02d}"
            draw.text((x+5, y+213), label[:40], fill='white', font=font)
        sheet.save(ROOT / f'einzelbilder-uebersicht-{start//page_size+1:02d}.jpg', quality=92)
    print(f'Prepared and pixel-verified {len(records)} candidates from {len(sources)} source files.')


if __name__ == '__main__':
    main()
