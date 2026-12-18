#!/usr/bin/env python3
# Author : Claude Code
"""docs/design の設定画をもとに、data/MODEL の .x を生成して自己検査する(標準ライブラリのみ)。

座標は左手系・Y上・正面-Z。色は単色マテリアル、法線は面ごと。
.x にはコメントを書かない(dx9_compat/xfile.h が解釈できないため)。
"""
import math
import os

MODEL_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'MODEL')


# ---------------------------------------------------------------- 材質
def mat(r, g, b, glow=(0.0, 0.0, 0.0)):
    return (r, g, b, glow)


# 敵
E_RED = mat(0.72, 0.07, 0.07)
E_DARK = mat(0.17, 0.17, 0.20)
E_YELLOW = mat(1.00, 0.80, 0.00)
E_ORANGE = mat(0.90, 0.45, 0.00)
E_EYE = mat(0.30, 0.25, 0.00, (0.85, 0.70, 0.00))
# プレイヤー
P_WHITE = mat(1.00, 0.95, 0.86)
P_NAVY = mat(0.06, 0.19, 0.38)
P_BLUE = mat(0.07, 0.38, 0.70)
P_DARK = mat(0.13, 0.13, 0.14)
P_BLADE = mat(0.62, 0.74, 0.80)
P_GLOW = mat(0.00, 0.20, 0.25, (0.15, 0.75, 0.80))
# ステージ
S_FLOOR = mat(0.17, 0.14, 0.13)
S_LINE = mat(0.66, 0.60, 0.50)
S_YELLOW = mat(0.62, 0.47, 0.10)
S_RED = mat(0.45, 0.08, 0.05)
S_GATE = mat(0.95, 0.14, 0.09)
S_WALL = mat(0.34, 0.37, 0.42)
S_WALL2 = mat(0.28, 0.31, 0.36)
S_FRAME = mat(0.10, 0.10, 0.11)
S_LIGHT = mat(0.66, 0.60, 0.54)
S_BROWN = mat(0.50, 0.29, 0.18)
S_GRAY = mat(0.27, 0.25, 0.25)
S_LAMP = mat(0.85, 0.80, 0.66)


# ---------------------------------------------------------------- 図形
def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def center(pts):
    return tuple(sum(c) / len(pts) for c in zip(*pts))


class Mesh:
    def __init__(self):
        self.faces = []  # (頂点列, 法線, 材質)

    def face(self, pts, material, out):
        """out の向きが表になるように並べて追加する(表面は時計回り = cross(v1-v0, v2-v0) が表向き)"""
        uniq = []
        for p in pts:
            if not uniq or max(abs(c) for c in sub(p, uniq[-1])) > 1e-6:
                uniq.append(p)
        if len(uniq) > 1 and max(abs(c) for c in sub(uniq[0], uniq[-1])) <= 1e-6:
            uniq.pop()
        if len(uniq) < 3:
            return
        n = (0.0, 0.0, 0.0)
        for i in range(1, len(uniq) - 1):
            c = cross(sub(uniq[i], uniq[0]), sub(uniq[i + 1], uniq[0]))
            n = (n[0] + c[0], n[1] + c[1], n[2] + c[2])
        length = math.sqrt(dot(n, n))
        if length < 1e-6:
            return
        n = (n[0] / length, n[1] / length, n[2] / length)
        if dot(n, out) < 0:
            uniq.reverse()
            n = (-n[0], -n[1], -n[2])
        self.faces.append((uniq, n, material))

    def loft(self, rings, material):
        """同じ頂点数の輪をつなぐ。区間ごとに凸であること。material は区間ごとのリストも可"""
        mats = material if isinstance(material, list) else [material] * (len(rings) - 1)
        for k in range(len(rings) - 1):
            a, b = rings[k], rings[k + 1]
            mid = center(a + b)
            for i in range(len(a)):
                j = (i + 1) % len(a)
                quad = [a[i], a[j], b[j], b[i]]
                self.face(quad, mats[k], sub(center(quad), mid))
        self.face(rings[0], mats[0], sub(center(rings[0]), center(rings[1])))
        self.face(rings[-1], mats[-1], sub(center(rings[-1]), center(rings[-2])))

    def box(self, x, y, z, material):
        self.loft([rect('x', v, y, z) for v in x], material)

    def prism(self, axis, poly, a, b, material):
        """凸多角形 poly を axis 方向の a から b まで押し出す"""
        self.loft([[put(axis, t, u, v) for u, v in poly] for t in (a, b)], material)

    def tube(self, axis, sections, material, n=8, c=(0.0, 0.0), squash=1.0, phase=0.5):
        """sections = [(軸上の位置, 半径)] の多角柱。squash は2つ目の断面軸の倍率"""
        rings = []
        for t, r in sections:
            ring = []
            for i in range(n):
                a = 2 * math.pi * (i + phase) / n
                ring.append(put(axis, t, c[0] + r * math.cos(a), c[1] + r * math.sin(a) * squash))
            rings.append(ring)
        self.loft(rings, material)

    def bounds(self):
        pts = [p for f in self.faces for p in f[0]]
        return [(min(c), max(c)) for c in zip(*pts)]


