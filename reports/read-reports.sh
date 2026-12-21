#!/bin/bash
# Prints every tester report in the razermac-reports database, newest first.
set -euo pipefail
cd "$(dirname "$0")"
ID=$(cf d1 list 2>/dev/null | python3 -c "import json,sys; print([d['uuid'] for d in json.load(sys.stdin) if d['name']=='razermac-reports'][0])")
cf d1 query "$ID" --sql "SELECT id, at, model, checks, notes, contact, report, invite FROM reports ORDER BY id DESC" 2>/dev/null | python3 read-reports.py
