# Makes the picture folders (pictures\...) for album_test.exe.
#   python -I -B make_pictures.py <test folder>
# Every picture is drawn here: four coloured quarters (red, green, blue,
# yellow from the top left), so the test can tell scaling and turning apart.
import ctypes
import os
import random
import shutil
import sys

from PIL import Image, ImageDraw, features

RED, GREEN, BLUE, YELLOW = (220, 40, 40), (40, 200, 60), (40, 60, 220), (230, 210, 40)


def quarters(w, h, mode='RGB'):
    img = Image.new('RGB', (w, h))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, w // 2 - 1, h // 2 - 1], fill=RED)
    d.rectangle([w // 2, 0, w - 1, h // 2 - 1], fill=GREEN)
    d.rectangle([0, h // 2, w // 2 - 1, h - 1], fill=BLUE)
    d.rectangle([w // 2, h // 2, w - 1, h - 1], fill=YELLOW)
    return img if mode == 'RGB' else img.convert(mode)


# How PIL's exif_transpose turns a picture with this orientation upright;
# the stored picture is the upright one turned the other way.
UPRIGHT = {2: Image.FLIP_LEFT_RIGHT, 3: Image.ROTATE_180, 4: Image.FLIP_TOP_BOTTOM, 5: Image.TRANSPOSE,
           6: Image.ROTATE_270, 7: Image.TRANSVERSE, 8: Image.ROTATE_90}
INVERSE = {Image.FLIP_LEFT_RIGHT: Image.FLIP_LEFT_RIGHT, Image.ROTATE_180: Image.ROTATE_180,
           Image.FLIP_TOP_BOTTOM: Image.FLIP_TOP_BOTTOM, Image.TRANSPOSE: Image.TRANSPOSE,
           Image.ROTATE_270: Image.ROTATE_90, Image.TRANSVERSE: Image.TRANSVERSE, Image.ROTATE_90: Image.ROTATE_270}


def save_turned(upright_img, orientation, path):
    stored = upright_img if orientation == 1 else upright_img.transpose(INVERSE[UPRIGHT[orientation]])
    exif = Image.Exif()
    exif[0x0112] = orientation
    stored.save(path, quality=95, exif=exif.tobytes())
    # Check with PIL that it reads back upright.
    from PIL import ImageOps
    back = ImageOps.exif_transpose(Image.open(path))
    assert back.size == upright_img.size, (path, back.size)


def hide(path):
    ctypes.windll.kernel32.SetFileAttributesW(path, 0x2 | 0x4)   # hidden, system


def main(root):
    out = os.path.join(root, 'pictures')
    if os.path.isdir(out):
        for name in os.listdir(out):
            p = os.path.join(out, name)
            if os.path.isdir(p):
                for dirpath, dirnames, filenames in os.walk(p):
                    for f in filenames:
                        ctypes.windll.kernel32.SetFileAttributesW(os.path.join(dirpath, f), 0x80)
                shutil.rmtree(p)
    os.makedirs(out, exist_ok=True)

    # album: the write test's three pictures, and what is not one.
    album = os.path.join(out, 'album')
    os.makedirs(os.path.join(album, 'more'))
    quarters(1920, 1080).save(os.path.join(album, '01 landscape.jpg'), quality=92)
    quarters(600, 900).save(os.path.join(album, '02 kuva \u00e4.png'))
    save_turned(quarters(1200, 1600), 6, os.path.join(album, '03 rotated.jpg'))
    rnd = random.Random(7)
    with open(os.path.join(album, 'broken.jpg'), 'wb') as f:
        f.write(bytes(rnd.randrange(256) for _ in range(4096)))
    with open(os.path.join(album, 'notes.txt'), 'w', encoding='utf-8') as f:
        f.write('not a picture\n')
    with open(os.path.join(album, 'desktop.ini'), 'w', encoding='utf-8') as f:
        f.write('[.ShellClassInfo]\n')
    hide(os.path.join(album, 'desktop.ini'))
    quarters(64, 64).save(os.path.join(album, 'more', '05 inner.png'))

    # formats: one of each kind, and odd sizes.
    fm = os.path.join(out, 'formats')
    os.makedirs(fm)
    quarters(320, 200).save(os.path.join(fm, 'a.bmp'))
    frames = [Image.new('RGB', (200, 200), (255, 0, 0)), Image.new('RGB', (200, 200), (0, 0, 255))]
    frames[0].save(os.path.join(fm, 'b.gif'), save_all=True, append_images=frames[1:], duration=200, loop=0)
    quarters(300, 300).save(os.path.join(fm, 'c.tif'), compression='tiff_lzw')
    if features.check('webp'):
        quarters(300, 300).save(os.path.join(fm, 'd.webp'), quality=90)
    alpha = Image.new('RGBA', (256, 256), (0, 0, 0, 0))
    ImageDraw.Draw(alpha).ellipse([64, 64, 191, 191], fill=(40, 200, 60, 255))
    alpha.save(os.path.join(fm, 'e alpha.png'))
    # 40000 in every pixel (PIL's paste of a number into I;16 keeps one byte).
    gray16 = Image.frombytes('I;16', (200, 100), (40000).to_bytes(2, 'little') * (200 * 100))
    gray16.save(os.path.join(fm, 'f 16bit.png'))
    assert Image.open(os.path.join(fm, 'f 16bit.png')).getpixel((100, 50)) == 40000
    quarters(200, 100, 'L').save(os.path.join(fm, 'g gray.jpg'), quality=92)
    quarters(200, 100, 'CMYK').save(os.path.join(fm, 'h cmyk.jpg'), quality=92)
    quarters(6000, 4000).save(os.path.join(fm, 'i huge.jpg'), quality=85)
    Image.new('RGB', (1, 1), (10, 20, 30)).save(os.path.join(fm, 'j tiny.png'))
    quarters(5000, 100).save(os.path.join(fm, 'k panorama.png'))
    quarters(50, 4000).save(os.path.join(fm, 'l tall.png'))
    # Not pictures under a picture's name: a video (as "GIFs" from the web often are) and a web page.
    with open(os.path.join(fm, 'm video.gif'), 'wb') as f:
        f.write(b'\x00\x00\x00\x20ftypisom\x00\x00\x02\x00isomiso2avc1mp41' + bytes(300))
    with open(os.path.join(fm, 'n page.jpg'), 'w', encoding='utf-8') as f:
        f.write('<!DOCTYPE html>\n<html><head><title>Not Found</title></head><body>404</body></html>\n')

    # orient: the eight EXIF orientations of one 400x200 picture.
    orient = os.path.join(out, 'orient')
    os.makedirs(orient)
    for o in range(1, 9):
        save_turned(quarters(400, 200), o, os.path.join(orient, 'o%d.jpg' % o))
    # A phone's 12-megapixel photo, stored on its side.
    save_turned(quarters(3024, 4032), 6, os.path.join(orient, 'p phone.jpg'))

    # many: more than the plugin reads (48).
    many = os.path.join(out, 'many')
    os.makedirs(many)
    for i in range(1, 61):
        Image.new('RGB', (64, 48), (i * 4, 100, 255 - i * 4)).save(os.path.join(many, 'p%d.png' % i))

    # empty: no files at all.
    os.makedirs(os.path.join(out, 'empty'))
    print('made', out, '(webp: %s)' % features.check('webp'))


if __name__ == '__main__':
    main(sys.argv[1])
