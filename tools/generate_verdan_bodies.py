#!/usr/bin/env python3
"""Generate the Verdans' own PSX bodies (assets/verda/characters/verdan/*.glb).

Each body starts from a body in the PSX character pack and keeps that body's rig exactly: its
33-joint Mixamo skeleton, its inverse bind matrices and its own animation clip are copied over
untouched, so it moves as the pack's bodies move and nothing is retargeted. What is new is
everything you see:

  * the shape - a belly, a heavier seat, a bust, or a slighter build, pushed out from the
    trunk only (never from the limbs, so knees and elbows still bend where the joints are);
  * the clothes - garments built here as low-poly pieces and bound whole to one bone each:
    flat caps, knitted caps and straw hats, headscarves, beards and moustaches, spectacles,
    aprons, skirts and the long skirts of coats;
  * the paint - a 1024 x 512 atlas: on the left the base body's atlas, recoloured part by
    part (shirt, sleeves, trousers, shoes, hair, skin each found from the bones that carry
    the triangles), on the right a swatch for every garment, painted with its weave (tweed,
    knit, straw, linen, wool, felt).

    python3 tools/generate_verdan_bodies.py           # write the bodies, textures, manifest rows
    python3 tools/generate_verdan_bodies.py --check   # fail if anything committed is stale

The rows in assets/verda/characters/character_manifest.tsv whose source is `verdan_bodies` and
their entries in runtime/production_index.json are written by this tool.
"""
import colorsys
import hashlib
import io
import json
import math
import random
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets/verda/characters"
OUT = PACK / "verdan"
MANIFEST = PACK / "character_manifest.tsv"
INDEX = PACK / "runtime/production_index.json"
SOURCE = "verdan_bodies"
HEADER = ["id", "name", "category", "role", "model", "texture", "source"]

# ------------------------------------------------------------------ the bodies
# shape: belly, seat (hips and backside), bust, slim (a slighter trunk), all 0..1.
# paint: colours for the parts of the base atlas (None keeps the base's own).
# wear: the garments, each (kind, colour, weave).
BODIES = [
    {"id": "verdan_01", "name": "Verdan_01", "base": "Character_07",
     "note": "the baker: stout, flour on his apron, a tweed flat cap, a grey moustache",
     "shape": {"belly": .9, "seat": .3},
     "paint": {"shirt": (232, 226, 210), "sleeves": (232, 226, 210), "trousers": (74, 66, 58), "shoes": (52, 40, 32), "hair": (128, 122, 114)},
     "wear": [("flat_cap", (92, 84, 70), "tweed"), ("moustache", (118, 108, 98), "hair"), ("apron", (240, 236, 226), "linen")]},
    {"id": "verdan_02", "name": "Verdan_02", "base": "Character_04",
     "note": "the fisherman: a full beard, a knitted cap, an oilskin coat's long skirts",
     "shape": {"belly": .35},
     "paint": {"shirt": (198, 156, 36), "sleeves": (198, 156, 36), "trousers": (52, 60, 74), "shoes": (40, 36, 34), "hair": (92, 62, 40)},
     "wear": [("knit_cap", (40, 64, 110), "knit"), ("beard", (92, 62, 40), "hair"), ("coat_skirt", (198, 156, 36), "oilskin")],
     "cloth": ("shirt", "sleeves")},   # (a leather jacket is as brown as skin: all of it is cloth)
    {"id": "verdan_03", "name": "Verdan_03", "base": "Character_05",
     "note": "the farmer: lean, a straw hat, a waistcoat over his shirt, a short beard",
     "shape": {"slim": .5},
     "paint": {"shirt": (96, 70, 48), "sleeves": (214, 206, 186), "trousers": (70, 84, 60), "shoes": (66, 48, 34), "hair": (120, 92, 60)},
     "wear": [("straw_hat", (214, 186, 120), "straw"), ("beard_short", (120, 92, 60), "hair")]},
    {"id": "verdan_04", "name": "Verdan_04", "base": "Character_03",
     "note": "the schoolmaster: spectacles, a grey moustache, a tweed jacket, a long coat",
     "shape": {"belly": .4},
     "paint": {"shirt": (110, 96, 76), "sleeves": (110, 96, 76), "trousers": (78, 76, 72), "shoes": (36, 30, 28), "hair": (196, 194, 188)},
     "wear": [("spectacles", (40, 36, 34), "metal"), ("moustache", (196, 194, 188), "hair"), ("coat_skirt", (60, 58, 66), "wool")]},
    {"id": "verdan_female_01", "name": "Verdan_Female_01", "base": "Character_Female_06",
     "note": "the grandmother: a flowered headscarf, a long dark skirt, a cardigan, stout",
     "shape": {"belly": .55, "seat": .7},
     "paint": {"shirt": (118, 40, 46), "sleeves": (118, 40, 46), "trousers": (46, 42, 48), "shoes": (34, 30, 30), "hair": (176, 174, 170)},
     "wear": [("headscarf", (176, 52, 48), "flowers"), ("skirt_long", (46, 42, 48), "wool")]},
    {"id": "verdan_female_02", "name": "Verdan_Female_02", "base": "Character_Female_11",
     "note": "the market woman: an apron over a long skirt, a knotted kerchief",
     "shape": {"seat": .5, "bust": .3},
     "paint": {"shirt": (226, 220, 200), "sleeves": (226, 220, 200), "trousers": (70, 96, 60), "shoes": (60, 44, 32), "hair": (96, 60, 36)},
     "wear": [("kerchief", (40, 90, 150), "linen"), ("skirt_long", (70, 96, 60), "wool"), ("apron", (230, 210, 120), "linen")]},
    {"id": "verdan_female_03", "name": "Verdan_Female_03", "base": "Character_Female_07",
     "note": "the postmistress: a felt hat, a calf-length skirt, a fitted jacket",
     "shape": {"slim": .3},
     "paint": {"shirt": (54, 70, 104), "sleeves": (54, 70, 104), "trousers": (62, 58, 66), "shoes": (30, 26, 26), "hair": (150, 96, 50)},
     "wear": [("felt_hat", (54, 70, 104), "felt"), ("skirt", (62, 58, 66), "wool")]},
]

