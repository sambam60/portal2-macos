#!/usr/bin/env python3
"""Build the Metal shader API alongside a completed Release/arm64 shaderapidx9 build."""
import argparse
import hashlib
import shlex
import shutil
import subprocess
import tarfile
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OBJECTS = ROOT / "build/port.build/Release/shaderapidx9.build/Objects-normal/arm64"
ARCHIVE = "p2-host-deps-1-macos-arm64"
DRIVER_URL = f"https://github.com/kanapitsas/source-recomp/releases/download/host-deps-1/{ARCHIVE}.tar.xz"
DRIVER_SHA256 = "f5454da33fce938b70df1b7523df0a6884eba4249d5c9092898079964bb75b61"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="output directory for both dylibs and the driver license")
    parser.add_argument("--archive", type=Path, help="use a previously downloaded host-deps-1 archive")
    args = parser.parse_args()
    inputs = OBJECTS / "shaderapidx9.LinkFileList"
    if not inputs.is_file():
        parser.error("Build the port.xcodeproj Release shaderapidx9 target first")
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.output) as temp:
        work = Path(temp).resolve()
        archive = args.archive or work / "host-deps.tar.xz"
        if not args.archive:
            subprocess.run(["curl", "-fLsS", "--retry", "2", DRIVER_URL, "-o", archive], check=True)
        if hashlib.sha256(archive.read_bytes()).hexdigest() != DRIVER_SHA256:
            parser.error("The Metal driver archive checksum differs from host-deps-1")
        driver = work / "libd3d9metal.dylib"
        license_file = work / "mtld3d-LICENSE.txt"
        with tarfile.open(archive) as bundle:
            for member, dest in (("lib/libd3d9metal.dylib", driver), ("licenses/mtld3d.txt", license_file)):
                with bundle.extractfile(f"{ARCHIVE}/{member}") as src, dest.open("wb") as dst:
                    shutil.copyfileobj(src, dst)

        sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
        compiler = ["xcrun", "clang++", "-target", "arm64-apple-macos13.0", "-isysroot", sdk]
        response, = OBJECTS.glob("*common-args.resp")

        def compile_variant(original):
            # Xcode's dependency file names the original translation unit before the headers it included.
            deps = shlex.split(original.with_suffix(".d").read_text().replace("\\\n", " "))
            source = next(Path(dep) for dep in deps if dep.endswith((".cpp", ".cc", ".c", ".mm")))
            obj = work / original.name
            subprocess.run([*compiler, f"@{response}", "-DP2_METAL", "-Wno-c++11-narrowing",
                            "-w", "-c", source, "-o", obj], cwd=ROOT, check=True)
            return obj

        with ThreadPoolExecutor(max_workers=4) as pool:
            objects = list(pool.map(compile_variant, map(Path, inputs.read_text().splitlines())))
        sdl_compile = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        sdl_link = shlex.split(subprocess.check_output(["sdl2-config", "--libs"], text=True))
        host = ROOT / "materialsystem/shaderapidx9/metal/host.mm"
        host_obj = work / "metal_host.o"
        subprocess.run([*compiler, "-std=c++11", "-fobjc-arc", "-O2", *sdl_compile,
                        "-c", host, "-o", host_obj], check=True)
        output = work / "shaderapimetal.dylib"
        subprocess.run([*compiler, "-dynamiclib", "-Wl,-dead_strip", "-Wl,-rpath,@loader_path",
                        "-install_name", "@loader_path/shaderapimetal.dylib", *objects, host_obj, driver,
                        f"-L{ROOT}/build/Release", f"-L{ROOT}/lib/public/osx64",
                        "-ltogl", "-lvtf", "-lvideocfg", "-lbitmap", "-ltier2", "-lmathlib",
                        "-ltier1", "-linterfaces", "-lvstdlib", "-ltier0", "-lbzip2", "-liconv",
                        *sdl_link, "-framework", "OpenGL", "-framework", "Quartz", "-framework", "Metal",
                        "-framework", "Cocoa", "-framework", "IOKit", "-framework", "Carbon",
                        "-o", output], check=True)
        subprocess.run(["codesign", "--force", "--sign", "-", output], check=True)
        for artifact in (output, driver, license_file):
            artifact.replace(args.output / artifact.name)


if __name__ == "__main__":
    main()
