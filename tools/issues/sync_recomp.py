#!/usr/bin/env python3
"""File a RecompLauncher player-reports zip as GitHub issues.

Each new title starts with [RL-<id>], the launcher report number.
A title that already contains that token is skipped, open or closed.
Nothing is written under issues/reports.

usage:
  python3 tools/issues/sync_recomp.py "<player-reports.zip>"
  python3 tools/issues/sync_recomp.py "<unzipped-folder>"
"""
import json
import os
import subprocess
import sys
import tempfile
import zipfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
TITLE_LIMIT = 1000
GAME_ID = "nsmbu-recomp"
FILE_VERDICTS = ("Won't run", "Has problems")
SUMMARY_MAX = 72
BODY_MAX = 60000


def fail(msg, code=1):
    print("[recomp-issues] " + msg, file=sys.stderr, flush=True)
    sys.exit(code)


def one_line(text):
    return " ".join((text or "").split())


def token(report_id):
    return "[RL-%d]" % int(report_id)


def load_reports(path):
    with open(path, encoding="utf-8") as handle:
        data = json.load(handle)
    reports = data.get("reports") if isinstance(data, dict) else None
    if not isinstance(reports, list):
        fail("reports.json has no reports list")
    return reports


def find_reports_json(root):
    found = []
    for dirpath, _, files in os.walk(root):
        if "reports.json" in files:
            found.append(os.path.join(dirpath, "reports.json"))
    if len(found) != 1:
        fail("expected one reports.json, found %d" % len(found))
    return found[0]


def extract_zip(zip_path, dest):
    with zipfile.ZipFile(zip_path) as archive:
        for info in archive.infolist():
            parts = info.filename.replace("\\", "/").split("/")
            if info.filename.startswith("/") or ".." in parts:
                fail("zip path escapes the folder: %s" % info.filename)
        archive.extractall(dest)


def summary(report):
    note = one_line(report.get("note"))
    verdict = report.get("verdict") or "Report"
    if not note or note.lower().startswith("traceback") or "traceback (most recent call last)" in note.lower():
        return verdict
    if len(note) > SUMMARY_MAX:
        return note[: SUMMARY_MAX - 3].rstrip() + "..."
    return note


def title_for(report):
    version = report.get("version") or "?"
    system = report.get("system") or "?"
    return "%s %s (%s, %s)" % (token(report["id"]), summary(report), version, system)


def is_setup(report):
    log_name = os.path.basename(report.get("logFile") or "").lower()
    note = report.get("note") or ""
    if log_name.startswith("setup"):
        return True
    return "setup.py" in note


def labels_for(report):
    labels = ["bug"]
    blob = (report.get("note") or "").lower()
    if any(word in blob for word in ("fps", "slow", "frame rate", "frame rates")):
        labels.append("performance")
    return labels


def skip_reason(report):
    game_id = report.get("gameId") or ""
    if game_id and game_id != GAME_ID:
        return "other game"
    verdict = report.get("verdict") or ""
    if verdict not in FILE_VERDICTS:
        return "verdict %s" % (verdict or "missing")
    if (report.get("fixedIn") or "").strip():
        return "fixed in %s" % one_line(report.get("fixedIn"))
    if (report.get("setAsideBecause") or "").strip():
        return "set aside"
    return ""


def log_path(report, root):
    rel = (report.get("logFile") or "").replace("\\", "/").lstrip("/")
    if not rel or not report.get("hasLog"):
        return ""
    path = os.path.normpath(os.path.join(root, rel))
    if not path.startswith(os.path.normpath(root) + os.sep):
        return ""
    if os.path.isfile(path):
        return path
    return ""


def fence(text):
    width = 3
    while "`" * width in text:
        width += 1
    bar = "`" * width
    return "%s\n%s\n%s" % (bar, text.rstrip("\n"), bar)


def body_for(report, log_name="", log_text="", gist_url=""):
    what = (report.get("note") or "").rstrip() or "_No response_"
    version = (report.get("version") or "").strip() or "_No response_"
    platform = (report.get("system") or "").strip() or "_No response_"
    if report.get("proton"):
        platform += " (Proton)"
    hardware = (report.get("pc") or "").strip() or "_No response_"
    lines = [
        "RecompLauncher report %s." % token(report["id"]),
        "",
        "### What happens",
        "",
        what,
        "",
        "### Steps to reproduce",
        "",
        "_No response_",
        "",
    ]
    if not is_setup(report):
        where = (report.get("howFar") or "").strip()
        problems = []
        for item in report.get("problems") or []:
            if isinstance(item, dict) and item.get("problem"):
                problems.append("%s (%s)" % (item["problem"], item.get("severity") or ""))
        extra = ", ".join(problems)
        if where and extra:
            where = "%s. %s" % (where, extra)
        elif extra:
            where = extra
        lines.extend(["### Where you were", "", where or "_No response_", ""])
    lines.extend([
        "### Version",
        "",
        version,
        "",
        "### Game version",
        "",
        "_No response_",
        "",
        "### Platform",
        "",
        platform,
        "",
        "### Hardware",
        "",
        hardware,
        "",
    ])
    if log_name and log_text:
        lines.extend(["### Logs", "", log_name, "", fence(log_text), ""])
    elif log_name and gist_url:
        lines.extend(["### Logs", "", "[%s](%s)" % (log_name, gist_url), ""])
    return "\n".join(lines)