# The parts of an atlas, by the bones that carry its triangles.
PARTS = {
    "hair": ("Head", "HeadTop_End"), "neck": ("Neck",),
    "shirt": ("Spine", "Spine1", "Spine2", "LeftShoulder", "RightShoulder"),
    "sleeves": ("LeftArm", "RightArm", "LeftForeArm", "RightForeArm"),
    "hands": ("LeftHand", "RightHand"),
    "trousers": ("Hips", "LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg"),
    "shoes": ("LeftFoot", "RightFoot", "LeftToeBase", "RightToeBase", "LeftToe_End", "RightToe_End"),
}


TRUNK = ("Hips", "Spine", "Spine1")


# ------------------------------------------------------------------ glb in and out
class Glb:
    def __init__(self, path):
        data = path.read_bytes()
        length = struct.unpack("<I", data[12:16])[0]
        self.json = json.loads(data[20:20 + length])
        start = 20 + length
        self.bin = data[start + 8:start + 8 + struct.unpack("<I", data[start:start + 4])[0]]

    def accessor(self, index):
        a = self.json["accessors"][index]
        view = self.json["bufferViews"][a["bufferView"]]
        width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
        kind = {5126: np.float32, 5123: np.uint16, 5121: np.uint8, 5125: np.uint32}[a["componentType"]]
        offset = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        values = np.frombuffer(self.bin, kind, a["count"] * width, offset)
        return values.reshape(a["count"], width) if width > 1 else values

    def node_names(self):
        return [n.get("name", "") for n in self.json["nodes"]]

    def write(self, replace, image):
        """The same document with the mesh's attributes and indices and the image replaced
        (replace: accessor index -> numpy array), its binary chunk rebuilt view by view."""
        doc = json.loads(json.dumps(self.json))
        views_for = {doc["accessors"][i]["bufferView"]: i for i in replace}
        image_view = doc["images"][0]["bufferView"]
        out = bytearray()
        for v, view in enumerate(doc["bufferViews"]):
            if v in views_for:
                i = views_for[v]
                array = replace[i]
                blob = array.tobytes()
                a = doc["accessors"][i]
                a["count"] = len(array)
                a.pop("byteOffset", None)
                if a["type"] == "VEC3" and a["componentType"] == 5126 and "min" in a:
                    a["min"] = [float(x) for x in array.min(0)]
                    a["max"] = [float(x) for x in array.max(0)]
            elif v == image_view:
                blob = image
            else:
                blob = self.bin[view.get("byteOffset", 0):view.get("byteOffset", 0) + view["byteLength"]]
            out += b"\x00" * ((-len(out)) % 4)
            view["byteOffset"] = len(out)
            view["byteLength"] = len(blob)
            out += blob
        out += b"\x00" * ((-len(out)) % 4)
        doc["buffers"] = [{"byteLength": len(out)}]
        doc["asset"]["generator"] = "OUTLAND generate_verdan_bodies.py"
        text = json.dumps(doc, separators=(",", ":")).encode()
        text += b" " * ((-len(text)) % 4)
        return (struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(out))
                + struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(out), b"BIN\x00") + bytes(out))


