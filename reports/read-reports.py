import json, sys
rows = json.load(sys.stdin)[0]["results"]
print(f"{len(rows)} report(s)\n")
for r in rows:
    when = r["at"][:16].replace("T", " ")
    print(f"#{r['id']}  {when}  {r['model'] or '(no model)'}  from invite: {r.get('invite') or 'unknown'}")
    checks = json.loads(r["checks"] or "{}")
    if checks:
        print("  " + ", ".join(f"{k}: {v}" for k, v in checks.items()))
    if r["notes"]:
        print("  notes: " + r["notes"].replace("\n", "\n         "))
    if r["contact"]:
        print("  contact: " + r["contact"])
    if r["report"]:
        print("  " + r["report"].replace("\n", "\n  "))
    print()