def put(axis, t, u, v):
    """軸上の位置 t と断面座標 (u, v) を xyz にする。断面は x軸=(y,z)、y軸=(x,z)、z軸=(x,y)"""
    return {'x': (t, u, v), 'y': (u, t, v), 'z': (u, v, t)}[axis]


def rect(axis, t, u, v):
    return [put(axis, t, u[0], v[0]), put(axis, t, u[1], v[0]), put(axis, t, u[1], v[1]), put(axis, t, u[0], v[1])]


# ---------------------------------------------------------------- 敵
def enemy_body():
    m = Mesh()
    # 足(黄)と足首
    for s in (-1, 1):
        m.tube('y', [(0, 34), (14, 30)], E_YELLOW, c=(s * 68, -20))
        m.tube('y', [(14, 24), (40, 26)], E_DARK, c=(s * 68, -20))
    # 黒い台座と、下に覗く赤い底
    m.tube('y', [(26, 92), (48, 140), (86, 132)], E_DARK, squash=0.92)
    m.tube('y', [(10, 4), (34, 45)], E_RED, n=4, c=(0, 45))
    # 段重ねの胴(下ほど広い段を積む)
    for y0, y1, r0, r1 in ((80, 132, 132, 106), (124, 178, 112, 86), (170, 218, 92, 68),
                           (210, 250, 70, 50), (242, 280, 50, 32), (272, 306, 30, 5)):
        m.tube('y', [(y0, r0), (y1, r1)], E_RED, squash=0.9)
    # 前面の橙の腹当て
    m.loft([rect('y', 66, (-62, 62), (-146, -90)), rect('y', 142, (-44, 44), (-118, -70))], E_ORANGE)
    m.box((-36, 36), (40, 72), (-150, -100), E_DARK)
    # バイザーの窪みと赤い庇
    m.loft([rect('y', 160, (-48, 48), (-112, -40)), rect('y', 240, (-26, 26), (-84, -30))], E_DARK)
    for s in (-1, 1):
        m.loft([rect('y', 160, sorted((s * 47, s * 63)), (-116, -60)),
                rect('y', 250, sorted((s * 17, s * 29)), (-86, -40))], E_RED)
    # 黄色いバイザー(中央が下がる V 字)
    for s in (-1, 1):
        m.prism('z', [(0, 188), (s * 30, 198), (s * 30, 212), (0, 205)], -119, -86, E_EYE)
    # 背中の黒い背骨
    m.loft([rect('y', 84, (-26, 26), (90, 134)), rect('y', 180, (-21, 21), (60, 96)),
            rect('y', 270, (-13, 13), (24, 48))], E_DARK)
    # 後方の尾
    m.tube('z', [(70, 62), (130, 46), (184, 6)], E_RED, c=(0, 56), squash=0.85)
    m.box((-30, 30), (80, 100), (-130, -40), E_DARK)
    # 肩の関節(±200)までの接続部
    for s in (-1, 1):
        m.tube('x', [(s * 90, 30), (s * 176, 22)], E_DARK, c=(80, -80))
    return m


