"""Original engraved plates for the field folio and instruments. Run with Python 3 and fontTools."""
from math import cos, sin, pi, hypot
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

OUTPUT = Path(__file__).resolve().parents[1] / "Content/Type/Plates.ttf"
glyphs = {}
metrics = {}


def start():
    global pen
    pen = TTGlyphPen(None)


def finish(name, width):
    glyph = pen.glyph()
    glyph.recalcBounds(None)
    glyphs[name] = glyph
    metrics[name] = (width, glyph.xMin)


def outline(points):
    # Uniform winding keeps intersecting strokes filled.
    contour = [(round(x), round(800 - y)) for x, y in points]
    if sum(x*b - y*a for (x, y), (a, b) in zip(contour, contour[1:]+contour[:1])) > 0:
        contour.reverse()
    pen.moveTo(contour[0])
    for point in contour[1:]:
        pen.lineTo(point)
    pen.closePath()


def dot(x, y, r):
    outline([(x+r*cos(i*pi/8), y+r*sin(i*pi/8)) for i in range(16)])


def stroke(points, width, end):
    left, right = [], []
    n = len(points)-1
    for i, (x, y) in enumerate(points):
        x0, y0 = points[max(0, i-1)]
        x1, y1 = points[min(n, i+1)]
        dx, dy = x1-x0, y1-y0
        r = (width+(end-width)*i/n) / (2*hypot(dx, dy))
        left.append((x-dy*r, y+dx*r))
        right.append((x+dy*r, y-dx*r))
    outline(left + right[::-1])


def curve(a, b, c, d, width, end):
    points = []
    for i in range(25):
        t = i/24
        s = 1-t
        points.append(tuple(s**3*A + 3*s*s*t*B + 3*s*t*t*C + t**3*D
                            for A, B, C, D in zip(a, b, c, d)))
    stroke(points, width, end)


def ray():
    # Fan of tapered cuts, from the cephalic fins down through each wing.
    for side in (-1, 1):
        def cut(a, b, c, d, w=12, e=6):
            curve(*[(1300+side*x, y) for x, y in (a, b, c, d)], w, e)

        cut((0, 250), (94, 262), (93, 200), (69, 112), 13, 17)
        cut((69, 107), (125, 128), (82, 248), (181, 267), 7, 24)
        cut((176, 267), (409, 310), (778, 211), (1279, 78), 20, 10)
        cut((1279, 79), (1001, 212), (819, 606), (203, 681), 12, 16)
        cut((205, 680), (152, 688), (125, 767), (22, 744), 18, 9)
        cut((27, 743), (32, 648), (174, 618), (178, 326), 16, 3)
        cut((162, 280), (168, 541), (50, 557), (21, 688), 12, 3)
        cut((63, 293), (81, 329), (130, 303), (133, 262), 8, 8)
        dot(1300+side*102, 288, 13)
        for i in range(20):
            t = i / 19
            x, y = 196+952*t, 308-159*t*t
            cut((x, y), (x-50*t, y+60), (236+451*t, 553-40*t),
                (96+571*t+11*sin(pi*t), 701-167*t), 17-6*t, 3)
        for i in range(6):
            y = 338+32*i
            cut((35, y), (63, y+15), (82, y+13), (120-6*i, y-16), 4, 12)
        for i in range(9):
            cut((183+39*i, 582-12*i), (159+49*i, 601-14*i),
                (135+48*i, 656-14*i), (121+39*i, 680-12*i), 7, 3)
    curve((1300, 580), (1311, 820), (1291, 1150), (1591, 865), 32, 3)
    curve((1300, 698), (1291, 788), (1246, 854), (1198, 889), 11, 2)


def shell():
    for i in range(-4, 5):
        a = i*.317
        reach = 640 - 124*abs(a)
        x, y = 500+reach*sin(a), 785-reach*cos(a)
        curve((500+i*25, 792), (500+42*i, 630), (x-13*i, y+70), (x, y), 20, 42)
        dot(x, y, 35)
    for side in (-1, 1):
        curve((500+side*478, 587), (500+side*438, 791),
              (500+side*80, 728), (500+side*89, 868), 29, 39)
    stroke([(410, 863), (590, 863)], 40, 40)


def lamp():
    outline([(112, 474), (226, 380), (400, 380), (400, 736), (226, 736), (112, 642)])
    stroke([(478, 312), (478, 802)], 59, 59)
    for i in range(-1, 2):
        stroke([(580, 555+i*131), (931, 555+i*238)], 41, 68)


def build():
    start()
    finish(".notdef", 1000)
    for name, draw, width in (("ray", ray, 2600), ("shell", shell, 1000), ("lamp", lamp, 1000)):
        start()
        draw()
        finish(name, width)
    font = FontBuilder(1000, isTTF=True)
    font.setupGlyphOrder(list(glyphs))
    font.setupCharacterMap({ord("R"): "ray", ord("S"): "shell", ord("L"): "lamp"})
    font.setupGlyf(glyphs)
    font.setupHorizontalMetrics(metrics)
    font.setupHorizontalHeader(ascent=800, descent=-200)
    font.setupNameTable({"familyName": "Pelagic Plates", "styleName": "Regular"})
    font.setupOS2(sTypoAscender=800, sTypoDescender=-200, usWinAscent=800, usWinDescent=200)
    font.setupPost()
    font.font["head"].created = font.font["head"].modified = 3849984000
    font.save(OUTPUT)
    with TTFont(OUTPUT) as check:
        for letter in "RSL":
            name = check.getBestCmap()[ord(letter)]
            plate = check["glyf"][name]
            assert 0 <= plate.xMin < plate.xMax <= check["hmtx"][name][0]
            assert -200 <= plate.yMin < plate.yMax <= 800


if __name__ == "__main__":
    build()
