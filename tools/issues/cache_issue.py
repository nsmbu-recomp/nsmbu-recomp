#!/usr/bin/env python3
"""Refresh one GitHub issue cache under issues/<number>/.

Writes issues/<number>/issue.md and downloads attachments beside it.

usage:
  python3 tools/issues/cache_issue.py <number>
  python3 tools/issues/cache_issue.py <issue-url>
"""
import json
import os
import re
import subprocess
import sys
import urllib.parse
import urllib.request

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
ISSUE_FIELDS = "number,title,state,stateReason,author,labels,body,comments,url,updatedAt"
FILE_URL = re.compile(r"https://github\.com/user-attachments/files/\d+/[^\s)\"'<>]+")
ASSET_URL = re.compile(r"https://github\.com/user-attachments/assets/[A-Za-z0-9-]+")
GIST_URL = re.compile(r"https://gist\.github\.com/(?:[\w.-]+/)?([a-fA-F0-9]{20,})")
MD_LINK = re.compile(r"\[([^\]]*)\]\((https://[^)\s]+)\)")
IMG = re.compile(r"<img\b([^>]*)>", re.I)
ATTR = re.compile(r"""(\w+)\s*=\s*["']([^"']*)["']""")
IMAGE_EXT = {
    "image/png": ".png",
    "image/jpeg": ".jpg",
    "image/gif": ".gif",
    "image/webp": ".webp",
}


def fail(msg, code=1):
    print("[issue-cache] " + msg, file=sys.stderr, flush=True)
    sys.exit(code)


def parse_number(arg):
    text = (arg or "").strip().rstrip("/")
    match = re.search(r"/issues/(\d+)$", text)
    if match:
        return int(match.group(1))
    if text.isdigit():
        return int(text)
    fail("usage: python3 tools/issues/cache_issue.py <number>")


def cache_dir(number):
    return os.path.join(ROOT, "issues", str(number))


def safe_name(name):
    text = urllib.parse.unquote(name or "").split("?")[0].strip().replace("\\", "/")
    text = text.split("/")[-1]
    text = re.sub(r'[\x00-\x1f:*?"<>|]', "_", text)
    if text in ("", ".", ".."):
        return ""
    return text


def file_id(url):
    parts = urllib.parse.urlparse(url).path.strip("/").split("/")
    if "files" in parts:
        index = parts.index("files")
        if index + 1 < len(parts) and parts[index + 1].isdigit():
            return parts[index + 1]
    return ""


def hint_for(url, hints):
    return hints.get(url, "")


def attachment_name(url, hint):
    parts = [part for part in urllib.parse.urlparse(url).path.split("/") if part]
    if "files" in parts and parts:
        return safe_name(parts[-1])
    hinted = safe_name(hint)
    if hinted:
        return hinted
    if parts:
        return safe_name(parts[-1])
    return ""


def link_hints(text):
    hints = {}
    for match in MD_LINK.finditer(text or ""):
        hints.setdefault(match.group(2), match.group(1))
    for match in IMG.finditer(text or ""):
        attrs = {key.lower(): value for key, value in ATTR.findall(match.group(1))}
        src = attrs.get("src", "")
        if src:
            hints.setdefault(src, attrs.get("alt", ""))
    return hints


def attachments_in(text):
    hints = link_hints(text)
    found = []
    seen = set()
    for match in FILE_URL.finditer(text or ""):
        url = match.group(0).rstrip(".,")
        if url in seen:
            continue
        seen.add(url)
        name = attachment_name(url, hint_for(url, hints))
        if name:
            found.append({"kind": "file", "url": url, "name": name, "id": file_id(url)})
    for match in ASSET_URL.finditer(text or ""):
        url = match.group(0)
        if url in seen:
            continue
        seen.add(url)
        name = attachment_name(url, hint_for(url, hints))
        if name:
            found.append({"kind": "file", "url": url, "name": name, "id": ""})
    for match in GIST_URL.finditer(text or ""):
        url = match.group(0).rstrip(".,")
        gist_id = match.group(1)
        if gist_id in seen:
            continue
        seen.add(gist_id)
        found.append({"kind": "gist", "url": url, "name": "", "id": gist_id})
    return found


def assign_names(items):
    taken = {}
    named = []
    for item in items:
        if item["kind"] != "file":
            named.append(item)
            continue
        name = item["name"]
        if name in taken and taken[name] != item["url"]:
            prefix = item["id"] or "file"
            name = "%s-%s" % (prefix, name)
        taken[name] = item["url"]
        copy = dict(item)
        copy["name"] = name
        named.append(copy)
    return named


def issue_text(issue):
    parts = [issue.get("body") or ""]
    for comment in issue.get("comments") or []:
        parts.append(comment.get("body") or "")
    return "\n".join(parts)