def enemy_arm(side):
    """side: -1 = armR(外側が -x)、+1 = armL"""
    m = Mesh()
    # 原点の円盤状の関節
    m.tube('z', [(-28, 26), (-20, 32), (20, 32), (28, 26)], E_DARK, n=12, phase=0)
    m.tube('z', [(-34, 14), (34, 14)], E_YELLOW, n=12, phase=0)
    # 橙の柄
    m.tube('y', [(22, 20), (200, 17)], E_ORANGE, n=6, phase=0)
    # ハンマーの頭(長軸は x。外側の端が黄)
    sections = [(132, 46), (108, 66), (74, 66), (38, 66), (-72, 66), (-88, 46)]
    mats = [E_YELLOW, E_YELLOW, E_DARK, E_RED, E_RED]
    rings = []
    for t, r in sections:
        k = r / math.cos(math.pi / 8)
        ring = []
        for i in range(8):
            a = 2 * math.pi * (i + 0.5) / 8
            ring.append((side * t, 241 + k * math.cos(a) * 60 / 66, k * math.sin(a)))
        rings.append(ring)
    m.loft(rings, mats)
    return m


# ---------------------------------------------------------------- プレイヤー
def player_wheel():
    m = Mesh()
    m.tube('x', [(-11, 27), (-7, 30), (7, 30), (11, 27)], P_DARK, n=16, phase=0)
    for s in (-1, 1):
        m.tube('x', [(s * 10, 28), (s * 13, 26)], P_NAVY, n=16, phase=0)
        m.tube('x', [(s * 12, 21), (s * 13.6, 21)], P_DARK, n=16, phase=0)
        # 分割装甲(円弧を3つ)
        for k in range(3):
            a0 = math.radians(k * 120 + 20)
            for i in range(3):
                b0, b1 = a0 + math.radians(i * 30), a0 + math.radians((i + 1) * 30)
                poly = [(r * math.cos(b), r * math.sin(b)) for r, b in ((11, b0), (20, b0), (20, b1), (11, b1))]
                m.prism('x', poly, s * 13, s * 15, P_WHITE)
        m.tube('x', [(s * 13, 6), (s * 15, 5)], P_NAVY)
    return m


def player_body():
    m = Mesh()
    # 節のある腰
    m.box((-6, 6), (37, 72), (-4, 8), P_DARK)
    for y in (38, 47, 56):
        m.box((-11, 11), (y, y + 6), (-9, 9), P_WHITE)
        m.box((-14, -11), (y + 1, y + 5), (-5, 7), P_DARK)
        m.box((11, 14), (y + 1, y + 5), (-5, 7), P_DARK)
    # 胸郭
    m.loft([rect('y', 64, (-10, 10), (-9, 10)), rect('y', 94, (-20, 20), (-12, 13)),
            rect('y', 102, (-16, 16), (-9, 11))], P_WHITE)
    # 胸の V 字装甲
    for s in (-1, 1):
        m.loft([[(0, 70, -13), (s * 8, 76, -11), (s * 21, 96, -13), (0, 87, -17)],
                [(0, 70, -7), (s * 8, 76, -7), (s * 21, 96, -9), (0, 87, -9)]], P_NAVY)
        m.loft([[(0, 76, -15.5), (s * 16, 101, -15), (0, 95, -18)],
                [(0, 76, -10), (s * 16, 101, -10), (0, 95, -10)]], P_WHITE)
        # 脇の装甲と肩の関節
        m.box(sorted((s * 17, s * 21)), (76, 96), (-6, 10), P_NAVY)
        m.tube('x', [(s * 18, 6), (s * 26, 5)], P_DARK, c=(85, 0))
    # 首
    m.tube('y', [(100, 5), (108, 4)], P_DARK, c=(0, 1))
    # 背中のコア
    m.prism('z', [(-9, 98), (3, 100), (8, 90), (3, 75), (-7, 80), (-11, 90)], 10, 18, P_NAVY)
    m.prism('z', [(-7, 96), (2, 98), (6, 89), (2, 78), (-5, 82), (-8, 89)], 17, 22, P_GLOW)
    m.tube('z', [(10, 5.5), (16, 5)], P_NAVY, c=(12, 77), phase=0)
    m.tube('z', [(15, 3.5), (18, 3)], P_GLOW, c=(12, 77), phase=0)
    return m


