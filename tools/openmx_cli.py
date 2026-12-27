"""Shared numeric checks and JSON conventions for OpenMX command-line tools."""

import hashlib
import json
import math
from pathlib import Path


def digest(data):
    return hashlib.sha256(data).hexdigest()


def stream_digest(stream):
    value = hashlib.sha256()
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        value.update(chunk)
    return value.hexdigest()


def file_digest(path):
    with Path(path).open("rb") as stream:
        return stream_digest(stream)


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def finite(value):
    require(math.isfinite(value), "nonfinite number")
    return value


def number(text):
    require("_" not in text, "invalid numeric field")
    return finite(float(text.replace("D", "E").replace("d", "e")))


def actions(parser):
    commands = parser.add_subparsers(dest="action")
    commands.required = True
    return commands


def json_main(command, error_exit=1):
    """Keep failed calculations separate from unreadable or malformed data."""
    try:
        result, status = command()
        output = json.dumps(result, allow_nan=False, separators=(",", ":"))
    except (OSError, ValueError, OverflowError) as exc:
        output = json.dumps(dict(status="invalid", error=str(exc)))
        status = error_exit
    print(output)
    return status
