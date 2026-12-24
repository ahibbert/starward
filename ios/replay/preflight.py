#!/usr/bin/env python3
"""Validate one devicectl installed-app response for replay use."""
import json
import sys
from urllib.parse import urlsplit

BUNDLE = "com.pebblerocket.starward"
VERSION = "0.11.4d17"


def validate(path):
    with open(path, encoding="utf-8") as stream:
        value = json.load(stream)
    if not isinstance(value, dict) or not isinstance(value.get("info"), dict) or value["info"].get("outcome") != "success":
        raise ValueError("device query did not succeed")
    result = value.get("result")
    if not isinstance(result, dict):
        raise ValueError("missing device query result")
    device = result.get("deviceIdentifier")
    apps = result.get("apps")
    if not isinstance(device, str) or not device or any(c.isspace() for c in device) or not isinstance(apps, list):
        raise ValueError("missing device identifier or app list")
    matches = [app for app in apps if isinstance(app, dict) and
               app.get("bundleIdentifier") == BUNDLE]
    if len(matches) != 1:
        raise ValueError("expected exactly one installed Starward app")
    app = matches[0]
    version = app.get("bundleVersion")
    url = app.get("url") or app.get("installationURL")
    if version != VERSION or not isinstance(url, str) or any(c.isspace() for c in url):
        raise ValueError("installed app is not the diagnostic replay build")
    parsed = urlsplit(url)
    if parsed.scheme != "file" or parsed.netloc or not parsed.path.startswith("/") or not parsed.path.rstrip("/").endswith(".app"):
        raise ValueError("invalid installation URL")
    return device, url


if __name__ == "__main__":
    try:
        print("\t".join(validate(sys.argv[1])))
    except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError) as error:
        sys.exit(f"Replay preflight rejected: {error}")
