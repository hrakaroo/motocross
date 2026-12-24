"""Package the committed REDLINE sources without local builds, settings or Git metadata."""

from io import BytesIO
from pathlib import Path, PurePosixPath
import plistlib
import re
import subprocess
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


ROOT = Path(__file__).resolve().parents[1]
INCLUDE = (
    ".clang-format", ".gitignore", "ARCHITECTURE.md", "HISTORY.md", "LICENSE", "PLAN.md", "PROGRESS.md",
    "PROMPT.md", "README.md", "TESTING.md", "assets/README.md", "assets/REDLINE.png",
    "docs/*.jpg", "docs/helmet.png", "docs/cedar-jump.webp",
    "scripts/Info.plist", "scripts/build.sh", "scripts/test.sh", "scripts/share.py",
    "src/*.h", "src/*.mm", "src/*.metal", "tests/*.cpp", "tests/*.mm",
)


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def export():
    if not (ROOT / ".git").exists():
        raise SystemExit("Run from a Git checkout of REDLINE.")
    if git("ls-files", "--cached", "--ignored", "--exclude-standard"):
        raise SystemExit("Review tracked files that match ignore rules before sharing.")
    revision = git("rev-parse", "HEAD").decode().strip()
    tree = git("ls-tree", "-rz", revision)
    contents = BytesIO()
    with ZipFile(contents, "w") as archive:
        for row in tree.rstrip(b"\0").split(b"\0"):
            fields, name = row.split(b"\t", 1)
            mode, _, oid = fields.split()
            name = name.decode()
            allowed = any(PurePosixPath("/", name).match("/" + pattern) for pattern in INCLUDE)
            if not allowed or mode not in (b"100644", b"100755"):
                raise SystemExit(f"Review the source list before sharing: {name}")
            data = git("cat-file", "blob", oid)
            if name == "scripts/Info.plist":
                info = plistlib.loads(data)
                info["CFBundleIdentifier"] = "com.example.redline"
                data = plistlib.dumps(info)
            if not name.endswith((".png", ".jpg", ".webp")):
                source = data.decode("utf-8")
                if re.search(r"-----BEGIN [A-Z ]*PRIVATE KEY-----|/(?:Users|home)/[^/\s]+/", source):
                    raise SystemExit(f"Review possible private content in {name}")
            entry = ZipInfo(f"REDLINE/{name}")
            entry.external_attr = int(mode, 8) << 16
            archive.writestr(entry, data, compress_type=ZIP_DEFLATED)
    output = ROOT / "build" / "REDLINE-source.zip"
    output.parent.mkdir(exist_ok=True)
    output.write_bytes(contents.getvalue())
    print(f"Packaged {revision[:7]} in {output.relative_to(ROOT)}")


if __name__ == "__main__":
    export()
