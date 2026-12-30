"""Build the independent ARM32 Forge plugin with the workspace's C toolchain."""
from pathlib import Path
from glob import glob
import os
import shutil
import subprocess
import sys

from elftools.elf.elffile import ELFFile


PROJECT = Path(__file__).resolve().parent
ROOT = PROJECT.parents[1]
PLATFORM = PROJECT.parent / "postfx_character_light"
sys.path.insert(0, str(PLATFORM / "tools"))
from elf2nro import convert


def main():
    cc = os.environ.get("ARM_CC") or shutil.which("arm-none-eabi-gcc")
    if cc is None:
        candidates = sorted(glob(str(ROOT / ".tools/arm-embedded-gcc/*/bin/arm-none-eabi-gcc.exe")))
        if not candidates:
            raise FileNotFoundError("Set ARM_CC to the workspace's ARM GCC")
        cc = candidates[-1]
    output = ROOT / "02_build/latest/rathian_ride"
    if len(sys.argv)>1:
        run=Path(sys.argv[1]).resolve(strict=True)
        if run.parent!=ROOT/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():
            raise ValueError(run)
        output=run/'mixed/rathian_ride'
    output.mkdir(parents=True, exist_ok=True)
    elf = output / "rathian_ride.elf"
    nro = output / "rathian_ride.nro"
    platform = PLATFORM / "src"
    subprocess.run([
        cc, "-std=c11", "-mcpu=cortex-a57", "-marm", "-mfpu=neon", "-mfloat-abi=softfp",
        "-O2", "-fPIC", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
        "-fno-unwind-tables", "-fno-asynchronous-unwind-tables", "-fvisibility=hidden",
        "-nostdlib", "-shared", "-Wall", "-Wextra", "-Werror",
        str(PROJECT / "src/rathian_ride.c"), str(PROJECT / "src/ride_config.c"), str(PROJECT / "src/ride_hud.c"),
        str(PROJECT / "src/ride_audio.c"),
        str(platform / "start.S"),
        "-Wl,-T," + str(platform / "switch32.ld"), "-Wl,--hash-style=both",
        "-Wl,--version-script=" + str(PROJECT / "src/exports.map"),
        "-Wl,--build-id=none", "-Wl,-z,noexecstack", "-Wl,-init,init,-fini,fini", "-o", str(elf),
    ], check=True)
    with elf.open("rb") as stream:
        image = ELFFile(stream)
        symbols = image.get_section_by_name(".dynsym").iter_symbols()
        imports = {symbol.name for symbol in symbols
                   if symbol.name and symbol.entry.st_shndx == "SHN_UNDEF"}
    assert imports == {"forge_mem_getMainTextAddr", "forge_hook_create", "forge_input_isDown",
                       "forge_input_getStickL", "forge_input_getStickR", "forge_log",
                       "fopen", "fread", "fclose", "igGetMainViewport", "igGetForegroundDrawList_Nil",
                       "ImDrawList_AddRectFilled", "ImDrawList_AddText_Vec2",
                       "ImDrawList_AddCircleFilled", "ImDrawList_AddText_FontPtr", "igGetFont"}, imports
    data = bytearray(convert(elf.read_bytes()))
    data[0x40:0x60] = b"MHGU.WyvernRiding.v0.18.17".ljust(32, b"\0")
    nro.write_bytes(data)
    subprocess.run([sys.executable, str(ROOT / "06_tools/check_relocations.py"), str(nro)], check=True)
    print(nro)


if __name__ == "__main__":
    main()