def local_matrix(node):
    if "matrix" in node:
        return np.array(node["matrix"], float).reshape(4, 4).T
    x, y, z, w = node.get("rotation", [0, 0, 0, 1])
    m = np.eye(4)
    m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                          [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                          [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(node.get("scale", [1, 1, 1]))
    m[:3, 3] = node.get("translation", [0, 0, 0])
    return m


class Body:
    """The base body in its bind pose: positions (y up, facing +x, its left at -z), the joint
    positions, and which joint carries each vertex most."""
    def __init__(self, glb):
        self.glb = glb
        doc = glb.json
        nodes = doc["nodes"]
        parent = {c: i for i, n in enumerate(nodes) for c in n.get("children", [])}
        def world(i):
            m = local_matrix(nodes[i])
            while i in parent:
                i = parent[i]
                m = local_matrix(nodes[i]) @ m
            return m
        skin = doc["skins"][0]
        ibm = glb.accessor(skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)
        binds = [world(j) @ ibm[k] for k, j in enumerate(skin["joints"])]
        # The pack's bodies are bound with the mesh in the skeleton's space: every joint's
        # world matrix times its inverse bind is the same, the identity. Anything else would
        # need the garments carried through it; refuse rather than guess.
        for b in binds:
            assert np.abs(b - np.eye(4)).max() < 1e-3, "bind shape is not the identity"
        self.joint_names = [nodes[j]["name"].split(":")[-1] for j in skin["joints"]]
        self.joint_at = {name: world(j)[:3, 3] for name, j in zip(self.joint_names, skin["joints"])}
        mesh = doc["meshes"][0]
        assert len(mesh["primitives"]) == 1, "one primitive per body"
        self.prim = mesh["primitives"][0]
        a = self.prim["attributes"]
        self.P = glb.accessor(a["POSITION"]).astype(np.float64)
        self.N = glb.accessor(a["NORMAL"]).astype(np.float64)
        self.UV = glb.accessor(a["TEXCOORD_0"]).astype(np.float64)
        self.J = glb.accessor(a["JOINTS_0"]).copy()
        self.W = glb.accessor(a["WEIGHTS_0"]).astype(np.float64)
        self.I = glb.accessor(self.prim["indices"]).astype(np.int64)
        self.main = np.array([self.joint_names[self.J[v, np.argmax(self.W[v])]] for v in range(len(self.P))])
        self.texture = Image.open(io.BytesIO(self.image_bytes())).convert("RGBA")

    def image_bytes(self):
        doc = self.glb.json
        view = doc["bufferViews"][doc["images"][0]["bufferView"]]
        return self.glb.bin[view.get("byteOffset", 0):view.get("byteOffset", 0) + view["byteLength"]]

    def joint(self, name):
        return self.joint_names.index(name)

    def extent(self, names):
        sel = np.isin(self.main, names)
        return self.P[sel].min(0), self.P[sel].max(0)


# ------------------------------------------------------------------ the shape
def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def reshape(body, shape):
    P = body.P.copy()
    trunk = np.isin(body.main, ("Hips", "Spine", "Spine1", "Spine2", "LeftUpLeg", "RightUpLeg"))
    hips, chest = body.joint_at["Hips"], body.joint_at["Spine2"]
    up_leg = body.joint_at["LeftUpLeg"][1]
    x0 = (hips[0] + chest[0]) / 2
    y = P[:, 1]
    span = chest[1] - hips[1]
    # (how far up the trunk: 0 at the hips, 1 at the chest)
    t = (y - hips[1]) / span
    # Weighted by how much of the vertex the trunk carries: a thigh vertex half on the hips
    # moves half as far, so nothing tears where the trunk meets a limb.
    trunk_weight = np.zeros(len(P))
    for k in range(4):
        trunk_weight += body.W[:, k] * np.isin(np.array(body.joint_names)[body.J[:, k]], ("Hips", "Spine", "Spine1", "Spine2"))
    side = np.abs(P[:, 2]) / max(1e-6, np.abs(P[trunk, 2]).max())
    front = P[:, 0] > x0
    if shape.get("belly"):
        bump = np.exp(-((t - .35) / .42) ** 2) * shape["belly"] * trunk_weight
        P[:, 0] += np.where(front, bump * .55 * (1 - .6 * side), bump * .06)
        P[:, 2] *= 1 + bump * .25
    if shape.get("seat"):
        bump = np.exp(-((y - up_leg) / (span * .45)) ** 2) * shape["seat"] * np.maximum(trunk_weight, .6 * np.isin(body.main, ("LeftUpLeg", "RightUpLeg")))
        P[:, 2] *= 1 + bump * .16
        P[:, 0] -= np.where(front, 0, bump * .12)
    if shape.get("bust"):
        bump = np.exp(-((t - .85) / .2) ** 2) * shape["bust"] * trunk_weight
        P[:, 0] += np.where(front, bump * .12 * (1 - .5 * side), 0)
    if shape.get("slim"):
        k = shape["slim"] * trunk_weight * smooth(t + .3)
        P[:, 2] = P[:, 2] * (1 - .12 * k)
        P[:, 0] = x0 + (P[:, 0] - x0) * (1 - .1 * k)
    return P


# ------------------------------------------------------------------ garments
class Garments:
    """Low-poly pieces, each vertex bound whole to one joint, with UVs into one swatch."""
    def __init__(self):
        self.P, self.N, self.UV, self.J, self.I = [], [], [], [], []

    def quad(self, corners, joint, cell):
        """A flat face (corners counter-clockwise seen from outside), its UVs spread over its
        swatch cell; written both ways round so it is never culled from inside."""
        corners = [np.asarray(c, float) for c in corners]
        n = np.cross(corners[1] - corners[0], corners[2] - corners[0])
        if np.linalg.norm(n) < 1e-12:
            n = np.cross(corners[2] - corners[0], corners[3] - corners[0])
        n = n / max(1e-12, np.linalg.norm(n))
        u0, v0, u1, v1 = cell
        uv = [(u0, v1), (u1, v1), (u1, v0), (u0, v0)]
        for flip in (False, True):
            base = len(self.P)
            for c, t in zip(corners, uv):
                self.P.append(c + (-n if flip else n) * .002)
                self.N.append(-n if flip else n)
                self.UV.append(t)
                self.J.append(joint)
            self.I += [base, base + 2, base + 1, base, base + 3, base + 2] if flip else [base, base + 1, base + 2, base, base + 2, base + 3]

    def ring(self, centre, r0, r1, y0, y1, joint, cell, sides=8, squash=(1, 1), cap=False, arc=(0, 2 * math.pi), tilt=0.0):
        """A band round the vertical through `centre` (x forward, z sideways): a cylinder, a cone,
        a dome's course, or an open arc of one. tilt: the top leans this far toward +x."""
        cx, cz = centre
        sx, sz = squash
        a0, a1 = arc
        full = abs(a1 - a0 - 2 * math.pi) < 1e-6
        for k in range(sides):
            p, q = a0 + (a1 - a0) * k / sides, a0 + (a1 - a0) * (k + 1) / sides
            pts = []
            for r, y, a, lean in ((r0, y0, p, 0), (r0, y0, q, 0), (r1, y1, q, tilt), (r1, y1, p, tilt)):
                pts.append((cx + lean + sx * r * math.cos(a), y, cz + sz * r * math.sin(a)))
            # (counter-clockwise from outside: round the ring the other way)
            self.quad([pts[1], pts[0], pts[3], pts[2]], joint, cell)
        if cap and full:
            for k in range(sides):
                p, q = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
                c = (cx + tilt, y1, cz)
                self.quad([c, (cx + tilt + sx * r1 * math.cos(q), y1, cz + sz * r1 * math.sin(q)),
                           (cx + tilt + sx * r1 * math.cos(p), y1, cz + sz * r1 * math.sin(p)), c], joint, cell)

    def box(self, lo, hi, joint, cell):
        (x0, y0, z0), (x1, y1, z1) = lo, hi
        faces = [
            [(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)],   # +x
            [(x0, y0, z1), (x0, y1, z1), (x0, y1, z0), (x0, y0, z0)],   # -x
            [(x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0)],   # +y
            [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)],   # -y
            [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)],   # +z
            [(x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)],   # -z
        ]
        for f in faces:
            self.quad(f, joint, cell)


