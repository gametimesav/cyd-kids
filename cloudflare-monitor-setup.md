# CYD Kids Check-in Monitor

Separate from the existing Pixel Pet monitor. Cloudflare Workers + D1, no GitHub Pages dependency.
Firmware v1.2.31 connects to https://cyd-monitor.gametimesav.workers.dev/ when parents enable monitoring. Redeploy the updated Worker to refresh the 25-hour overdue threshold.

## Set up on Cloudflare

1. Sign in at https://dash.cloudflare.com/ and select your account.
2. Open Storage & databases → D1 SQL Database → Create database. Name it `cyd-monitor`. Leave the database empty.
3. In Workers & Pages create a Worker named `cyd-monitor` using the Hello World template. Deploy it.
4. In its **Bindings** tab add a D1 database binding called `DB`, selecting `cyd-monitor`.
5. In Settings → Variables and Secrets, add a **Secret** called `ADMIN_PASSWORD` with a unique, random ASCII password of at least 24 characters. Save it in your password manager; never put it in GitHub or device firmware. Deploy the settings.
6. Select Edit code, replace the Worker JavaScript with the entire contents of [cloudflare-monitor.js](cloudflare-monitor.js), and Deploy.
7. Visit the displayed workers.dev URL. Sign in using username `cyd` and the password you chose. The first successful visit creates the D1 table and shows an empty device dashboard.
8. Copy the deployed HTTPS URL (not your password) into the firmware configuration request. Leave the Pixel Pet Worker and its D1 database unchanged.

## Device interface (for future CYD firmware)
- Parents explicitly enables monitoring; firmware generates a cryptographically random 32-byte per-installation token and stores it locally.
- Display the first 12 uppercase hexadecimal digits of SHA-256(token's 64-character lowercase hex string) as the device code for admin approval.
- POST `/api/enroll`, bearer token is the hex string. Body: `{}`. Returns 202 pending, 200 approved, 403 revoked, 429 pending queue full.
- POST `/api/checkin` using the same bearer token and JSON e.g. `{"firmware":"1.2.30","board":"ili9341-battery"}`. Returns 200 for approved token, 401 otherwise.
- Valid board identifiers: ili9341, ili9341-battery, ili9342, st7789. Board is optional.
- Check only when Wi-Fi is connected, once every 24 hours after success. Retry failure or pending approval after 4 hours; defer while OTA, SD transfer or low memory. Parent can stop reports or reset registration. Keep OTA independent.
- Dashboard marks last reports over 25 hours old overdue. No location or household information is requested. Cloudflare may separately process request metadata in its infrastructure; avoid enabling unnecessary request logging.
- Only approve a code you recognize on the physical device. Pending entries expire after 24 hours; pending queue capped at 100. For larger deployments, add Cloudflare rate limiting to the API and dashboard. A revoked token is not re-approved.
- Local test: Node 22+ `node cloudflare-monitor-test.mjs` (uses an in-memory SQLite adapter, not actual Cloudflare deployment).

This Worker does not install, update or control devices remotely.

