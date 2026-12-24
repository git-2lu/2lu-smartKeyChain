Import("env")
import subprocess
from os.path import join, exists

def build_and_merge(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    merged_path = join(build_dir, "firmware.merged.bin")
    littlefs_path = join(build_dir, "littlefs.bin")

    # Auto-build littlefs.bin if missing (e.g., after a clean build)
    if not exists(littlefs_path):
        print("littlefs.bin missing — building LittleFS image from data/...")
        subprocess.run([env.subst("$PYTHONEXE"), "-m", "platformio", "run", "--target", "buildfs"], check=True)

    parts = [
        (0x00000, join(build_dir, "bootloader.bin")),
        (0x08000, join(build_dir, "partitions.bin")),
        (0x10000, join(build_dir, "firmware.bin")),
    ]
    if exists(littlefs_path):
        parts.append((0x3D0000, littlefs_path))

    with open(merged_path, "wb") as out:
        for offset, path in parts:
            current = out.tell()
            if offset > current:
                out.write(b"\xff" * (offset - current))
            with open(path, "rb") as f:
                out.write(f.read())

    print("Merged Wokwi firmware + LittleFS:", merged_path)

env.AddPostAction("buildprog", build_and_merge)
env.AddPostAction("buildfs", build_and_merge)
