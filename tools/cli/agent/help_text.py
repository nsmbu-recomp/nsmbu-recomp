"""Top-level --help text for nsmbu-agent."""
from .schema import COMMANDS, HELP_SECTIONS


def _cmd_label(key):
    if "." in key:
        noun, verb = key.split(".", 1)
        return f"{noun} {verb}"
    return key


def _cmd_summary(key):
    return COMMANDS[key].get("summary", "")


def build_help():
    lines = [
        "nsmbu-agent — drive one live NSMBU debug game",
        "",
        "Usage:",
        "  nsmbu-agent [options] <command>",
        "  nsmbu-agent help",
        "",
        "Options:",
        "  -h, --help             Show help",
        "  -s, --session <name>   Session name (required on live commands)",
        "      --session <name>   Same as -s",
        "      --json             One JSON envelope on stdout",
        "      --jsonl            JSON lines (implies --json)",
        "      --fields <list>    Project fields on status-like replies",
        "      --request-id <id>  Echo id on stderr and in the envelope",
        "      --no-input         Non-interactive (default)",
        "",
        "Commands:",
    ]
    for title, entries in HELP_SECTIONS:
        lines.append(f"  {title}:")
        for entry in entries:
            if isinstance(entry, tuple):
                label, summary = entry
            else:
                label = _cmd_label(entry)
                summary = _cmd_summary(entry)
            lines.append(f"    {label:<24}  {summary}")
        lines.append("")
    while lines and lines[-1] == "":
        lines.pop()
    lines.extend(
        [
            "",
            "Install: just install-agent  (writes nsmbu-agent to ~/.local/bin)",
            "",
            "Examples:",
            "  nsmbu-agent -s play session start --open 1-1 --json",
            "  nsmbu-agent -s play status get --json",
            "  nsmbu-agent -s play player connect 2 --join --json",
            "  nsmbu-agent py -s play -c 'print(nsmbu.status())'",
            "  nsmbu-agent schema session start --json",
            "",
            "Command help:  nsmbu-agent <group> <command> --help",
            "Exit: 0 ok, 1 game, 2 usage, 4 not found, 5 conflict",
        ]
    )
    return "\n".join(lines)