def head_frame(body):
    """The head as the garments see it: its box (from the vertices the head bone carries)."""
    lo, hi = body.extent(("Head", "HeadTop_End"))
    centre = (lo + hi) / 2
    centre[2] = body.joint_at["Head"][2]   # (a ponytail or a side parting skews the box)
    return lo, hi, centre


def front_x(body, y0, y1, half_width=.12):
    """How far forward the face comes between two heights (near the middle of the face)."""
    sel = np.isin(body.main, ("Head", "HeadTop_End", "Neck")) & (body.P[:, 1] >= y0) & (body.P[:, 1] <= y1) & (np.abs(body.P[:, 2]) < half_width)
    return body.P[sel, 0].max() if sel.any() else head_frame(body)[1][0]


def dress(body, wear, cells, shaped):
    g = Garments()
    head = body.joint("Head")
    hips = body.joint("Hips")
    lo, hi, c = head_frame(body)
    rx, rz = (hi[0] - lo[0]) / 2, (hi[2] - lo[2]) / 2
    top = hi[1]
    hlen = hi[1] - lo[1]
    for kind, _, _ in wear:
        cell = cells[kind]
        if kind == "flat_cap":
            g.ring((c[0] - .01, c[2]), 1.08 * rx, 1.1 * rx, top - .2 * hlen, top - .1 * hlen, head, cell, 10, (1, rz / rx))
            g.ring((c[0] - .01, c[2]), 1.1 * rx, .7 * rx, top - .1 * hlen, top + .03 * hlen, head, cell, 10, (1, rz / rx), cap=True, tilt=.05 * rx)
            y = top - .19 * hlen
            g.quad([(c[0] + .6 * rx, y, c[2] + .85 * rz), (c[0] + .6 * rx, y, c[2] - .85 * rz),
                    (c[0] + 1.55 * rx, y - .05 * hlen, c[2] - .7 * rz), (c[0] + 1.55 * rx, y - .05 * hlen, c[2] + .7 * rz)], head, cell)
        elif kind == "knit_cap":
            g.ring((c[0] - .03, c[2]), 1.07 * rx, 1.07 * rx, top - .32 * hlen, top - .18 * hlen, head, cell, 10, (1, rz / rx))
            g.ring((c[0] - .03, c[2]), 1.07 * rx, .9 * rx, top - .18 * hlen, top - .02 * hlen, head, cell, 10, (1, rz / rx))
            g.ring((c[0] - .03, c[2]), .9 * rx, .3 * rx, top - .02 * hlen, top + .1 * hlen, head, cell, 10, (1, rz / rx), cap=True)
        elif kind == "straw_hat":
            y = top - .2 * hlen
            g.ring((c[0], c[2]), 2.1 * rx, 1.05 * rx, y - .04 * hlen, y, head, cell, 12, (1, 1.15 * rz / rx))
            g.ring((c[0], c[2]), 1.05 * rx, .9 * rx, y, top + .12 * hlen, head, cell, 12, (1, rz / rx), cap=True)
        elif kind == "felt_hat":
            y = top - .22 * hlen
            g.ring((c[0], c[2]), 1.45 * rx, 1.04 * rx, y - .03 * hlen, y, head, cell, 12, (1, rz / rx))
            g.ring((c[0], c[2]), 1.04 * rx, .85 * rx, y, top + .08 * hlen, head, cell, 12, (1, rz / rx), cap=True)
        elif kind in ("headscarf", "kerchief"):
            # Over the crown and down the back and sides, open at the face, tied under the chin
            # (the headscarf) or at the nape (the kerchief).
            face = (-.55 * math.pi, .55 * math.pi)   # (the arc left open: round the front, +x)
            back = (face[1], 2 * math.pi + face[0])
            low = lo[1] + (.12 if kind == "headscarf" else .45) * hlen
            g.ring((c[0] - .02, c[2]), 1.1 * rx, 1.12 * rx, low, top - .3 * hlen, head, cell, 8, (1, 1.04 * rz / rx), arc=back)
            g.ring((c[0] - .02, c[2]), 1.12 * rx, .95 * rx, top - .3 * hlen, top - .06 * hlen, head, cell, 10, (1, 1.04 * rz / rx))
            g.ring((c[0] - .02, c[2]), .95 * rx, .1 * rx, top - .06 * hlen, top + .07 * hlen, head, cell, 10, (1, 1.04 * rz / rx), cap=True)
            if kind == "headscarf":
                y = lo[1] + .1 * hlen
                g.box((c[0] + .3 * rx, y - .1 * hlen, c[2] - .18 * rz), (c[0] + .75 * rx, y + .02 * hlen, c[2] + .18 * rz), head, cell)
                g.quad([(c[0] - 1.1 * rx, low, c[2] - .5 * rz), (c[0] - 1.1 * rx, low, c[2] + .5 * rz),
                        (c[0] - 1.0 * rx, low - .35 * hlen, c[2]), (c[0] - 1.0 * rx, low - .35 * hlen, c[2])], head, cell)
            else:
                g.box((c[0] - 1.25 * rx, low - .05 * hlen, c[2] - .2 * rz), (c[0] - 1.0 * rx, low + .1 * hlen, c[2] + .2 * rz), head, cell)
        elif kind in ("beard", "beard_short"):
            # Along the jaw from ear to ear and down over the chin (a full beard hangs lower).
            chin = front_x(body, lo[1], lo[1] + .2 * hlen)
            drop = (.22 if kind == "beard" else .06) * hlen
            y1 = lo[1] + .2 * hlen
            g.box((chin - .32, lo[1] - drop, c[2] - .5 * rz), (chin + .035, y1, c[2] + .5 * rz), head, cell)
            for sgn in (-1, 1):
                z0, z1 = sorted((c[2] + sgn * .45 * rz, c[2] + sgn * .9 * rz))
                g.box((c[0] + .25 * rx, lo[1] + .02 * hlen, z0), (chin - .06, lo[1] + .38 * hlen, z1), head, cell)
            if kind == "beard":
                g.box((chin - .2, lo[1] - drop - .08 * hlen, c[2] - .3 * rz), (chin + .02, lo[1] - drop + .01, c[2] + .3 * rz), head, cell)
        elif kind == "moustache":
            y = lo[1] + .22 * hlen
            fx = front_x(body, lo[1] + .15 * hlen, lo[1] + .3 * hlen)
            g.box((fx - .06, y, c[2] - .34 * rz), (fx + .035, y + .075 * hlen, c[2] + .34 * rz), head, cell)
            for sgn in (-1, 1):   # (its ends drooping)
                z0, z1 = sorted((c[2] + sgn * .24 * rz, c[2] + sgn * .42 * rz))
                g.box((fx - .08, y - .07 * hlen, z0), (fx + .02, y + .02 * hlen, z1), head, cell)
        elif kind == "spectacles":
            y = lo[1] + .47 * hlen
            fx = front_x(body, lo[1] + .45 * hlen, lo[1] + .6 * hlen, .25) + .015
            for s in (-1, 1):
                zc = c[2] + s * .33 * rz
                for (a0, a1, b0, b1) in ((-.17, .17, .07, .095), (-.17, .17, -.095, -.07), (-.17, -.14, -.07, .07), (.14, .17, -.07, .07)):
                    g.box((fx, y + b0 * hlen, zc + a0 * rz), (fx + .03 * rx, y + b1 * hlen, zc + a1 * rz), head, cell)
                g.box((fx - .9 * rx, y + .06 * hlen, zc + s * .5 * rz - .015 * rz), (fx, y + .085 * hlen, zc + s * .5 * rz + .015 * rz), head, cell)
            g.box((fx, y + .03 * hlen, c[2] - .16 * rz), (fx + .03 * rx, y + .055 * hlen, c[2] + .16 * rz), head, cell)
    # Below the waist: aprons, skirts, a coat's skirts (all on the hips).
    # (measured on the reshaped body, so a skirt's band goes round a belly, not through it)
    hip = body.joint_at["Hips"]
    knee = body.joint_at["LeftLeg"][1]
    waist = hip[1] + .25 * (body.joint_at["Spine1"][1] - hip[1])
    sel = np.isin(body.main, ("Hips", "Spine", "LeftUpLeg", "RightUpLeg")) & (np.abs(shaped[:, 1] - waist) < .3)
    tlo, thi = shaped[sel].min(0), shaped[sel].max(0)
    sel = np.isin(body.main, ("LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg"))
    llo, lhi = shaped[sel].min(0), shaped[sel].max(0)
    hx = (thi[0] - tlo[0]) / 2
    hz = max(abs(llo[2]), abs(lhi[2]))
    for kind, _, _ in wear:
        cell = cells[kind]
        if kind in ("skirt", "skirt_long", "coat_skirt"):
            bottom = {"skirt": knee - .15 * (knee - body.joint_at["LeftFoot"][1]),
                      "skirt_long": body.joint_at["LeftFoot"][1] + .25 * (knee - body.joint_at["LeftFoot"][1]),
                      "coat_skirt": knee - .3 * (knee - body.joint_at["LeftFoot"][1])}[kind]
            cx = (tlo[0] + thi[0]) / 2
            flare = 1.5 if kind != "coat_skirt" else 1.35
            arc = (0, 2 * math.pi) if kind != "coat_skirt" else (.18 * math.pi, 1.82 * math.pi)   # (a coat hangs open in front)
            if kind != "coat_skirt":
                g.ring((cx, 0), 1.05 * hx, 1.0 * hx, waist + .04, waist + .2, hips, cell, 12, (1, 1.02 * hz / hx), arc=arc)
            g.ring((cx, 0), 1.12 * hx, 1.05 * hx, waist - .06, waist + .04, hips, cell, 12, (1, 1.05 * hz / hx), arc=arc)
            g.ring((cx, 0), flare * hx, 1.12 * hx, bottom, waist - .06, hips, cell, 12, (1, 1.12 * hz / hx), arc=arc)
        elif kind == "apron":
            fx = thi[0] + .06
            g.quad([(fx + .12, knee - .1, .95 * hz), (fx + .12, knee - .1, -.95 * hz),
                    (fx, waist + .05, -.85 * hz), (fx, waist + .05, .85 * hz)], hips, cell)
            g.box((tlo[0] - .02, waist, -1.12 * hz), (fx + .02, waist + .07, 1.12 * hz), hips, cell)
    return g