def read_log(report, root):
    path = log_path(report, root)
    if not path:
        return "", ""
    with open(path, encoding="utf-8", errors="replace") as handle:
        return path, handle.read()


def log_fits(report, log_name, log_text):
    return len(body_for(report, log_name, log_text)) <= BODY_MAX


def plan(reports, titles):
    """Return (to_create, skipped) without calling GitHub.

    titles is every existing issue title. A report is skipped when its
    [RL-<id>] token is already in one of those titles, or appears twice
    in this export.
    """
    known = list(titles)
    seen = set()
    create = []
    skipped = []
    for report in reports:
        reason = skip_reason(report)
        report_token = token(report["id"]) if report.get("id") is not None else ""
        if not reason and (not report_token or report_token in seen or any(report_token in title for title in known)):
            reason = "duplicate %s" % report_token
        if reason:
            skipped.append((report, reason))
            continue
        title = title_for(report)
        if report_token not in title:
            fail("title missing %s" % report_token)
        create.append((report, title))
        seen.add(report_token)
        known.append(title)
    return create, skipped


def fetch_titles():
    cmd = [
        "gh", "issue", "list",
        "--state", "all",
        "--limit", str(TITLE_LIMIT),
        "--json", "number,title",
    ]
    result = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if result.returncode != 0:
        err = (result.stderr or result.stdout or "gh issue list failed").strip()
        fail(err, result.returncode or 1)
    issues = json.loads(result.stdout or "[]")
    if not isinstance(issues, list):
        fail("gh issue list did not return a list")
    if len(issues) >= TITLE_LIMIT:
        fail("title list hit %d; refusing to create in case a duplicate is missing" % TITLE_LIMIT)
    return [issue.get("title") or "" for issue in issues]


def create_gist(path, report_id, name):
    desc = "NSMBU Recomp %s %s" % (token(report_id), name)
    result = subprocess.run(
        ["gh", "gist", "create", path, "--desc", desc],
        cwd=ROOT, capture_output=True, text=True,
    )
    url = (result.stdout or "").strip().splitlines()
    url = url[-1].strip() if url else ""
    if result.returncode != 0 or "gist.github.com" not in url:
        err = (result.stderr or result.stdout or "gh gist create failed").strip()
        fail(err, result.returncode or 1)
    return url


def create_issue(title, body, labels):
    cmd = ["gh", "issue", "create", "--title", title, "--body", body]
    for label in labels:
        cmd.extend(["--label", label])
    result = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    url = (result.stdout or "").strip()
    if result.returncode != 0:
        err = (result.stderr or url or "gh issue create failed").strip()
        fail(err, result.returncode or 1)
    if not url:
        fail("gh issue create printed no URL")
    return url


def open_export(path):
    if os.path.isdir(path):
        return find_reports_json(path), path, None
    if not os.path.isfile(path):
        fail("no such zip or folder: %s" % path)
    temp = tempfile.TemporaryDirectory(prefix="recomp-issues-")
    extract_zip(path, temp.name)
    return find_reports_json(temp.name), temp.name, temp


def main(argv):
    if len(argv) != 2:
        fail("usage: python3 tools/issues/sync_recomp.py <zip-or-folder>")
    reports_json, root, temp = open_export(argv[1])
    try:
        reports = load_reports(reports_json)
        titles = fetch_titles()
        create, skipped = plan(reports, titles)
        for report, reason in skipped:
            print("skip %s: %s" % (token(report["id"]) if report.get("id") is not None else "?", reason))
        for report, title in create:
            path, text = read_log(report, root)
            name = os.path.basename(path) if path else ""
            gist_url = ""
            if name and not log_fits(report, name, text):
                gist_url = create_gist(path, report["id"], name)
                text = ""
                print("log %s %s" % (token(report["id"]), gist_url))
            url = create_issue(title, body_for(report, name, text, gist_url), labels_for(report))
            print("created %s %s" % (token(report["id"]), url))
        print("created %d, skipped %d" % (len(create), len(skipped)))
    finally:
        if temp is not None:
            temp.cleanup()


if __name__ == "__main__":
    main(sys.argv)