def player_head():
    m = Mesh()
    # 原点は首の上。顔は -z 側(中心は z=-12)
    m.loft([rect('y', -4, (-6, 6), (-18, -6)), rect('y', 1, (-10, 10), (-21, -2)),
            rect('y', 9, (-10, 10), (-21, 0)), rect('y', 13, (-6, 6), (-18, -4))], P_WHITE)
    m.loft([rect('z', -22.5, (-6.5, 6.5), (-1, 7)), rect('z', -20, (-7.5, 7.5), (-2, 8))], P_DARK)
    for s in (-1, 1):
        m.loft([rect('y', -4.5, sorted((s * 2, s * 6)), (-23, -16)),
                rect('y', 1, sorted((s * 6, s * 9)), (-22.5, -14))], P_WHITE)
    m.box((-8, 8), (7, 9.5), (-24, -19), P_WHITE)
    # 単眼
    m.tube('z', [(-23.5, 3.4), (-22, 3.4)], P_NAVY, n=10, c=(0, 3), phase=0)
    m.tube('z', [(-25, 2.0), (-23, 2.3)], P_GLOW, n=10, c=(0, 3), phase=0)
    return m


def player_arm_r():
    m = Mesh()
    # 上腕と前腕(手首は y=-40)
    m.tube('y', [(-22, 3), (4, 3.5)], P_DARK, c=(-4, 0))
    m.box((-8, 0), (-18, -6), (-4, 4), P_WHITE)
    m.tube('y', [(-39, 2.8), (-24, 4.5)], P_WHITE, c=(-4, 0))
    m.loft([rect('y', -36, (-10, -6), (-4, 4)), rect('y', -30, (-13, -6), (-6.5, 6.5)),
            rect('y', -20, (-10, -5), (-5, 5))], P_BLUE)
    m.tube('x', [(-9, 4), (1, 4)], P_DARK, c=(-21, 0))
    # 右肩の大きな装甲(重ね板)
    m.loft([rect('y', 4, (-17, 3), (-11, 11)), rect('y', 12, (-19, 1), (-10, 10)),
            rect('y', 18, (-15, -5), (-7, 7))], P_NAVY)
    m.loft([rect('y', -3, (-20, -5), (-12, 12)), rect('y', 4, (-16, 0), (-9, 9))], P_BLUE)
    m.loft([rect('y', -11, (-18, -6), (-9, 9)), rect('y', -3, (-14, -2), (-7, 7))], P_NAVY)
    m.box((-21, -16), (1, 7), (-7, 7), P_WHITE)
    return m


def player_arm_l():
    m = Mesh()
    m.tube('x', [(0, 5), (7, 5)], P_DARK, c=(0, 0))
    m.tube('y', [(-20, 3), (0, 3.5)], P_WHITE, c=(4, 0))
    m.box((1, 9), (-14, -5), (-4.5, 4.5), P_WHITE)
    m.tube('x', [(0.5, 4), (8, 4)], P_DARK, c=(-21, 0))
    m.tube('y', [(-38.5, 2.8), (-23, 4.3)], P_WHITE, c=(4, 0))
    m.loft([rect('y', -37, (6, 8), (-3.5, 3.5)), rect('y', -31, (6, 11.5), (-5.5, 5.5)),
            rect('y', -22, (5, 9), (-4.5, 4.5))], P_BLUE)
    return m


def player_hand_r():
    m = Mesh()
    # 手首から握り。柄は y=-20 を z 方向に通る
    m.tube('y', [(-6, 3), (0, 2.5)], P_DARK)
    m.box((-5.5, 4), (-17, -4), (-4, 4.5), P_WHITE)
    for z in (-3.6, -0.6, 2.4):
        m.box((-4, 6.5), (-26, -22), (z, z + 2.4), P_WHITE)
        m.box((4, 6.5), (-23, -15), (z, z + 2.4), P_WHITE)
    # 柄と柄頭
    m.tube('z', [(-14, 2.6), (13, 2.6)], P_DARK, c=(0, -20))
    m.tube('z', [(12, 3.5), (16, 4.5)], P_NAVY, c=(0, -20))
    # 鍔
    m.loft([rect('z', -20, (-4, 4), (-30, -10)), rect('z', -13, (-6.5, 6.5), (-33, -9))], P_NAVY)
    m.box((-3, 3), (-23, -17), (-22.5, -19.5), P_GLOW)
    # 両刃の剣身(切っ先は z=-100)
    m.prism('x', [(-28.5, -20), (-28, -80), (-20, -100), (-12, -80), (-11.5, -20)], -1.2, 1.2, P_BLADE)
    m.prism('x', [(-24, -20), (-23.5, -68), (-20, -80), (-16.5, -68), (-16, -20)], -2, 2, P_NAVY)
    return m


