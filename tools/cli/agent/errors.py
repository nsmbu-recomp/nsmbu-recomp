"""Map live-game failures onto semantic exit codes."""

EXIT_OK = 0
EXIT_ERROR = 1
EXIT_USAGE = 2
EXIT_NOT_FOUND = 4
EXIT_CONFLICT = 5


class CliError(Exception):
    def __init__(
        self,
        message,
        code="ERROR",
        exit_code=EXIT_ERROR,
        retryable=False,
        suggested_action="",
        details=None,
    ):
        super().__init__(message)
        self.message = message
        self.code = code
        self.exit_code = exit_code
        self.retryable = retryable
        self.suggested_action = suggested_action
        self.details = details or {}

    def as_dict(self):
        payload = {
            "code": self.code,
            "message": self.message,
            "retryable": self.retryable,
            "suggestedAction": self.suggested_action,
        }
        if self.details:
            payload["details"] = self.details
        return payload


def from_game_error(exc):
    text = str(exc)
    lower = text.lower()
    if "already open" in lower:
        return CliError(
            text,
            code="CONFLICT",
            exit_code=EXIT_CONFLICT,
            suggested_action="Call place goto, or session stop and start again.",
        )
    if "not open" in lower or "did not answer" in lower or "did not listen" in lower:
        return CliError(
            text,
            code="NOT_FOUND",
            exit_code=EXIT_NOT_FOUND,
            retryable=True,
            suggested_action="Run session start for this -s name.",
        )
    if "bad session name" in lower or "unknown button" in lower:
        return CliError(
            text,
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Fix the argument and run the command again.",
        )
    if "entrance is required" in lower or "must be" in lower:
        return CliError(
            text,
            code="USAGE",
            exit_code=EXIT_USAGE,
            suggested_action="Pass --entrance with --area, and keep both in range.",
        )
    retryable = any(token in lower for token in ("stalled", "timeout", "no progress", "busy"))
    return CliError(
        text,
        code="GAME",
        exit_code=EXIT_ERROR,
        retryable=retryable,
        suggested_action="Read status get, then retry if the game is still moving.",
    )