# Each garment goes with the part of the body it is bound to: a vertex of a hat takes the skin
# weights of the nearest vertex of the head, a vertex of an apron or a skirt those of the nearest
# vertex of the trunk (below the chest). Weights copied from the body move exactly as the body
# around them does, whatever the game's skeleton makes of each bone on its own.
FAMILIES = {
    "Head": ("Head", "HeadTop_End"),
    "Hips": ("Hips", "Spine", "LeftUpLeg", "RightUpLeg"),
}


def skin_like(body, shaped, points, bones):
    J = np.zeros((len(points), 4), np.uint8)
    W = np.zeros((len(points), 4), np.float64)
    for bone, family in FAMILIES.items():
        mine = np.array([body.joint_names[b] == bone for b in bones])
        if not mine.any():
            continue
        pool = np.isin(body.main, family)
        if bone == "Hips":   # (the trunk below the chest: not the arms hanging beside it)
            pool &= shaped[:, 1] < body.joint_at["Spine1"][1]
        candidates = np.nonzero(pool)[0]
        d = ((points[mine][:, None, :] - shaped[candidates][None, :, :]) ** 2).sum(-1)
        nearest = candidates[np.argmin(d, axis=1)]
        J[mine] = body.J[nearest]
        W[mine] = body.W[nearest]
    assert (W.sum(1) > .99).all(), "a garment vertex bound to no family"
    return J, W