def player_hand_l():
    m = Mesh()
    m.tube('y', [(-7, 3), (0, 2.5)], P_DARK)
    m.loft([rect('y', -18, (-6.5, 4), (-4.5, 4.5)), rect('y', -5, (-4, 4), (-3.5, 3.5))], P_WHITE)
    for z in (-4.8, -1.2, 2.4):
        m.loft([rect('y', -26, (-6, -2.5), (z, z + 2.4)), rect('y', -17, (-6.5, -3), (z, z + 2.4))], P_WHITE)
        m.loft([rect('y', -34, (-1.5, 1), (z, z + 2.4)), rect('y', -26, (-5.5, -3), (z, z + 2.4))], P_WHITE)
    m.loft([rect('y', -24, (3, 5.5), (-3, 0)), rect('y', -14, (2, 6), (-4, 1))], P_WHITE)
    return m


# ---------------------------------------------------------------- ステージ
# CStage は生成時の位置を使わず原点に描くため、ローカル座標がそのままワールド座標になる
FLOOR_Y = 0.0
WALL = 1850.0
WALL_TOP = FLOOR_Y + 140
GATE_HALF = 320.0
FLOOR_HALF = 4200.0
STAND_HALF = 2650.0  # 観客席の内側。角を CHAMFER 落としても |x|,|z| は 2350 以上
CHAMFER = 600.0
STEP_DEPTH = 220.0
STEP_HEIGHT = 110.0
STEPS = 6
CROSS_HALF = 12.0
CIRCLE_SQUARE = 520.0  # 二重円を分割で描く中央の正方形


def floor_color(x, z):
    r = max(abs(x), abs(z))
    if r < WALL and min(abs(x), abs(z)) < CROSS_HALF:
        return S_LINE
    if 1500 < r < 1530:
        return S_LINE
    if 1150 < r < 1175:
        return S_YELLOW
    return S_FLOOR


def stage_floor(m):
    up = (0, 1, 0)
    # 中央の正方形の周上の点(円の分割角と十字線の端)
    angles = [2 * math.pi * i / 32 for i in range(32)]
    half = math.atan(CROSS_HALF / CIRCLE_SQUARE)
    for q in range(4):
        angles += [q * math.pi / 2 - half, q * math.pi / 2 + half]
    angles = sorted(a % (2 * math.pi) for a in angles)
    rim = []
    for a in angles:
        c, s = math.cos(a), math.sin(a)
        k = CIRCLE_SQUARE / max(abs(c), abs(s))
        rim.append((round(c * k, 3), round(s * k, 3)))

    # 中央: 二重円を輪に分割し、外周は正方形の辺につなぐ
    def circle(r, i):
        a = angles[i % len(angles)]
        return (r * math.cos(a), FLOOR_Y, r * math.sin(a))

    rings = ((0, 340, S_FLOOR), (340, 385, S_RED), (385, 440, S_FLOOR), (440, 490, S_LINE))
    for i in range(len(angles)):
        for r0, r1, color in rings:
            m.face([circle(r0, i), circle(r0, i + 1), circle(r1, i + 1), circle(r1, i)], color, up)
        (ax, az), (bx, bz) = rim[i], rim[(i + 1) % len(rim)]
        mx, mz = (ax + bx) / 2, (az + bz) / 2
        m.face([circle(490, i), circle(490, i + 1), (bx, FLOOR_Y, bz), (ax, FLOOR_Y, az)],
               floor_color(mx, mz), up)

    # 外側: 中央の辺と頂点が一致するように格子を切る
    cuts = {FLOOR_HALF, WALL, 1530.0, 1500.0, 1175.0, 1150.0, CIRCLE_SQUARE, CROSS_HALF}
    for x, z in rim:
        cuts.update((abs(x), abs(z)))
    cuts = sorted({s * v for v in cuts for s in (-1, 1)})
    for x0, x1 in zip(cuts, cuts[1:]):
        for z0, z1 in zip(cuts, cuts[1:]):
            x, z = (x0 + x1) / 2, (z0 + z1) / 2
            if max(abs(x), abs(z)) < CIRCLE_SQUARE:
                continue
            m.face([(x0, FLOOR_Y, z0), (x1, FLOOR_Y, z0), (x1, FLOOR_Y, z1), (x0, FLOOR_Y, z1)],
                   floor_color(x, z), up)


