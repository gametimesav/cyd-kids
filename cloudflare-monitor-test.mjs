import worker from "./cloudflare-monitor.js";
import { DatabaseSync } from "node:sqlite";
import assert from "node:assert/strict";
const db=new DatabaseSync(":memory:");
// Simulate an existing Worker database, before the name column.
db.exec("CREATE TABLE devices(token_hash TEXT PRIMARY KEY,state TEXT NOT NULL,created_at INTEGER NOT NULL,last_seen INTEGER,firmware TEXT,board TEXT)");
const DB={prepare(sql){const stmt=db.prepare(sql);const bind=(...values)=>({
  async run(){return {meta:{changes:Number(stmt.run(...values).changes)}}},
  async first(){return stmt.get(...values)||null},
  async all(){return {results:stmt.all(...values)}}
});return {...bind(),bind};}};
const env={DB,ADMIN_PASSWORD:"test-only-not-a-real-password"};
const origin="https://cyd-monitor.example.test", auth="Basic "+btoa("cyd:"+env.ADMIN_PASSWORD);
const token="a".repeat(64), bearer="Bearer "+token;
const request=(path,opts={})=>worker.fetch(new Request(origin+path,opts),env);
const post=(path,body)=>request(path,{method:"POST",headers:{Authorization:bearer,"Content-Type":"application/json"},body:JSON.stringify(body)});
let r=await request("/");assert.equal(r.status,401);
r=await request("/",{headers:{Authorization:auth}});assert.equal(r.status,200);assert.match(await r.text(),/No devices registered yet/);
r=await post("/api/enroll",{});assert.equal(r.status,202);const data=await r.json();assert.equal(data.device_code.length,12);
r=await post("/api/enroll",{});assert.equal(r.status,202);assert.equal(db.prepare("SELECT COUNT(*) AS count FROM devices").get().count,1);
assert.equal((await post("/api/checkin",{firmware:"1.2.30",board:"ili9341"})).status,202);
const id=db.prepare("SELECT token_hash FROM devices").get().token_hash;assert.notEqual(id,token);
r=await request("/",{headers:{Authorization:auth}});const proof=(await r.text()).match(/name="csrf" value="([a-f0-9]{64})"/)[1];
const action=(action,originHeader=origin,csrf=proof,site,label="",confirm="",target=id,authorization=auth)=>request("/admin/device",{method:"POST",headers:{Authorization:authorization,...(originHeader===null?{}:{Origin:originHeader}),...(site?{"Sec-Fetch-Site":site}:{})},body:new URLSearchParams({id:target,action,csrf,label,confirm})});
assert.equal((await action("approve","https://evil.example")).status,403);
assert.equal((await action("approve",null,"")).status,403);
assert.equal((await action("approve","null","bad")).status,403);
assert.equal((await action("approve","null",proof,"cross-site")).status,403);
assert.equal((await action("rename","https://evil.example",proof,undefined,"Test")).status,403);
assert.equal((await action("rename",origin,proof,undefined,"a".repeat(41))).status,400);
assert.equal((await action("rename",origin,proof,undefined,"a\nb")).status,400);
assert.equal((await action("rename","null",proof,undefined,"  Blue <CYD>  ")).status,303);
assert.equal(db.prepare("SELECT label,state FROM devices").get().label,"Blue <CYD>");
assert.equal(db.prepare("SELECT state FROM devices").get().state,"pending");
r=await request("/",{headers:{Authorization:auth}});let renamed=await r.text();
assert.match(renamed,/Blue &lt;CYD&gt;/);assert(!renamed.includes("Blue <CYD>"));assert.match(renamed,new RegExp(data.device_code));
assert.equal((await action("rename",origin,proof,undefined,"")).status,303);
assert.equal(db.prepare("SELECT label FROM devices").get().label,null);
assert.equal((await action("approve","null")).status,303);
assert.equal((await post("/api/enroll",{})).status,200);
assert.equal((await post("/api/checkin",{firmware:"1.2.30<script>",board:"ili9341"})).status,400);
assert.equal((await post("/api/checkin",{firmware:"1.2.30",board:"ili9341"})).status,200);
assert.equal((await post("/api/checkin",{firmware:"1.2.30",board:"ili9341",x:"x".repeat(1500)})).status,413);
r=await request("/",{headers:{Authorization:auth}});let html=await r.text();assert.match(html,/1\.2\.30/);assert.match(html,/Checked in/);assert(!html.includes(token));
assert.equal((await post("/api/checkin",{firmware:"1.2.33",board:"st7796-4inch"})).status,200);
assert.equal(db.prepare("SELECT board FROM devices").get().board,"st7796-4inch");
assert.equal((await post("/api/checkin",{firmware:"1.2.33",board:"unsupported"})).status,400);
db.prepare("UPDATE devices SET last_seen=?").run(Date.now()-26*3600000);
r=await request("/",{headers:{Authorization:auth}});assert.match(await r.text(),/pill late">Overdue/);
assert.equal((await action("revoke",null)).status,303);
assert.equal((await post("/api/checkin",{firmware:"1.2.30"})).status,401);
assert.equal((await post("/api/enroll",{})).status,403);
assert.equal((await action("approve")).status,303);assert.equal((await post("/api/enroll",{})).status,403);
// Delete must be visible for revoked and active devices, require auth, CSRF,
 // and a second server-generated confirmation tied to one enrollment.
r=await request("/",{headers:{Authorization:auth}});assert.match(await r.text(),/value="delete_confirm">Delete/);
assert.equal((await action("delete_confirm",origin,proof,undefined,"","",id,"")).status,401);
assert.equal((await action("delete_confirm","https://evil.example")).status,403);
assert.equal((await action("delete_confirm",origin,"")).status,403);
assert.equal((await action("delete",origin,proof)).status,403);
r=await action("delete_confirm");assert.equal(r.status,200);
const confirmHtml=await r.text();assert.match(confirmHtml,/Delete this device/);
const challenge=confirmHtml.match(/name="confirm" value="([a-f0-9]{64})"/)[1];
assert.equal(db.prepare("SELECT COUNT(*) AS count FROM devices").get().count,1);
const other="b".repeat(64);
const otherPost=(path,body)=>request(path,{method:"POST",headers:{Authorization:"Bearer "+other,"Content-Type":"application/json"},body:JSON.stringify(body)});
assert.equal((await otherPost("/api/enroll",{})).status,202);
const otherId=db.prepare("SELECT token_hash FROM devices WHERE token_hash!=?").get(id).token_hash;
assert.equal((await action("delete",origin,proof,undefined,"",challenge,otherId)).status,403);
assert.equal((await action("delete",origin,proof,undefined,"",challenge)).status,303);
assert.equal(db.prepare("SELECT COUNT(*) AS count FROM devices").get().count,1);
assert.equal(db.prepare("SELECT state FROM devices WHERE token_hash=?").get(otherId).state,"pending");
assert.equal((await action("delete",origin,proof,undefined,"",challenge)).status,404);
// A previously enrolled device sends a check-in, not an enrollment request.
// Only a valid report recreates its record and never grants approval.
assert.equal((await post("/api/checkin",{firmware:"bad",board:"ili9341"})).status,400);
assert.equal(db.prepare("SELECT state FROM devices WHERE token_hash=?").get(id),undefined);
r=await post("/api/checkin",{firmware:"1.4.1",board:"st7796-4inch"});assert.equal(r.status,202);
assert.deepEqual(await r.json(),{status:"pending",device_code:data.device_code});
assert.equal(db.prepare("SELECT state, label, last_seen FROM devices WHERE token_hash=?").get(id).state,"pending");
const recreated=db.prepare("SELECT label,last_seen FROM devices WHERE token_hash=?").get(id);
assert.equal(recreated.label,null);assert.equal(recreated.last_seen,null);
assert.equal((await post("/api/checkin",{firmware:"1.4.1",board:"st7796-4inch"})).status,202);
assert.equal((await action("approve")).status,303);
assert.equal((await post("/api/checkin",{firmware:"1.4.1",board:"st7796-4inch"})).status,200);
// The device must also be re-approval pending after deleting an approved row.
r=await action("delete_confirm");const challenge2=(await r.text()).match(/name="confirm" value="([a-f0-9]{64})"/)[1];
assert.equal((await action("delete",origin,proof,undefined,"",challenge2)).status,303);
assert.equal((await post("/api/checkin",{firmware:"1.4.1",board:"st7796-4inch"})).status,202);
assert.equal(db.prepare("SELECT state FROM devices WHERE token_hash=?").get(id).state,"pending");
console.log("PASS: authentication, enrollment, approval, CSRF, validated check-in, stale reporting, revocation, database migration, naming, confirmed deletion, pending re-enrollment and re-approval");
