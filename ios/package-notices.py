#!/usr/bin/env python3
"""Generate verified third-party notices from the iOS dependency lock."""
from pathlib import Path
import hashlib
import json
import re
import sys


PORT_ROW = re.compile(r"^\|\s*([a-z0-9][a-z0-9-]*)\s*\|\s*([^|]+)\|", re.MULTILINE)


def locked_ports(lock_path: Path) -> dict[str, str]:
	ports = {}
	for port, version in PORT_ROW.findall(lock_path.read_text(encoding="utf-8")):
		if port != "Port":
			ports[port] = version.strip().strip("`")
	if not ports:
		raise ValueError(f"No vcpkg ports found in dependency lock: {lock_path}")
	return ports


def generate(lock_path: Path, installed: Path, destination: Path) -> dict[str, str]:
	ports = locked_ports(lock_path)
	documents = {}
	for port, version in sorted(ports.items()):
		source = installed / "share" / port / "copyright"
		if not source.is_file() or source.is_symlink():
			raise FileNotFoundError(f"Missing installed vcpkg copyright notice: {source}")
		data = source.read_bytes()
		if not data.strip():
			raise ValueError(f"Empty vcpkg copyright notice: {source}")
		if port == "openal-soft":
			text = data.decode("utf-8", errors="replace")
			for required in ("GNU LIBRARY GENERAL PUBLIC LICENSE", "Version 2, June 1991",
					"END OF TERMS AND CONDITIONS"):
				if required not in text:
					raise ValueError(f"OpenAL Soft notice is missing full LGPL-2 text: {required}")
		documents[port] = (version, data)
	destination.mkdir(parents=True, exist_ok=False)
	hashes = {}
	metadata = {}
	for port, (version, data) in documents.items():
		name = f"{port}.txt"
		output = destination / name
		output.write_bytes(data)
		if output.read_bytes() != data:
			raise IOError(f"Notice copy mismatch: {output}")
		digest = hashlib.sha256(data).hexdigest()
		hashes[name] = digest
		metadata[port] = {"version": version, "file": name, "sha256": digest}
	(destination / "SHA256.json").write_text(json.dumps(hashes, indent=2, sort_keys=True) + "\n",
		encoding="utf-8")
	(destination / "LICENSES.json").write_text(json.dumps(metadata, indent=2, sort_keys=True) + "\n",
		encoding="utf-8")
	return hashes


def main(argv: list[str]) -> int:
	if len(argv) != 4:
		print("usage: package-notices.py DEPENDENCIES.md VCPKG_INSTALLED_DIR DESTINATION", file=sys.stderr)
		return 2
	lock_path, installed, destination = map(Path, argv[1:])
	hashes = generate(lock_path, installed, destination)
	print(f"NOTICE_FILES={len(hashes)} DESTINATION={destination}")
	print(f"OPENAL_LGPL2_BYTES={(destination / 'openal-soft.txt').stat().st_size}")
	return 0


if __name__ == "__main__":
	raise SystemExit(main(sys.argv))