def stage_walls(m):
    """内向きの片面だけ。帯とゲートは壁面を分割して塗り分ける(重ねない)"""
    def walls():
        # (壁面上の位置 u, 高さ y) を xyz にする関数と、内向きの法線
        yield (lambda u, y: (u, y, WALL)), (0, 0, -1), True
        yield (lambda u, y: (u, y, -WALL)), (0, 0, 1), False
        yield (lambda u, y: (WALL, y, u)), (-1, 0, 0), False
        yield (lambda u, y: (-WALL, y, u)), (1, 0, 0), False

    bands = [(0, 98, None), (98, 116, S_YELLOW), (116, 140, None)]
    for point, out, gate in walls():
        def panel(u0, u1, y0, y1, color):
            m.face([point(u0, FLOOR_Y + y0), point(u1, FLOOR_Y + y0),
                    point(u1, FLOOR_Y + y1), point(u0, FLOOR_Y + y1)], color, out)

        edges = [-WALL, -1390, -925, -GATE_HALF, GATE_HALF, 925, 1390, WALL]
        for i, (u0, u1) in enumerate(zip(edges, edges[1:])):
            if gate and i == 3:
                # 赤いシャッターと黒い枠
                panel(u0, u0 + 40, 0, 140, S_FRAME)
                panel(u1 - 40, u1, 0, 140, S_FRAME)
                panel(u0 + 40, u1 - 40, 124, 140, S_FRAME)
                y = 0
                for k in range(4):
                    panel(u0 + 40, u1 - 40, y, y + 28, S_GATE)
                    panel(u0 + 40, u1 - 40, y + 28, y + 31, S_FRAME)
                    y += 31
                continue
            # パネルの継ぎ目
            panel(u0, u0 + 16, 0, 140, S_FRAME)
            for y0, y1, color in bands:
                panel(u0 + 16, u1, y0, y1, color or (S_WALL if i % 2 else S_WALL2))


def octagon(half, y):
    c = half - CHAMFER
    return [(c, y, half), (half, y, c), (half, y, -c), (c, y, -half),
            (-c, y, -half), (-half, y, -c), (-half, y, c), (-c, y, half)]


def stage_stands(m):
    colors = (S_LIGHT, S_GRAY, S_BROWN, S_BROWN, S_GRAY, S_LIGHT)
    for k in range(STEPS):
        inner = STAND_HALF + STEP_DEPTH * k
        low, high = FLOOR_Y + STEP_HEIGHT * k, FLOOR_Y + STEP_HEIGHT * (k + 1)
        a, b, c = octagon(inner, low), octagon(inner, high), octagon(inner + STEP_DEPTH, high)
        for i in range(8):
            j = (i + 1) % 8
            riser = [a[i], a[j], b[j], b[i]]
            mid = center(riser)
            tread = [b[i], b[j], c[j], c[i]]
            if i % 2 == 0:
                # 角の面
                m.face(riser, colors[k], (-mid[0], 0, -mid[2]))
                m.face(tread, colors[k], (0, 1, 0))
                continue
            # 辺の中央は通路(明るい色)
            cuts = [0.0, 0.43, 0.57, 1.0]
            for s, (t0, t1) in enumerate(zip(cuts, cuts[1:])):
                color = S_LIGHT if s == 1 else colors[k]
                for quad, out in ((riser, (-mid[0], 0, -mid[2])), (tread, (0, 1, 0))):
                    p, q, r, t = quad
                    m.face([lerp(p, q, t0), lerp(p, q, t1), lerp(t, r, t1), lerp(t, r, t0)], color, out)


