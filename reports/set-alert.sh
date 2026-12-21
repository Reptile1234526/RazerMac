#!/bin/bash
# Saves the Discord webhook on the clipboard as the tester-alert address. Never prints it.
set -euo pipefail
cd "$(dirname "$0")"
hook="$(pbpaste | tr -d '[:space:]')"
if ! [[ "$hook" =~ ^https://(discord|discordapp)\.com/api/webhooks/[0-9]+/[A-Za-z0-9_-]+$ ]]; then
	echo "The clipboard doesn't hold a Discord webhook link. In Discord, press Copy Webhook URL, then run this again."
	exit 1
fi
if ! printf '%s' "$hook" | cf workers secrets update ALERT_WEBHOOK --worker razermac-reports --type secret_text >/dev/null 2>&1; then
	echo "Cloudflare didn't accept it. Nothing was changed."
	exit 1
fi
printf '' | pbcopy
echo "Saved, and cleared from the clipboard."
