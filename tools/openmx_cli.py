"""Shared numeric checks and JSON conventions for OpenMX command-line tools."""

import json
import math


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
