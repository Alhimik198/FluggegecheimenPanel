# SPDX-License-Identifier: GPL-3.0-or-later
"""python tools/make_release.py : after build.bat, writes the archives for players and the source into dist/"""
import pathlib
import shutil
import subprocess
import tempfile

import make_fomod

ROOT = make_fomod.ROOT


def main():
    dist = ROOT / "dist"
    dist.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        plain, fomod = pathlib.Path(tmp, "plain"), pathlib.Path(tmp, "fomod")
        for out in (plain, fomod):
            plugins = out / "SKSE" / "Plugins"
            plugins.mkdir(parents=True)
            shutil.copy(ROOT / "build/Release/FluggegecheimenPanel.dll", plugins)
            shutil.copy(ROOT / "Data/SKSE/Plugins/FluggegecheimenPanel.ini", plugins)
            docs = out / "docs" / "FluggegecheimenPanel"
            docs.mkdir(parents=True)
            for f in ("docs/README.md", "docs/CHANGELOG.md", "docs/REMOTE.md", "LICENSE", "THIRD_PARTY_LICENSES.txt"):
                shutil.copy(ROOT / f, docs)
        version = make_fomod.build(fomod)
        for folder, name in ((plain, "FluggegecheimenPanel"), (fomod, "FluggegecheimenPanel-FOMOD")):
            print(shutil.make_archive(str(dist / f"{name}-{version}"), "zip", folder))
    source = dist / f"FluggegecheimenPanel-{version}-source.zip"
    subprocess.run(["git", "archive", "--format=zip", f"--prefix=FluggegecheimenPanel-{version}/", "-o", str(source), "HEAD"], cwd=ROOT, check=True)
    print(source)


if __name__ == "__main__":
    main()
