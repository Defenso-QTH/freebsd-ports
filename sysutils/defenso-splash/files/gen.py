#!/usr/bin/env python3
# Build the animated splash images from defenso.svg and defenso-txt.svg
# (https://defenso.fr/assets/images/).  Needs rsvg-convert and Pillow.
import io, math, re, subprocess, sys
from PIL import Image

src, out = sys.argv[1], sys.argv[2]
sym = open(src + '/defenso.svg').read()
txt = open(src + '/defenso-txt.svg').read()

def path(i):
    for p in re.findall(r'<path.*?/>', sym, re.S):
        if 'id="%s"' % i in p:
            return re.search(r'\sd="([^"]*)"', p).group(1)
gear, hexa = path('path269'), path('path271')
inner = re.sub(r'.*?</defs>|</svg>.*', '', txt, flags=re.S)
defs = re.search(r'<defs.*?</defs>', txt, re.S).group(0)

# The symbol in its own units: 210 x 210, centre 105,105.
OUT = 'matrix(1,0,0,1,-1614.0,410.7)'
def points(d):
    x = y = 0; r = []; c = None
    for t in re.findall(r'[a-zA-Z]|-?[\d.]+', d):
        if t.isalpha(): c = t; n = []; continue
        n.append(float(t))
        if c == 'v': y += n[0]; n = []
        elif c == 'h': x += n[0]; n = []
        elif c == 'V': y = n[0]; n = []
        elif c == 'H': x = n[0]; n = []
        elif len(n) == 2:
            x, y = (x + n[0], y + n[1]) if c.islower() else n; n = []
        else: continue
        r.append((x, y))
        if c in 'mM' : c = 'l' if c == 'm' else 'L'
    return r
def box(p):
    xs, ys = zip(*p)
    return (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2, max(ys) - min(ys)
gx, gy, _ = box(points(gear)); hx, hy, hh = box(points(hexa))
K = 200 / hh		# the hexagon is 200 units high

def symbol(angle=0, scale=1, gop=1, draw=1):
    s = K * .13333333 * scale
    a = math.radians(angle)
    # Turn the shape, not its gradient.
    g = f'''<clipPath id="g"><path d="{gear}" transform="rotate({angle}) scale({s},{-s}) translate({-gx},{-gy})"/></clipPath>
<linearGradient id="lg" gradientUnits="userSpaceOnUse" x1="0" y1="80" x2="0" y2="-80">
<stop offset="0" stop-color="#348e91"/><stop offset="1" stop-color="#266181"/></linearGradient>'''
    h = f'<path d="{hexa}" fill="#358f91" fill-rule="nonzero" transform="scale({K}) translate({-hx},{-hy})"/>'
    if draw < 1:
        n = max(2, int(draw * 90)); pts = ['0,0']
        for i in range(n + 1):
            t = 2 * math.pi * draw * i / n - math.pi / 2
            pts.append(f'{300*math.cos(t):.2f},{300*math.sin(t):.2f}')
        g += f'<clipPath id="w"><polygon points="{" ".join(pts)}"/></clipPath>'
        h = f'<g clip-path="url(#w)">{h}</g>' if draw > 0 else ''
    return f'<defs>{g}</defs>{h}<rect x="-100" y="-100" width="200" height="200" fill="url(#lg)" clip-path="url(#g)" opacity="{gop}"/>'

def render(body, w, h):
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" xmlns:sodipodi="http://sodipodi.sourceforge.net/DTD/sodipodi-0.dtd" width="{w}" height="{h}"><rect width="{w}" height="{h}"/>{body}</svg>'''
    p = subprocess.run(['rsvg-convert'], input=svg.encode(), stdout=subprocess.PIPE, check=True)
    return Image.open(io.BytesIO(p.stdout)).convert('RGBA')

def stack(frames, name):
    w, h = frames[0].size
    im = Image.new('RGBA', (w, h * len(frames)))
    for i, f in enumerate(frames):
        im.paste(f, (0, i * h))
    im.save(f'{out}/{name}', optimize=True)
    print(name, im.size, len(frames), 'frames')

ease = lambda t: (lambda t: t * t * (3 - 2 * t))(min(1, max(0, t)))

N = 20
stack([render(f'<g transform="translate(128,128) scale(1.2)">{symbol(60 * i / N, .96)}</g>', 256, 256)
    for i in range(N)], 'defenso-gear.png')

W, H, N = 360, 320, 24
def reveal(i):
    t = i / (N - 1)
    d = ease(t / .5); g = ease((t - .35) / .4); x = ease((t - .65) / .35)
    s = symbol(-60 * (1 - g), .6 + .4 * g, g, d)
    return render(f'''<g transform="translate({W/2},120) scale(1.1)">{s}</g>
<svg x="{(W-300)/2}" y="{255+12*(1-x)}" width="300" height="45.4" viewBox="0 0 454.72531 68.798645" opacity="{x}">{defs}<g opacity="{x}">{inner}</g></svg>''', W, H)
stack([reveal(i) for i in range(N)], 'defenso-reveal.png')
