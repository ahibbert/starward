"""Check the thin arm64 iOS executable before replacing any bundle resources."""
from pathlib import Path
import plistlib
import struct
import sys


def verify(binary: Path, info: Path) -> None:
    with info.open("rb") as stream:
        plist = plistlib.load(stream)
    if binary.name != plist["CFBundleExecutable"] or binary.is_symlink() or not binary.is_file():
        raise ValueError("missing, linked or unexpected executable")
    expected = [int(part) for part in plist["MinimumOSVersion"].split(".")]
    expected += [0] * (3 - len(expected))
    with binary.open("rb") as stream:
        magic, cpu, _, kind, count, size, _, _ = struct.unpack("<8I", stream.read(32))
        # MH_MAGIC_64, CPU_TYPE_ARM64, MH_EXECUTE. Reject simulator, fat
        # and object files rather than guessing which target would be used.
        if (magic, cpu, kind) != (0xFEEDFACF, 0x0100000C, 2):
            raise ValueError("expected a thin arm64 Mach-O executable")
        if not 0 < count <= size // 8 or size > binary.stat().st_size - 32:
            raise ValueError("invalid Mach-O load command region")
        commands = stream.read(size)
    offset = 0
    targets = []
    for _ in range(count):
        cmd, length = struct.unpack_from("<II", commands, offset)
        if length < 8 or length % 8 or offset + length > size:
            raise ValueError("invalid Mach-O load command length")
        if cmd == 0x32:  # LC_BUILD_VERSION
            if length < 24:
                raise ValueError("truncated build version")
            platform, version, _, tools = struct.unpack_from("<4I", commands, offset + 8)
            if platform != 2 or length != 24 + tools * 8:  # PLATFORM_IOS
                raise ValueError("expected an iOS device build")
            targets.append([version >> 16, (version >> 8) & 255, version & 255])
        offset += length
    if offset != size or targets != [expected]:
        raise ValueError(f"binary minimum {targets} does not match plist {expected}")
    print("DEVICE_TARGET=arm64-ios-" + plist["MinimumOSVersion"])


if __name__ == "__main__":
    try:
        verify(Path(sys.argv[1]), Path(sys.argv[2]))
    except (OSError, ValueError, KeyError, struct.error, plistlib.InvalidFileException) as error:
        sys.exit(f"Invalid Starward app: {error}")