# ------------------------------------------------------------------ paint
def is_skin(r, g, b):
    if not (r > g > b) or r < 70:
        return False
    h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
    return h < 50 / 360 and .15 < s < .75


def part_masks(body, size):
    """Which pixels of the base atlas belong to which part (by the triangles' bones)."""
    masks = {}
    w, h = size
    hips = body.joint_at["Hips"][1]
    belt = hips + .06 * (body.joint_at["Spine1"][1] - hips)
    for part, joints in PARTS.items():
        if part in ("shirt", "trousers"):
            joints = joints + tuple(j for j in TRUNK if j not in joints)
        m = Image.new("L", size, 0)
        d = ImageDraw.Draw(m)
        lo, hi, c = head_frame(body)
        hlen = hi[1] - lo[1]
        for tri in body.I.reshape(-1, 3):
            owners = [body.main[v] for v in tri]
            if min(owners, key=lambda o: (-owners.count(o), o)) not in joints:
                continue
            # Hair is the crown and the back and sides of the head, never the face.
            if part == "hair" and not all(body.P[v, 1] > lo[1] + .66 * hlen or body.P[v, 0] < c[0] + .08 for v in tri):
                continue
            d.polygon([(body.UV[v, 0] * w, body.UV[v, 1] * h) for v in tri], fill=255)
        masks[part] = np.array(m) > 0
    # The trunk splits at the belt, pixel by pixel (by the height each pixel is painted at):
    # the shirt above it, the trousers below, whichever bone carries the triangle.
    height = height_map(body, size)
    trunk = masks["shirt"] | masks["trousers"]
    legs = np.zeros(trunk.shape, bool)
    m = Image.new("L", size, 0)
    d = ImageDraw.Draw(m)
    for tri in body.I.reshape(-1, 3):
        if all(body.main[v] in ("LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg") for v in tri):
            d.polygon([(body.UV[v, 0] * w, body.UV[v, 1] * h) for v in tri], fill=255)
    legs = np.array(m) > 0
    masks["shirt"] = trunk & (height > belt) & ~legs
    masks["trousers"] = (trunk & (height <= belt)) | (masks["trousers"] & legs)
    return masks


