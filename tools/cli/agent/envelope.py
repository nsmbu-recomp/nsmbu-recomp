"""Write one JSON envelope or a compact human line."""
import json
import sys


def project(data, fields):
    if not fields:
        return data
    names = [part.strip() for part in fields.split(",") if part.strip()]
    if isinstance(data, dict):
        return {name: data[name] for name in names if name in data}
    if isinstance(data, list):
        return [project(item, fields) if isinstance(item, dict) else item for item in data]
    return data


def envelope(ok, command, data=None, meta=None, error=None, request_id=None):
    payload = {
        "ok": ok,
        "command": command,
        "data": data,
        "meta": meta
        or {
            "count": 0 if data is None else (len(data) if isinstance(data, list) else 1),
            "nextCursor": None,
            "truncated": False,
        },
        "error": error,
    }
    if request_id:
        payload["requestId"] = request_id
    return payload


def emit(opts, command, data=None, human=None, meta=None):
    if opts.fields:
        if isinstance(data, dict) and isinstance(data.get("actors"), list):
            data = dict(data)
            data["actors"] = project(data["actors"], opts.fields)
        else:
            data = project(data, opts.fields)
        if isinstance(data, list) and meta is not None:
            meta = dict(meta)
            meta["count"] = len(data)
    if opts.json or opts.jsonl:
        text = json.dumps(
            envelope(True, command, data=data, meta=meta, request_id=opts.request_id),
            separators=(",", ":") if opts.jsonl else None,
        )
        print(text)
        return
    if human is None:
        if data is None:
            return
        if isinstance(data, (dict, list)):
            print(json.dumps(data, indent=2))
            return
        print(data)
        return
    print(human)


def emit_error(opts, command, error):
    if opts.request_id:
        print(f"request-id={opts.request_id}", file=sys.stderr)
    print(error.message, file=sys.stderr)
    if opts.json or opts.jsonl:
        print(
            json.dumps(
                envelope(
                    False,
                    command,
                    data=None,
                    error=error.as_dict(),
                    request_id=opts.request_id,
                ),
                separators=(",", ":") if opts.jsonl else None,
            )
        )
