import hashlib
import json
from pathlib import Path

MANIFEST = "tools/neural-baseline-manifest.json"
WEIGHTS = "shaders/*_weights.hlsl"


def manifest(root):
    files = sorted(Path(root).glob(WEIGHTS))
    return {path.relative_to(root).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest() for path in files}


if __name__ == "__main__":
    root = Path(__file__).resolve().parents[1]
    (root / MANIFEST).write_text(json.dumps(manifest(root), indent=2) + "\n", encoding="utf-8")