def height_map(body, size):
    """For each pixel of the atlas, the bind-pose height of the surface painted there."""
    w, h = size
    out = np.full((h, w), -1e9)
    for tri in body.I.reshape(-1, 3):
        (x0, y0), (x1, y1), (x2, y2) = [(body.UV[v, 0] * w, body.UV[v, 1] * h) for v in tri]
        ys = body.P[tri, 1]
        lo_x, hi_x = int(max(0, min(x0, x1, x2))), int(min(w - 1, max(x0, x1, x2)) + 1)
        lo_y, hi_y = int(max(0, min(y0, y1, y2))), int(min(h - 1, max(y0, y1, y2)) + 1)
        if hi_x <= lo_x or hi_y <= lo_y:
            continue
        gy, gx = np.mgrid[lo_y:hi_y, lo_x:hi_x] + .5
        den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(den) < 1e-9:
            continue
        a = ((y1 - y2) * (gx - x2) + (x2 - x1) * (gy - y2)) / den
        b = ((y2 - y0) * (gx - x2) + (x0 - x2) * (gy - y2)) / den
        c = 1 - a - b
        inside = (a >= -.02) & (b >= -.02) & (c >= -.02)
        region = out[lo_y:hi_y, lo_x:hi_x]
        region[inside] = (a * ys[0] + b * ys[1] + c * ys[2])[inside]
    return out


def repaint(body, paint, cloth=()):
    image = np.array(body.texture).astype(np.float64)
    masks = part_masks(body, body.texture.size)
    rgb = image[..., :3] / 255
    hsv = np.vectorize(colorsys.rgb_to_hsv)(rgb[..., 0], rgb[..., 1], rgb[..., 2])
    hue, sat, val = hsv
    r, g, b = image[..., 0], image[..., 1], image[..., 2]
    # Skin: near this body's own skin colour (sampled from its hands), not merely warm - a
    # brown leather jacket is warm too.
    hands = masks["hands"] & (image[..., 3] > 0)
    ref = np.median(image[hands][:, :3], axis=0) if hands.any() else np.array([200, 150, 120])
    near = np.sqrt(((image[..., :3] - ref) ** 2).sum(-1)) < 60
    skin = near & (r > b) & (hue < 50 / 360)
    for part, colour in paint.items():
        if colour is None:
            continue
        th, ts, tv = colorsys.rgb_to_hsv(*(c / 255 for c in colour))
        mask = masks[part] & (image[..., 3] > 0)
        if part in cloth:
            mask &= np.ones_like(skin)
            light = .3 + .7 * val
        elif part == "hair":
            # Hair: the head's dark, unsaturated pixels (not the face).
            mask &= ~skin & (val < .55)
            light = val / .55
        else:
            mask &= ~skin
            light = .3 + .7 * val   # (black cloth takes the colour too, darker)
        # The colour at the cloth's own light and shade (its folds and seams stay), a little
        # of the cloth's own saturation kept.
        nv = np.clip(tv * (.45 + .75 * light), 0, 1)
        ns = np.clip(ts * .9 + sat * .1, 0, 1)
        out = np.vectorize(colorsys.hsv_to_rgb)(np.full_like(nv, th), ns, nv)
        for k in range(3):
            image[..., k] = np.where(mask, out[k] * 255, image[..., k])
    return Image.fromarray(image.clip(0, 255).astype(np.uint8), "RGBA")


def swatch(kind, colour, weave, seed):
    """A 64 x 64 garment swatch: the colour in its weave."""
    rng = random.Random(seed)
    c = np.zeros((64, 64, 3), float)
    c[:] = colour
    yy, xx = np.mgrid[0:64, 0:64]
    if weave == "tweed":
        c += ((xx + yy) % 4 < 2)[..., None] * 10 - 5
        c += np.array([[rng.randint(-14, 14) for _ in range(64)] for _ in range(64)])[..., None]
    elif weave == "knit":
        c -= ((xx % 6 == 0) | (yy % 4 == 0))[..., None] * 22
        c[yy < 18] *= .85   # (the turned-up band)
    elif weave == "straw":
        c += np.sin(yy * 1.6)[..., None] * 14 + np.sin(xx * .9 + yy * .3)[..., None] * 6
        c[(yy > 40) & (yy < 46)] = (120, 40, 36)   # (the hatband)
    elif weave == "flowers":
        for _ in range(40):
            x, y = rng.randrange(64), rng.randrange(64)
            petal = rng.choice(((250, 220, 90), (250, 250, 240), (60, 120, 200)))
            c[max(0, y - 2):y + 2, max(0, x - 2):x + 2] = petal
            c[y:y + 1, x:x + 1] = (40, 30, 20)
        c[:3] = c[-3:] = (240, 200, 80)
    elif weave == "oilskin":
        c += np.sin(xx * .25 + yy * .05)[..., None] * 12
        c[:, 30:33] *= .7   # (the seam)
    elif weave == "linen":
        c += ((xx % 3 == 0) ^ (yy % 3 == 0))[..., None] * 6
        if colour[0] > 200 and colour[2] > 200:   # a baker's: flour and a stain
            for _ in range(30):
                x, y = rng.randrange(64), rng.randrange(64)
                c[y:y + 3, x:x + 3] = (252, 252, 250)
            c[44:50, 20:30] *= .82
    elif weave == "hair":
        c += np.sin(xx * 2.1 + yy * .4)[..., None] * 10
    elif weave == "felt":
        c[(yy > 44) & (yy < 50)] *= .55   # (the band)
    elif weave == "metal":
        c[:] = colour
    c += np.array([[rng.randint(-4, 4) for _ in range(64)] for _ in range(64)])[..., None]
    return c.clip(0, 255).astype(np.uint8)


