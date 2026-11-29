import pickle, json, sys, numpy as np
src, dst = sys.argv[1], sys.argv[2]
A = pickle.load(open(src+"/asm.pkl","rb")); M = json.load(open(src+"/meta.json"))
def split_x(name, pos):
    v, f = A[name]; c = v[f].mean(1)[:,0]; keep = f[(c > 0) == pos]
    u, inv = np.unique(keep, return_inverse=True); return v[u], inv.reshape(-1,3)
def mirror(vf):
    v, f = vf; v = v.copy(); v[:,0] *= -1; return v, f[:, ::-1].copy()
P = {}
for k in ["base","cpiv_1","cpiv_2","opiv_R","opiv_L","eye_1","eye_2","servo_R","servo_Y","servo_X",
          "lidTop_R","linkA_R","hornA_R","lidBot_R","linkB_R",
          "CoreY_PIP:EyeCorePivotHolder","CoreY_PIP:PivotLarge","CoreY_PIP:VerticalHorn",
          "XAxisB_PIP:CentralServoHorn","XAxisB_PIP:LateralFrame","XAxisB_PIP:EyeAdaptor","XAxisB_PIP:EyeAdaptor_2",
          "XAxisA_PIP:EyeCorePivotHolder"]:
    P[k] = A[k]
P["XAxisA_PIP:EyeAdaptor_R"] = split_x("XAxisA_PIP:EyeAdaptor", True)
P["XAxisA_PIP:EyeAdaptor_L"] = split_x("XAxisA_PIP:EyeAdaptor", False)
for k in ["servo_R","lidTop_R","linkA_R","hornA_R","lidBot_R","linkB_R"]:
    P[k[:-1]+"L"] = mirror(A[k])
allv = np.vstack([v for v,_ in P.values()]); lo, hi = allv.min(0), allv.max(0)
scale = (hi - lo) / 65535.0
buf = bytearray(); idx = []
for k,(v,f) in P.items():
    q = np.round((v - lo) / scale).astype(np.uint16)
    assert len(v) < 65536, k
    o = len(buf); buf += q.tobytes()
    if len(buf) % 4: buf += b"\0" * (4 - len(buf) % 4)
    oi = len(buf); buf += f.astype(np.uint16).tobytes()
    if len(buf) % 4: buf += b"\0" * (4 - len(buf) % 4)
    idx.append(dict(name=k, vOff=o, vCount=int(len(v)), iOff=oi, iCount=int(f.size)))
open(dst+"/parti.bin","wb").write(bytes(buf))
M.pop("seats", None)
M["Ycy"] = [-59.65, 29.87]
json.dump(dict(lo=lo.tolist(), scale=scale.tolist(), parts=idx, meta=M), open(dst+"/parti.json","w"))
print(len(buf)/1e6, "MB", len(idx), "parti")