def render(issue):
    author = (issue.get("author") or {}).get("login") or ""
    labels = ", ".join(label.get("name") or "" for label in issue.get("labels") or [])
    lines = [
        "# %s %s" % (issue.get("number"), issue.get("title") or ""),
        "",
        "- State: %s" % (issue.get("state") or ""),
        "- Author: %s" % author,
        "- URL: %s" % (issue.get("url") or ""),
        "- Labels: %s" % labels,
        "- Updated: %s" % (issue.get("updatedAt") or ""),
    ]
    reason = issue.get("stateReason") or ""
    if reason:
        lines.append("- Reason: %s" % reason)
    duplicate = issue.get("duplicateOf")
    if duplicate:
        lines.append("- Duplicate of: %s" % duplicate)
    lines.extend(["", "## Body", "", issue.get("body") or "", "", "## Comments", ""])
    for comment in issue.get("comments") or []:
        who = (comment.get("author") or {}).get("login") or ""
        lines.append("### %s %s" % (who, comment.get("createdAt") or ""))
        lines.append("")
        if comment.get("url"):
            lines.append(comment["url"])
            lines.append("")
        lines.append(comment.get("body") or "")
        lines.append("")
    return "\n".join(lines).rstrip() + "\n"


def gh_json(args):
    result = subprocess.run(["gh", *args], capture_output=True, text=True)
    if result.returncode != 0:
        fail((result.stderr or result.stdout or "gh failed").strip(), result.returncode or 1)
    return json.loads(result.stdout)


def fetch_issue(number):
    issue = gh_json(["issue", "view", str(number), "--json", ISSUE_FIELDS])
    if (issue.get("stateReason") or "").upper() == "DUPLICATE":
        issue["duplicateOf"] = fetch_duplicate(issue)
    return issue


def fetch_duplicate(issue):
    parts = urllib.parse.urlparse(issue.get("url") or "").path.strip("/").split("/")
    if len(parts) < 2:
        return None
    owner, name = parts[0], parts[1]
    query = (
        "query { repository(owner:\"%s\", name:\"%s\") { issue(number:%s) { duplicateOf { number } } } }"
        % (owner, name, issue.get("number"))
    )
    data = gh_json(["api", "graphql", "-f", "query=" + query])
    duplicate = (((data.get("data") or {}).get("repository") or {}).get("issue") or {}).get("duplicateOf")
    if not duplicate:
        return None
    return duplicate.get("number")


def auth_token():
    result = subprocess.run(["gh", "auth", "token"], capture_output=True, text=True)
    if result.returncode != 0:
        fail((result.stderr or "gh auth token failed").strip(), result.returncode or 1)
    return result.stdout.strip()


def extension_for(content_type):
    kind = (content_type or "").split(";")[0].strip().lower()
    return IMAGE_EXT.get(kind, "")


def download(url, dest, token):
    request = urllib.request.Request(url, headers={
        "Authorization": "Bearer " + token,
        "Accept": "application/octet-stream",
        "User-Agent": "nsmbu-recomp-issue-cache",
    })
    with urllib.request.urlopen(request) as response:
        content_type = response.headers.get("Content-Type", "")
        payload = response.read()
    extra = extension_for(content_type)
    if extra and "." not in os.path.basename(dest):
        dest = dest + extra
    temp = dest + ".part"
    with open(temp, "wb") as handle:
        handle.write(payload)
    os.replace(temp, dest)
    return dest


def gist_files(gist_id):
    gist = gh_json(["api", "gists/" + gist_id])
    saved = []
    for name, info in (gist.get("files") or {}).items():
        clean = safe_name(name)
        if not clean:
            continue
        raw = (info or {}).get("raw_url")
        saved.append({"name": clean, "url": raw, "content": None if raw else (info or {}).get("content") or ""})
    return saved


def write_attachments(folder, issue, token):
    items = []
    seen_gists = set()
    for item in assign_names(attachments_in(issue_text(issue))):
        if item["kind"] == "gist":
            if item["id"] in seen_gists:
                continue
            seen_gists.add(item["id"])
            for gist_file in gist_files(item["id"]):
                path = os.path.join(folder, "%s-%s" % (item["id"][:8], gist_file["name"]))
                if gist_file["url"]:
                    download(gist_file["url"], path, token)
                else:
                    with open(path, "w", encoding="utf-8") as handle:
                        handle.write(gist_file["content"])
                print(path)
            continue
        path = download(item["url"], os.path.join(folder, item["name"]), token)
        print(path)


def clear_old_cache(folder):
    stale = os.path.join(folder, "issue.json")
    if os.path.isfile(stale):
        os.remove(stale)


def refresh(number):
    folder = cache_dir(number)
    os.makedirs(folder, exist_ok=True)
    clear_old_cache(folder)
    issue = fetch_issue(number)
    path = os.path.join(folder, "issue.md")
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(render(issue))
    print(path)
    write_attachments(folder, issue, auth_token())
    return path


def main(argv):
    if len(argv) != 2:
        fail("usage: python3 tools/issues/cache_issue.py <number>")
    refresh(parse_number(argv[1]))


if __name__ == "__main__":
    main(sys.argv)
