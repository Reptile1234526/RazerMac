#!/usr/bin/env python3
"""Invite codes for the RazerMac testers page.
    ./invite.sh "reddit-username"   make a personal link (or show the one they already have)
    ./invite.sh                     list everyone invited, with how many reports they sent
    ./revoke.sh "reddit-username"   switch their link off (also takes the code itself)
"""
import json, os, secrets, string, subprocess, sys, datetime

SITE = "https://razermac-reports.avi-agent-hub.workers.dev"
os.chdir(os.path.dirname(os.path.abspath(__file__)))

def cf(*args):
    r = subprocess.run(["cf", "d1", *args], capture_output=True, text=True, timeout=60)
    if r.returncode:
        sys.exit("Cloudflare command failed:\n" + r.stderr[-800:])
    return json.loads(r.stdout)

DB = next(d["uuid"] for d in cf("list") if d["name"] == "razermac-reports")

def query(sql, *params):
    out = cf("query", DB, "--body", json.dumps({"sql": sql, "params": list(params)}))
    return out[0]["results"]

def link(code):
    return f"{SITE}/t/{code}/"

cmd, arg = sys.argv[1], " ".join(sys.argv[2:]).strip()
# The service creates the tables on first use; make sure they exist even before that.
query("CREATE TABLE IF NOT EXISTS invites (code TEXT PRIMARY KEY, name TEXT NOT NULL, created TEXT NOT NULL, off INTEGER NOT NULL DEFAULT 0)")

if cmd == "invite" and arg:
    have = query("SELECT code FROM invites WHERE name = ? AND off = 0", arg)
    code = have[0]["code"] if have else "".join(secrets.choice(string.ascii_lowercase + string.digits) for _ in range(12))
    if not have:
        query("INSERT INTO invites (code, name, created) VALUES (?, ?, ?)", code, arg, datetime.date.today().isoformat())
    print(f"{'Already invited' if have else 'Invite for'} {arg}:\n{link(code)}")
elif cmd == "invite":
    rows = query("SELECT code, name, created, off FROM invites ORDER BY created, name")
    print(f"{len(rows)} invite(s)")
    for r in rows:
        print(f"  {r['name']:<24} {r['created']}  {'OFF' if r['off'] else link(r['code'])}")
elif cmd == "revoke" and arg:
    rows = query("UPDATE invites SET off = 1 WHERE (name = ? OR code = ?) AND off = 0 RETURNING name", arg, arg)
    print(f"Switched off {len(rows)} link(s) for {arg}" if rows else f"No active invite matches {arg!r}")
else:
    sys.exit(__doc__)
