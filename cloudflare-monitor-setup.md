# CYD Kids Check-in Monitor

Separate from the existing Pixel Pet monitor. Cloudflare Workers + D1, no GitHub Pages dependency.
Firmware v1.2.32 automatically requests enrollment when Wi-Fi is connected and the device is idle, unless already paused or revoked. Redeploy the updated Worker for device names and the 25-hour overdue threshold. The first authenticated dashboard visit adds the label column to the existing D1 table automatically; do not recreate the database.

## Set up on Cloudflare

1. Sign in at https://dash.cloudflare.com/ and select your account.
2. Open Storage & databases → D1 SQL Database → Create database. Name it `cyd-monitor`. Leave the database empty.
3. In Workers & Pages create a Worker named `cyd-monitor` using the Hello World template. Deploy it.
4. In its **Bindings** tab add a D1 database binding called `DB`, selecting `cyd-monitor`.
5. In Settings → Variables and Secrets, add a **Secret** called `ADMIN_PASSWORD` with a unique, random ASCII password of at least 24 characters. Save it in your password manager; never put it in GitHub or device firmware. Deploy the settings.
6. Select Edit code, replace the Worker JavaScript with the entire contents of [cloudflare-monitor.js](cloudflare-monitor.js), and Deploy.
7. Visit the displayed workers.dev URL. Sign in using username `cyd` and the password you chose. The first successful visit creates the D1 table and shows an empty device dashboard.
8. Copy the deployed HTTPS URL (not your password) into the firmware configuration request. Leave the Pixel Pet Worker and its D1 database unchanged.

## Device interface
- Monitoring defaults to enabled for new installations, but a parent can pause it. Once Wi-Fi is connected, firmware generates a cryptographically random 32-byte per-installation token and stores it locally.
- Display the first 12 uppercase hexadecimal digits of SHA-256(token's 64-character lowercase hex string) as the device code for admin approval.
- POST `/api/enroll`, bearer token is the hex string. Body: `{}`. Returns 202 pending, 200 approved, 403 revoked, 429 pending queue full.
- POST `/api/checkin` using the same bearer token and JSON e.g. `{"firmware":"1.2.30","board":"ili9341-battery"}`. Returns 200 for approved tokens, 202 for pending (including valid reports from deleted/unknown devices), 401 for revoked or invalid tokens, 429 if the pending queue is full.
- Valid board identifiers: ili9341, ili9341-battery, ili9342, st7789, st7796-4inch. Board is optional.
- Check only when Wi-Fi is connected, once every 24 hours after success. Retry failure or pending approval after 4 hours; defer while OTA, SD transfer or low memory. Parent can stop reports or reset registration. Keep OTA independent.
- Dashboard marks last reports over 25 hours old overdue. No location or household information is requested. Cloudflare may separately process request metadata in its infrastructure; avoid enabling unnecessary request logging.
- In the dashboard, enter a neutral device name (up to 40 characters) and click Save. Clear it and save to show only the code. Names are visible to administrators only and are not sent to firmware. Avoid child names.
- Each row has a Delete button with a separate confirmation page. Deletion removes the dashboard record, name, approval and last report, not the physical device. A valid later check-in from that device automatically creates a new pending record with the same code. Existing firmware retries HTTP 202 and can resume after the administrator approves it. Revoked devices remain blocked while their revocation record exists.
- Only approve a code you recognize on the physical device. Pending entries expire after 24 hours; pending queue capped at 100. For larger deployments, add Cloudflare rate limiting to the API and dashboard. A revoked token is not re-approved.
- Local test: Node 22+ `node cloudflare-monitor-test.mjs` (uses an in-memory SQLite adapter, not actual Cloudflare deployment).

This Worker does not install, update or control devices remotely.

