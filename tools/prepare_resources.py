#!/usr/bin/env python3
"""Generate LVGL 8 / SF32LB57 resources and a partition-sized FAT image."""
import argparse
from collections import Counter
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent
HCPU = ROOT / "sv_hmi_project/project/hcpu"
USER = ROOT / "sv_hmi_project/src/hcpu/hmi_data/user"
IMAGES = USER / "images"
BOARD = "sv_board_57x_hcpu"


def run(command, cwd):
    result = subprocess.run([str(arg) for arg in command], cwd=cwd,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, errors="replace")
    if result.returncode:
        raise RuntimeError(f"Command failed ({result.returncode}): {command}\n{result.stdout}")
    return result.stdout


def required_files(directory, pattern):
    files = sorted(directory.glob(pattern))
    if not files:
        raise RuntimeError(f"No {pattern} inputs in {directory}")
    return files


def publish_directory(source, destination, work):
    # These directories contain generated outputs. Keep the old directory until
    # its replacement is ready, and restore it if the rename fails.
    destination.parent.mkdir(parents=True, exist_ok=True)
    backup = work / ("previous_" + destination.name)
    if destination.exists():
        destination.rename(backup)
    try:
        source.rename(destination)
    except OSError:
        if backup.exists():
            backup.rename(destination)
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, default=os.environ.get(
        "SIFLI_SDK", "/Volumes/TB/mac_gitlab_sdk/SiFli-SDK"))
    args = parser.parse_args()
    sdk = args.sdk.resolve()
    suffix = {"Darwin": "_mac", "Linux": "_linux", "Windows": ".exe"}[platform.system()]
    encoder = sdk / ("tools/png2ezip/ezip" + suffix)
    mkfat = sdk / ("tools/mkfatimg/mkfatimg" + suffix)
    for tool in (encoder, mkfat):
        if not tool.is_file():
            raise RuntimeError(f"SDK tool missing: {tool}")
    # Use the project overrides before the custom board's default layout.
    candidates = (HCPU / BOARD / "ptab.json",
                  HCPU / "sf32lb57x/ptab.json",
                  ROOT / "sv_board" / BOARD.removesuffix("_hcpu") / "ptab.json")
    partition = next((p for p in candidates if p.is_file()), None)
    if partition is None:
        raise RuntimeError(f"No partition table for {BOARD}: {candidates}")
    regions = [region for memory in json.loads(partition.read_text())
               for region in memory.get("regions", [])
               if "FS_REGION" in region.get("tags", [])]
    if len(regions) != 1:
        raise RuntimeError(f"Expected one FS_REGION in {partition}")
    size = int(regions[0]["max_size"], 0)
    page_size = 4096  # NOR FAT image, matching SDK FileSystemBuild.
    if size % page_size:
        raise RuntimeError("FS_REGION must be aligned to 4096 bytes")
    build = HCPU / ("build_" + BOARD)

    with tempfile.TemporaryDirectory(prefix=".resources-", dir=ROOT) as temporary:
        work = Path(temporary)
        disk = work / "disk"
        resources = disk / "RES"
        resources.mkdir(parents=True)
        outputs = []

        def stage(source):
            target = resources / source.name
            if target.exists():
                raise RuntimeError(f"Duplicate resource name: {source.name}")
            shutil.copy2(source, target)

        for group in ("nomal", "large"):
            output = work / (group + "_ezip_out")
            output.mkdir()
            for png in required_files(IMAGES / "ezip_png" / (group + "_ezip_png"), "*.png"):
                run([encoder, "-convert", png, "-rgb565", "-binfile", "2",
                     "-binext", ".ezip", "-lvgl_version", "8", "-winsize", "2048",
                     "-outdir", output], work)
                converted = output / (png.stem + ".ezip")
                if converted.read_bytes()[10:12] != bytes.fromhex("0800"):
                    raise RuntimeError(f"Unexpected EZIP window header: {converted.name}")
                stage(converted)
            outputs.append((output, IMAGES / "ezip_out" / output.name))

        output = work / "bin_out"
        output.mkdir()
        for png in required_files(IMAGES / "bin_png", "*.png"):
            run([encoder, "-convert", png, "-rgb565", "-binfile", "1",
                 "-binext", ".bin", "-lvgl_version", "8", "-outdir", output], work)
            stage(output / (png.stem + ".bin"))
        outputs.append((output, IMAGES / "bin_out"))
        for source in required_files(IMAGES / "jpg_out", "*.jpg"):
            stage(source)
        for source in required_files(USER / "font/freetype", "*.ttf"):
            stage(source)
        for source in sorted((USER / "font/bitmap").glob("*_epic.bin")):
            stage(source)
        for name in ("tiny55_full.ttf", "montserratMedium.ttf", "HuaWenHuPo.ttf",
                     "FontAwesome5.ttf", "Poppins_Medium.ttf",
                     "img_ui_97_800x300.jpg", "img_ui_34_800x384.ezip",
                     "img_img_halo_496x496.ezip", "img_ui_37_226x226.ezip"):
            if not (resources / name).is_file():
                raise RuntimeError(f"Required runtime resource missing: {name}")

        totals = Counter()
        counts = Counter()
        for source in resources.iterdir():
            totals[source.suffix] += source.stat().st_size
            counts[source.suffix] += 1
        for extension in sorted(totals):
            print(f"{extension}: {counts[extension]} files, {totals[extension]} bytes")
        payload = sum(totals.values())
        print(f"Payload: {payload} bytes ({payload / 1048576:.3f} MiB)")
        print(f"Partition: {partition}\nFS size: {size} bytes ({size / 1048576:g} MiB)")
        if payload >= size:
            raise RuntimeError("Resource payload exceeds FS_REGION, before FAT overhead")
        image = work / "fs_root.bin"
        log = run([mkfat, disk, image, size // page_size, page_size], work)
        # This SDK mkfatimg can return zero even when copying a file fails.
        if "failed" in log.casefold():
            raise RuntimeError(f"FAT packing reported a failure:\n{log}")
        print(log.strip())
        if image.stat().st_size != size:
            raise RuntimeError(f"Unexpected FAT image size: {image.stat().st_size}\n{log}")
        # Publish only after every conversion and FAT packing has succeeded.
        for source, destination in outputs:
            publish_directory(source, destination, work)
        publish_directory(disk, ROOT / "disk", work)
        build.mkdir(parents=True, exist_ok=True)
        os.replace(image, build / "fs_root.bin")
        print(f"Pack source: {ROOT / 'disk'}\nImage: {build / 'fs_root.bin'}")
        print("Firmware addresses and download scripts are updated by the next SCons build.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, RuntimeError) as error:
        raise SystemExit(f"Resource preparation failed: {error}")