def lerp(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def stage_structures(m):
    top = FLOOR_Y + STEP_HEIGHT * STEPS
    at = STAND_HALF + STEP_DEPTH * STEPS + 120
    # 鉄骨トラス(四辺)と灯体
    for axis in ('x', 'z'):
        for s in (-1, 1):
            def bar(u0, u1, y0, y1, depth=30, material=S_FRAME):
                if axis == 'x':
                    m.box((u0, u1), (y0, y1), (s * at - depth, s * at + depth), material)
                else:
                    m.box((s * at - depth, s * at + depth), (y0, y1), (u0, u1), material)

            columns = [-2700 + 900 * i for i in range(7)]
            for u in columns:
                bar(u - 35, u + 35, FLOOR_Y, top + 500)
            bar(-2800, 2800, top + 500, top + 540, 45)
            bar(-2800, 2800, top + 720, top + 760, 45)
            for u0, u1 in zip(columns, columns[1:]):
                # 斜材
                pts = [(u0, top + 540), (u0 + 50, top + 540), (u1, top + 720), (u1 - 50, top + 720)]
                if axis == 'x':
                    m.prism('z', pts, s * at - 20, s * at + 20, S_FRAME)
                else:
                    m.prism('x', [(y, u) for u, y in pts], s * at - 20, s * at + 20, S_FRAME)
                bar(u1 - 25, u1 + 25, top + 540, top + 720, 20)
            for u in (-1350, 1350):
                bar(u - 160, u + 160, top + 760, top + 950, 90)
                bar(u - 130, u + 130, top + 785, top + 925, 100, S_LAMP)
    # 四隅の照明塔
    for sx in (-1, 1):
        for sz in (-1, 1):
            x, z = sx * (at - 250), sz * (at - 250)
            m.box((x - 170, x + 170), (FLOOR_Y, FLOOR_Y + 1500), (z - 170, z + 170), S_FRAME)
            m.box((x - 240, x + 240), (FLOOR_Y + 1500, FLOOR_Y + 1800), (z - 240, z + 240), S_WALL2)
            # 灯面は闘技場の中心向き
            m.box(sorted((x - sx * 260, x - sx * 225)), (FLOOR_Y + 1550, FLOOR_Y + 1750), (z - 180, z + 180), S_LAMP)
            m.box((x - 180, x + 180), (FLOOR_Y + 1550, FLOOR_Y + 1750), sorted((z - sz * 260, z - sz * 225)), S_LAMP)


def stage():
    m = Mesh()
    stage_floor(m)
    stage_walls(m)
    stage_stands(m)
    stage_structures(m)
    return m


# ---------------------------------------------------------------- 出力
def num(v):
    s = '%.4f' % v
    return '0.0000' if s == '-0.0000' else s


def to_x(mesh):
    materials = []
    for _, _, material in mesh.faces:
        if material not in materials:
            materials.append(material)

    vertices, faces = [], []
    for pts, _, _ in mesh.faces:
        start = len(vertices)
        vertices += pts
        faces.append(list(range(start, start + len(pts))))

    def block(rows):
        return ',\n'.join(rows) + ';'

    def vec(v):
        return ''.join(num(c) + ';' for c in v)

    def index_rows(rows):
        return block('%d;%s;' % (len(f), ','.join(map(str, f))) for f in rows)

    out = ['xof 0302txt 0064', '', 'Mesh {', ' %d;' % len(vertices), block(vec(v) for v in vertices),
           ' %d;' % len(faces), index_rows(faces),
           ' MeshMaterialList {', ' %d;' % len(materials), ' %d;' % len(faces),
           block(str(materials.index(f[2])) for f in mesh.faces)]
    for r, g, b, glow in materials:
        out += [' Material {', '  %s;%s;%s;1.0000;;' % (num(r), num(g), num(b)), '  0.0000;',
                '  0.0000;0.0000;0.0000;;', '  %s;%s;%s;;' % tuple(map(num, glow)), ' }']
    normal_faces = [[i] * len(f) for i, f in enumerate(faces)]
    out += [' }', ' MeshNormals {', ' %d;' % len(mesh.faces), block(vec(f[1]) for f in mesh.faces),
            ' %d;' % len(faces), index_rows(normal_faces), ' }', '}', '']
    return '\n'.join(out), len(vertices), len(materials)


# ---------------------------------------------------------------- 検査
# 置き換える前のプレイヤーのパーツの (min, max)。各軸で全長の ±20% 以内に収める
PLAYER_ORIGINAL = {
    'Player/body': ((-21.0, 21.0), (36.8, 108.2), (-16.7, 26.6)),
    'Player/head': ((-10.0, 10.0), (-3.9, 11.3), (-24.7, 0.2)),
    'Player/armL': ((0.1, 9.8), (-30.5, 11.7), (-4.7, 4.8)),
    'Player/handL': ((-6.6, 7.3), (-35.2, 0.0), (-5.1, 5.3)),
    'Player/handR': ((-6.7, 7.0), (-37.4, 0.1), (-96.8, 16.1)),
}


def check(name, mesh, n_vertex, n_material):
    (x0, x1), (y0, y1), (z0, z1) = bounds = mesh.bounds()
    assert n_material <= 32 and n_vertex <= 65535, name
    if name == 'Enemy/body':
        assert abs(y0) <= 2 and abs(y1 - 306) <= 30.6, (name, bounds)
        assert -202 <= z0 and z1 <= 202 and -200 <= x0 and x1 <= 200, (name, bounds)
        assert any(f[2] == E_EYE and f[1][2] < -0.9 for f in mesh.faces), name
    elif name.startswith('Enemy/arm'):
        assert abs(y1 - 300) <= 30, (name, bounds)
        head = Mesh()
        head.faces = [f for f in mesh.faces if f[2] == E_RED]
        hx, hy, hz = head.bounds()
        assert hx[0] < 0 < hx[1] and hy[0] < 280 < hy[1] and hz[0] < 0 < hz[1], (name, 'head')
        assert x0 < 0 < x1 and y0 < 0 and z0 < 0 < z1, (name, 'joint')
    elif name == 'Player/wheel':
        for lo, hi in (bounds[1], bounds[2]):
            assert abs(lo + 30) <= 1 and abs(hi - 30) <= 1, (name, bounds)
        assert abs(x0 + x1) < 0.01, (name, bounds)
    if name == 'Player/handR':
        assert abs(z0 + 100) <= 5, (name, bounds)
        blade = Mesh()
        blade.faces = [f for f in mesh.faces if f[2] == P_BLADE]
        assert blade.bounds()[1][0] < -20 < blade.bounds()[1][1], (name, 'blade')
    if name in PLAYER_ORIGINAL:
        for axis, ((lo, hi), (old_lo, old_hi)) in enumerate(zip(bounds, PLAYER_ORIGINAL[name])):
            tol = 0.2 * (old_hi - old_lo)
            assert abs(lo - old_lo) <= tol and abs(hi - old_hi) <= tol, (name, 'xyz'[axis], bounds)
    if name == 'Player/head':
        assert all(p[2] < -12 for f in mesh.faces if f[2] == P_GLOW for p in f[0]), name
    if name == 'Stage':
        check_stage(mesh)


def check_stage(mesh):
    for pts, normal, _ in mesh.faces:
        assert min(p[1] for p in pts) >= FLOOR_Y - 0.01, 'below floor'
        if max(p[1] for p in pts) <= FLOOR_Y + 0.01:
            # 観客席より外の柱の底面を除き、床は上向き
            assert normal[1] > 0.99 or all(max(abs(p[0]), abs(p[2])) >= 2350 for p in pts), 'floor faces up'
            continue
        # 辺の中点も見て、床より上の物が空き範囲を横切らないことを確かめる
        samples = pts + [center([a, b]) for a, b in zip(pts, pts[1:] + pts[:1])] + [center(pts)]
        dist = [max(abs(p[0]), abs(p[2])) for p in samples]
        if min(dist) < 2350 - 0.01:
            assert all(1830 <= d <= 1900 for d in dist), ('keep out', pts)
            assert max(p[1] for p in pts) <= FLOOR_Y + 150, ('wall height', pts)
            c = center(pts)
            assert dot(normal, (-c[0], 0, -c[2])) > 0, ('wall faces inward', pts)
    floor_min, floor_max = mesh.bounds()[0]
    assert floor_min <= -(STAND_HALF + STEP_DEPTH * STEPS) and floor_max >= STAND_HALF + STEP_DEPTH * STEPS


PARTS = (
    ('Enemy/body', enemy_body),
    ('Enemy/armR', lambda: enemy_arm(-1)),
    ('Enemy/armL', lambda: enemy_arm(1)),
    ('Player/wheel', player_wheel),
    ('Player/body', player_body),
    ('Player/head', player_head),
    ('Player/armR', player_arm_r),
    ('Player/handR', player_hand_r),
    ('Player/armL', player_arm_l),
    ('Player/handL', player_hand_l),
    ('Stage', stage),
)


def main():
    outputs = []
    for name, build in PARTS:
        mesh = build()
        text, n_vertex, n_material = to_x(mesh)
        bounds = ' '.join('%s %.1f..%.1f' % (a, lo, hi) for a, (lo, hi) in zip('xyz', mesh.bounds()))
        print('%-13s %s  vertices %d  materials %d' % (name, bounds, n_vertex, n_material))
        check(name, mesh, n_vertex, n_material)
        outputs.append((name, text))
    # 全部の検査に通ってから書き出す
    for name, text in outputs:
        with open(os.path.join(MODEL_DIR, name + '.x'), 'w', encoding='ascii', newline='\n') as f:
            f.write(text)


if __name__ == '__main__':
    main()
