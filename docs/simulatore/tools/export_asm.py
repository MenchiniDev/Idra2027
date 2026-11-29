"""Esporta l'assieme D85 montato (da generate_eyemech.build) per il viewer 3D."""
import json, pickle, sys, time
from pathlib import Path
import numpy as np

ARCH = Path(sys.argv[1])
OUT = Path(sys.argv[2])
sys.path.insert(0, str(ARCH / "mechanical" / "scripts"))
import generate_eyemech as G

t = time.time()
d = G.D_WILL * 200.0 / (2 * G.EYE_X)
out, asm, info, kin = G.build(d, small=False)
print("build", round(time.time() - t), "s, s =", info["s"])
OUT.mkdir(parents=True, exist_ok=True)
with open(OUT / "asm.pkl", "wb") as f:
    pickle.dump({k: (np.asarray(m.vertices), np.asarray(m.faces)) for k, m in asm.items()}, f)
for k, m in asm.items():
    b = m.bounds
    print(f"{k:40s} {len(m.faces):7d}  min {np.round(b[0],1)}  max {np.round(b[1],1)}")
s = info["s"]
dphis = np.linspace(G.DPHI_OPEN - 2, G.DPHI_CLOSED + 2, 87)
tab = []
for dp in dphis:
    JA0, JA1 = G.pol(G.F, kin.h, kin.hornA0), G.pol(G.F, kin.h, kin.hornA0 + dp)
    PA0 = G.pol(G.E, kin.rA, kin.earA0)
    PA1 = G.pol(G.E, kin.rA, kin.earA0 + kin.top(dp))
    tab.append(dict(d=float(dp), top=float(kin.top(dp)), bot=float(kin.bot(dp) - kin.bot(0.0)),
                    JA0=(s * JA0).tolist(), PA0=(s * PA0).tolist(), JA1=(s * JA1).tolist(), PA1=(s * PA1).tolist(),
                    JB0=(s * kin.JB(0)).tolist(), PB0=(s * kin.PB(0)).tolist(),
                    JB1=(s * kin.JB(dp)).tolist(), PB1=(s * kin.PB(dp)).tolist()))
meta = dict(s=s, E=(s * G.E).tolist(), F=(s * G.F).tolist(), EYE_X=s * G.EYE_X,
            CORE_T=(s * G.CORE_T).tolist(), XA_T=(s * G.XA_T).tolist(), XB_T=(s * G.XB_T).tolist(),
            X_SHAFT_Y=s * G.X_SHAFT_Y, DPHI_CLOSED=G.DPHI_CLOSED, DPHI_OPEN=G.DPHI_OPEN, lid=tab,
            seats={k: np.asarray(v).tolist() for k, v in info["seats"].items()})
(OUT / "meta.json").write_text(json.dumps(meta))
print("ok")
