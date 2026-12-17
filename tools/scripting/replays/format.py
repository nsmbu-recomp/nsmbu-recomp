"""Serialize a Python pad timeline to the text .replay format."""

META_ORDER = (
    "version",
    "course",
    "origin",
    "exit",
    "player",
    "lives",
    "player_coins",
    "coins",
    "mode",
)

LEGEND = "# step buttons lx ly rx ry touch tx ty x y z"


def _fmt_num(value):
    if isinstance(value, bool):
        return str(int(value))
    if isinstance(value, int):
        return str(value)
    text = f"{float(value):.9g}"
    if text == "-0":
        return "0"
    return text


def sample_fields(sample):
    """Return the pad fields after step and buttons as numbers."""
    return sample[2:]


def write_text(meta, samples):
    """Return the .replay file body for META + SAMPLES."""
    lines = []
    for key in META_ORDER:
        if key not in meta:
            continue
        lines.append(f"{key}={meta[key]}")
    lines.append(LEGEND)
    for sample in samples:
        step = sample[0]
        buttons = sample[1]
        fields = [_fmt_num(value) for value in sample_fields(sample)]
        lines.append(" ".join([str(step), str(buttons), *fields]))
    lines.append("")
    return "\n".join(lines)