# ------------------------------------------------------------------ one body
def build(spec):
    base_path = PACK / "runtime/psx" / f"{spec['base']}.glb"
    glb = Glb(base_path)
    body = Body(glb)
    w, h = body.texture.size
    assert (w, h) == (512, 512), spec["base"]
    atlas = Image.new("RGBA", (1024, 512), (0, 0, 0, 255))
    atlas.paste(repaint(body, spec["paint"], spec.get("cloth", ())), (0, 0))
    cells = {}
    for k, (kind, colour, weave) in enumerate(spec["wear"]):
        col, row = k % 8, k // 8
        x, y = 512 + col * 64, row * 64
        atlas.paste(Image.fromarray(swatch(kind, colour, weave, 500 + k)).convert("RGBA"), (x, y))
        cells[kind] = ((x + 6) / 1024, (y + 6) / 512, (x + 58) / 1024, (y + 58) / 512)
    P = reshape(body, spec.get("shape", {}))
    UV = body.UV.copy()
    UV[:, 0] *= .5
    g = dress(body, spec["wear"], cells, P)
    n = len(P)
    P = np.vstack([P, np.array(g.P)]) if g.P else P
    N = np.vstack([body.N, np.array(g.N)]) if g.N else body.N
    UV = np.vstack([UV, np.array(g.UV)]) if g.UV else UV
    if g.J:
        gJ, gW = skin_like(body, P[:n], np.array(g.P), g.J)
        J = np.vstack([body.J, gJ])
        W = np.vstack([body.W, gW])
    else:
        J, W = body.J, body.W
    I = np.concatenate([body.I, np.array(g.I, np.int64) + n]) if g.I else body.I
    assert len(P) < 65536
    a = body.prim["attributes"]
    buffer = io.BytesIO()
    atlas.save(buffer, "PNG", optimize=True)
    png = buffer.getvalue()
    model = glb.write({a["POSITION"]: P.astype(np.float32), a["NORMAL"]: N.astype(np.float32),
                       a["TEXCOORD_0"]: UV.astype(np.float32), a["JOINTS_0"]: J.astype(np.uint8),
                       a["WEIGHTS_0"]: W.astype(np.float32), body.prim["indices"]: I.astype(np.uint16)}, png)
    return model, png


def manifest_rows():
    rows = []
    for spec in BODIES:
        rows.append([spec["id"], spec["name"], "civilian", "npc", f"assets/verda/characters/verdan/{spec['id']}.glb",
                     f"assets/verda/characters/verdan/textures/{spec['id']}.png", SOURCE])
    return rows


def main():
    check = "--check" in sys.argv
    outputs = {}
    for spec in BODIES:
        model, png = build(spec)
        outputs[OUT / f"{spec['id']}.glb"] = model
        outputs[OUT / "textures" / f"{spec['id']}.png"] = png
    # The manifest: the pack's rows as they are, then ours (replacing any earlier ones).
    lines = MANIFEST.read_text(encoding="utf-8").splitlines()
    kept = [l for l in lines if l.split("\t")[-1] != SOURCE]
    manifest = "\n".join(kept + ["\t".join(r) for r in manifest_rows()]) + "\n"
    outputs[MANIFEST] = manifest.encode()
    index = json.loads(INDEX.read_text())
    digest = lambda data: hashlib.sha256(data).hexdigest()
    for spec in BODIES:
        model = outputs[OUT / f"{spec['id']}.glb"]
        path = f"assets/verda/characters/verdan/{spec['id']}.glb"
        index[spec["id"]] = {"dependencies": {}, "runtime_model": path, "runtime_sha256": digest(model),
                             "source_model": path, "source_sha256": digest(model),
                             "texture_sha256": digest(outputs[OUT / "textures" / f"{spec['id']}.png"])}
    outputs[INDEX] = (json.dumps(index, indent=2, sort_keys=True) + "\n").encode()
    stale = [p for p, data in outputs.items() if not p.exists() or p.read_bytes() != data]
    if check:
        for p in stale:
            print(f"stale: {p.relative_to(ROOT)}", file=sys.stderr)
        return 1 if stale else 0
    for p in stale:
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(outputs[p])
    print(f"wrote {len(BODIES)} Verdan bodies ({len(stale)} files changed)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
