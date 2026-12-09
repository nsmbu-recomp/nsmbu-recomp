#!/usr/bin/env python3
"""Copy open GitHub issues into issues/github.

Each open issue is one folder, issues/github/<number>/issue.md.
A later run overwrites those files.
It deletes a number folder when that issue is no longer open.

usage:
  python3 tools/issues/sync_github.py
  just issues
"""
import json
import os
import shutil
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
DEST = os.path.join(ROOT, "issues", "github")
FETCH_LIMIT = 1000
FIELDS = "number,title,body,state,url,author,labels,comments,createdAt,updatedAt"


def fail(msg, code=1):
    print("[issues] " + msg, file=sys.stderr, flush=True)
    sys.exit(code)


def fetch_open_issues():
    cmd = [
        "gh", "issue", "list",
        "--state", "open",
        "--limit", str(FETCH_LIMIT),
        "--json", FIELDS,
    ]
    result = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if result.returncode != 0:
        err = (result.stderr or result.stdout or "gh issue list failed").strip()
        fail(err, result.returncode or 1)
    issues = json.loads(result.stdout or "[]")
    if not isinstance(issues, list):
        fail("gh issue list did not return a list")
    if len(issues) >= FETCH_LIMIT:
        fail("fetch returned %d issues, the limit; refusing to delete local folders" % FETCH_LIMIT)
    return issues


def label_names(issue):
    names = []
    for label in issue.get("labels") or []:
        name = label.get("name") if isinstance(label, dict) else str(label)
        if name:
            names.append(name)
    return sorted(names)


def author_login(obj):
    author = obj.get("author") or {}
    if isinstance(author, dict):
        return author.get("login") or "unknown"
    return "unknown"


def one_line(text):
    return " ".join((text or "").split())


def render_issue(issue):
    labels = ", ".join(label_names(issue)) or "none"
    lines = [
        "# %s: %s" % (issue["number"], one_line(issue.get("title"))),
        "",
        "- URL: %s" % (issue.get("url") or ""),
        "- State: %s" % (issue.get("state") or ""),
        "- Author: %s" % author_login(issue),
        "- Created: %s" % (issue.get("createdAt") or ""),
        "- Updated: %s" % (issue.get("updatedAt") or ""),
        "- Labels: %s" % labels,
        "",
        "## Body",
        "",
        (issue.get("body") or "").rstrip() or "_No description._",
        "",
        "## Comments",
        "",
    ]
    comments = list(issue.get("comments") or [])
    comments.sort(key=lambda item: item.get("createdAt") or "")
    if not comments:
        lines.append("_No comments._")
        lines.append("")
    for comment in comments:
        lines.append("### %s · %s" % (author_login(comment), comment.get("createdAt") or ""))
        lines.append("")
        url = comment.get("url") or ""
        if url:
            lines.append(url)
            lines.append("")
        lines.append((comment.get("body") or "").rstrip() or "_Empty comment._")
        lines.append("")
    return "\n".join(lines)


def render_index(issues):
    ordered = sorted(issues, key=lambda item: int(item["number"]), reverse=True)
    lines = [
        "# Open GitHub issues",
        "",
        "%d open issues. `python3 tools/issues/sync_github.py` writes this file." % len(ordered),
        "",
        "| Number | Updated | Labels | Title |",
        "| --- | --- | --- | --- |",
    ]
    for issue in ordered:
        number = str(issue["number"])
        title = one_line(issue.get("title")).replace("|", "\\|")
        labels = ", ".join(label_names(issue)).replace("|", "\\|")
        updated = issue.get("updatedAt") or ""
        lines.append("| [%s](%s/issue.md) | %s | %s | %s |" % (number, number, updated, labels, title))
    lines.append("")
    return "\n".join(lines)


def write_text(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def open_numbers(issues):
    return {str(int(issue["number"])) for issue in issues}


def apply_sync(issues, dest):
    """Write open issues and delete number folders that are not in the open set."""
    numbers = open_numbers(issues)
    os.makedirs(dest, exist_ok=True)
    for issue in issues:
        number = str(int(issue["number"]))
        folder = os.path.join(dest, number)
        os.makedirs(folder, exist_ok=True)
        write_text(os.path.join(folder, "issue.md"), render_issue(issue))
    write_text(os.path.join(dest, "index.md"), render_index(issues))
    removed = []
    for name in sorted(os.listdir(dest)):
        path = os.path.join(dest, name)
        if name.isdigit() and os.path.isdir(path) and name not in numbers:
            shutil.rmtree(path)
            removed.append(name)
    return removed


def main():
    issues = fetch_open_issues()
    removed = apply_sync(issues, DEST)
    print("synced %d open issues into %s" % (len(issues), os.path.relpath(DEST, ROOT)))
    if removed:
        print("removed closed issues: %s" % ", ".join(removed))
    else:
        print("removed 0 closed issues")


if __name__ == "__main__":
    main()
