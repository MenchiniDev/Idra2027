"""
Scava l'interno delle palpebre D85 per dare piu' gioco al bulbo.

Parte dalle Palpebre_R_PIP originali (commit 997b2d9, prese con git), trova la posa del centro del bulbo
confrontandole con l'assieme del simulatore 3D (docs/simulatore/meccanica_occhi/parti.*), toglie dalle due
palpebre (superiore e inferiore) una sfera di raggio R attorno al centro del bulbo, limitata a |x| < 38 mm
dal centro (davanti all'occhio: anelli dei perni, tiranti e squadretta non cambiano), e scrive
../pezzi/Palpebre_R_PIP.stl e ../pezzi/Palpebre_L_PIP.stl (speculare).

Uso (dalla radice del repository):
    python mechanical/eyes/eyemech_D85/Palpebre_scavate/scava_palpebre.py [R=45.5]
Poi rifare i piatti:  teste_D85.py costruisci mechanical/eyes/eyemech_D85/Palpebre_scavate --taglia
Dipendenze: pip install trimesh manifold3d
"""
import base64
import io
import json
import subprocess
import sys
from pathlib import Path

import numpy as np
import trimesh

R_NEW = float(sys.argv[1]) if len(sys.argv) > 1 else 45.5   # raggio interno nuovo (bulbo: 42.7)
SLAB = 38.0                                                  # taglio solo entro +-38 mm dal centro, lungo x
ORIG = "997b2d9"                                             # commit con le palpebre originali
ROOT = Path(__file__).resolve().parents[4]
PEZZI = ROOT / "mechanical" / "eyes" / "eyemech_D85" / "pezzi"
SIM = ROOT / "docs" / "simulatore" / "meccanica_occhi"

# assieme del simulatore (vertici quantizzati in uint16, vedi docs/simulatore/tools/pack.py)
J = json.load(open(SIM / "parti.json"))
buf = base64.b64decode(open(SIM / "parti.txt", "rb").read().strip())
lo, sc = np.array(J["lo"]), np.array(J["scale"])
A = {}
for p in J["parts"]:
    q = np.frombuffer(buf, np.uint16, p["vCount"] * 3, p["vOff"]).reshape(-1, 3)
    A[p["name"]] = (q * sc + lo, np.frombuffer(buf, np.uint16, p["iCount"], p["iOff"]).reshape(-1, 3))
E = J["meta"]["E"]                                   # asse palpebre / su-giu' (y, z), passa per il centro bulbo
eye = A["eye_1"][0] if A["eye_1"][0][:, 0].mean() > 0 else A["eye_2"][0]
c0 = np.array([eye[:, 0].mean(), E[0], E[1]])        # centro del bulbo destro

ptr = subprocess.run(["git", "show", f"{ORIG}:mechanical/eyes/eyemech_D85/pezzi/Palpebre_R_PIP.stl"],
                     cwd=ROOT, capture_output=True, check=True).stdout
raw = subprocess.run(["git", "lfs", "smudge"], input=ptr, cwd=ROOT, capture_output=True, check=True).stdout  # STL in LFS
st = trimesh.load(io.BytesIO(raw), file_type="stl", process=False)
tri = st.triangles
# il pezzo e' l'unione, in quest'ordine, di: palpebra sup., tirante A, squadretta, tirante B, palpebra inf.
order = [("lidTop_R", "LidTop"), ("linkA_R", "LinkA"), ("hornA_R", "HornLid"), ("linkB_R", "LinkB"),
         ("lidBot_R", "LidBottom")]
assert sum(len(A[k][1]) for k, _ in order) == len(tri)


def kabsch(P, Q):                                    # Q ~ R P + t
    cp, cq = P.mean(0), Q.mean(0)
    U, _, Vt = np.linalg.svd((P - cp).T @ (Q - cq))
    d = np.sign(np.linalg.det(Vt.T @ U.T))
    Rm = Vt.T @ np.diag([1, 1, d]) @ U.T
    return Rm, cq - Rm @ cp


seg, off = {}, 0
for k, nm in order:
    f = A[k][1]
    seg[nm] = (off, off + len(f))
    if nm == "LidTop":
        Rm, t = kabsch(A[k][0][f].mean(1), tri[off:off + len(f)].mean(1))
    off += len(f)
T = np.eye(4)
T[:3, :3], T[:3, 3] = Rm, t                          # assieme -> posa di stampa

cut = trimesh.boolean.intersection([trimesh.creation.icosphere(subdivisions=6, radius=R_NEW),
                                    trimesh.creation.box(extents=[2 * SLAB, 4 * R_NEW, 4 * R_NEW])],
                                   engine="manifold")
cut.apply_translation(c0)
cut.apply_transform(T)

parts = []
for _, nm in order:
    a, b = seg[nm]
    m = trimesh.Trimesh(tri[a:b].reshape(-1, 3), np.arange((b - a) * 3).reshape(-1, 3))
    m.merge_vertices()
    if nm.startswith("Lid"):
        v0 = m.volume
        m = trimesh.boolean.difference([m, cut], engine="manifold")
        print(f"{nm}: {v0 / 1000:.2f} -> {m.volume / 1000:.2f} cm3")
    parts.append(m)
R = trimesh.util.concatenate(parts)
R.export(PEZZI / "Palpebre_R_PIP.stl")
L = R.copy()
L.apply_transform(np.diag([-1, 1, 1, 1]))           # trimesh rigira da solo le facce dello specchio
assert L.volume > 0
L.export(PEZZI / "Palpebre_L_PIP.stl")
print(f"scritte Palpebre_R_PIP / Palpebre_L_PIP con raggio interno {R_NEW} mm (bulbo 42.7)")
