"""Unpack the public disk and its freely distributed build data offline."""
from pathlib import Path
from hashlib import sha256
import lzma, sys
root=Path(__file__).resolve().parent
disk=lzma.decompress((root/'media/phobos.img.xz').read_bytes())
def materialize(name,data,expected):
    if sha256(data).hexdigest()!=expected:
        raise SystemExit('Digest mismatch for '+name)
    f=root/name
    f.parent.mkdir(exist_ok=True)
    if f.exists():
        if f.read_bytes()!=data:raise SystemExit('Refusing to overwrite a different '+name)
    else:
        with f.open('xb') as out:out.write(data)
    print(name,expected)
if '--data-only' not in sys.argv:
    materialize('out/os.img',disk,'032b0e0c7fddfd27bc79e3e300023edcac99f4711ab96b93f4879a7280e004da')
materialize('data/game.wad',disk[1005056:1005056+28795080],'eacb07ab47aabb14a225d7084acfea1be6fb6a11172b20f0a1a10e4ef9cbf76d')
