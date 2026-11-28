"""Build the independent ARM32 Forge plugin with the workspace's C toolchain."""
from pathlib import Path
import os
import shutil
import subprocess
import sys

from elftools.elf.elffile import ELFFile


PROJECT = Path(__file__).resolve().parent
sys.path.insert(0, str(PROJECT / "tools"))
from elf2nro import convert


def main():
    cc = os.environ.get("ARM_CC") or shutil.which("arm-none-eabi-gcc")
    if cc is None:
        raise FileNotFoundError("Set ARM_CC or add arm-none-eabi-gcc to PATH")
    output = PROJECT / "build"
    output.mkdir(parents=True, exist_ok=True)
    elf = output / "rathian_ride.elf"
    nro = output / "rathian_ride.nro"
    platform = PROJECT / "src"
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
    subprocess.run([sys.executable, str(PROJECT / "tools/check_relocations.py"), str(nro)], check=True)
    print(nro)


if __name__ == "__main__":
    main()
