// CYD Kids Check-in Monitor. Cloudflare Worker (ES module).
// D1 binding DB and secret ADMIN_PASSWORD (at least 24 characters).
const HOUR = 3600000;
const headers = {
  "Cache-Control": "no-store", "X-Content-Type-Options": "nosniff",
  "Referrer-Policy": "no-referrer", "X-Frame-Options": "DENY",
  "Content-Security-Policy": "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; base-uri 'none'; frame-ancestors 'none'"
};
function reply(body, status=200, extra={}) {
  return new Response(body, {status, headers:{...headers,"Content-Type":"text/plain; charset=utf-8",...extra}});
}
function json(body, status=200) {
  return reply(JSON.stringify(body),status,{"Content-Type":"application/json; charset=utf-8"});
}
async function hash(value) {
  const digest=await crypto.subtle.digest("SHA-256",new TextEncoder().encode(value));
  return Array.from(new Uint8Array(digest), b=>b.toString(16).padStart(2,"0")).join("");
}
function equal(a,b) {
  let diff=a.length^b.length; for(let i=0;i<b.length;i++)diff|=(a.charCodeAt(i)||0)^b.charCodeAt(i);
  return diff===0;
}
// CSRF tokens are only rendered for authenticated admins; accept the current
// and previous 30-minute window to tolerate privacy browsers sending Origin:null.
async function sign(env, message) {
  const encoder=new TextEncoder();
  const key=await crypto.subtle.importKey("raw",encoder.encode(env.ADMIN_PASSWORD),{name:"HMAC",hash:"SHA-256"},false,["sign"]);
  const signature=await crypto.subtle.sign("HMAC",key,encoder.encode(message));
  return Array.from(new Uint8Array(signature),b=>b.toString(16).padStart(2,"0")).join("");
}
const csrf=(env,origin,window)=>sign(env,"cyd-admin-form-v1:"+origin+":"+window);
const deleteProof=(env,origin,row,window)=>sign(env,"cyd-admin-delete-v1:"+origin+":"+row.token_hash+":"+row.created_at+":"+window);
const csrfWindow=now=>Math.floor(now/(30*60000));
async function admin(request, env) {
  const auth=request.headers.get("Authorization")||"";
  if(!auth.startsWith("Basic ")||auth.length>2048)return false;
  try { return equal(await hash(atob(auth.slice(6))),await hash("cyd:"+env.ADMIN_PASSWORD)); }
  catch { return false; }
}
const esc=value=>String(value??"").replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
const schema=`CREATE TABLE IF NOT EXISTS devices (
  token_hash TEXT PRIMARY KEY, state TEXT NOT NULL CHECK(state IN ('pending','approved','revoked')),
  created_at INTEGER NOT NULL, last_seen INTEGER, firmware TEXT, board TEXT, label TEXT
)`;
// Preserve existing D1 devices and their registration state.
async function ensureSchema(db) {
  await db.prepare(schema).run();
  const hasLabel=async()=> (await db.prepare("PRAGMA table_info(devices)").all()).results.some(c=>c.name==="label");
  if(!await hasLabel()){
    try { await db.prepare("ALTER TABLE devices ADD COLUMN label TEXT").run(); }
    catch(e){ if(!await hasLabel())throw e; }
  }
}
// Enroll unknown credentials as pending only. Used by both initial setup
// and check-ins from an approved device whose dashboard record was deleted.
async function pendingEnrollment(db,key,now) {
  await db.prepare("DELETE FROM devices WHERE state='pending' AND created_at<?").bind(now-24*HOUR).run();
  await db.prepare("INSERT OR IGNORE INTO devices(token_hash,state,created_at) SELECT ?,'pending',? WHERE (SELECT COUNT(*) FROM devices WHERE state='pending')<100").bind(key,now).run();
  return db.prepare("SELECT state FROM devices WHERE token_hash=?").bind(key).first();
}
function iso(value) {
  return value==null?"—":new Date(value).toISOString().replace("T"," ").slice(0,16)+" UTC";
}
function status(row, now) {
  if(row.state==="pending")return ["Pending approval","pending"];
  if(row.state==="revoked")return ["Revoked","revoked"];
  if(row.last_seen==null)return ["Awaiting first report","pending"];
  return now-row.last_seen<=25*HOUR?["Checked in","good"]:["Overdue","late"];
}
function page(rows, now, formToken) {
  const count={good:0,late:0,pending:0,revoked:0};
  for(const r of rows)count[status(r,now)[1]]++;
  const cards=[["Checked in",count.good,"good"],["Overdue",count.late,"late"],["Pending / awaiting",count.pending,"pending"],["Revoked",count.revoked,"revoked"]].map(([label,n,color])=>`<div class="stat"><span>${label}</span><strong class="${color}">${n}</strong></div>`).join("");
  const tr=rows.map(r=>{
    const [name,color]=status(r,now);
    const action=r.state==="pending"?
      '<button name="action" value="approve">Approve</button><button class="quiet" name="action" value="revoke">Reject</button>':
      r.state==="approved"?'<button class="quiet" name="action" value="revoke">Revoke</button>':'';
    const code="CYD-"+r.token_hash.slice(0,12).toUpperCase();
    return `<tr><td><b>${esc(r.label||code)}</b><small>${r.label?esc(code)+" · ":""}Added ${esc(iso(r.created_at))}</small><form class="rename" action="/admin/device" method="post"><input type="hidden" name="id" value="${esc(r.token_hash)}"><input type="hidden" name="csrf" value="${esc(formToken)}"><input name="label" aria-label="Device name for ${esc(code)}" placeholder="Device name" maxlength="40" value="${esc(r.label||"")}"><button class="quiet" name="action" value="rename">Save</button></form></td><td><span class="pill ${color}">${name}</span></td><td>${esc(r.firmware||"—")}</td><td>${esc(r.board||"—")}</td><td>${esc(iso(r.last_seen))}</td><td><form action="/admin/device" method="post"><input type="hidden" name="id" value="${esc(r.token_hash)}"><input type="hidden" name="csrf" value="${esc(formToken)}">${action}<button class="danger" name="action" value="delete_confirm">Delete</button></form></td></tr>`;
  }).join("");
  return `<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>CYD Kids · Device monitor</title>
  <style>
  *{box-sizing:border-box}body{margin:0;background:#f3f5fa;color:#17243b;font:15px system-ui,sans-serif}main{max-width:1200px;margin:auto;padding:36px 24px}header{display:flex;align-items:center;justify-content:space-between;gap:16px;flex-wrap:wrap;margin-bottom:28px}.brand{display:flex;gap:13px;align-items:center}.logo{background:#19396d;color:white;font-weight:800;letter-spacing:-1px;border-radius:14px;padding:13px;font-size:22px}h1{font-size:25px;margin:0}p{margin:4px 0;color:#56647a}a,button{font:inherit;font-weight:600;background:#244d91;color:white;text-decoration:none;border:0;border-radius:8px;padding:9px 13px;cursor:pointer}a:hover,button:hover{background:#183a70}.stats{display:grid;grid-template-columns:repeat(4,1fr);gap:14px;margin:24px 0}.stat,.panel{background:white;border:1px solid #e0e5ef;border-radius:12px;box-shadow:0 3px 9px #132c4c08}.stat{padding:20px}.stat span{color:#56647a}.stat strong{display:block;font-size:32px;margin-top:7px}.good{color:#13734b}.late{color:#ac4918}.pending{color:#86610c}.revoked{color:#5f6673}.panel{overflow:hidden}.panel-head{padding:20px}.panel h2{font-size:19px;margin:0 0 7px}.scroll{overflow:auto}table{border-collapse:collapse;width:100%;text-align:left;white-space:nowrap}th,td{border-top:1px solid #e8ebf2;padding:15px 16px}th{font-size:12px;color:#58677b;background:#fafbfe}td small{display:block;color:#657389;margin-top:4px;font-size:11px}.pill{border-radius:24px;padding:5px 10px;font-size:12px;font-weight:650;background:#f0f2f5}.pill.good{background:#e4f6ed}.pill.late{background:#fff0e5}.pill.pending{background:#fff6da}form{display:flex;gap:6px}.rename{margin-top:8px}.rename input[name=label]{font:inherit;color:#17243b;border:1px solid #cbd5e3;border-radius:8px;padding:8px;width:155px;min-width:0}.rename button{padding:8px 10px}td b{white-space:normal;overflow-wrap:anywhere;display:block;max-width:240px}.quiet{background:#eef1f5;color:#34465d}.quiet:hover{background:#e0e5ed}.danger{background:#fbe9e8;color:#a52125}.danger:hover{background:#f5d6d5}.empty{padding:52px 20px;text-align:center;color:#657389}footer{margin:20px 0;color:#56647a;font-size:13px;line-height:1.6}@media(max-width:650px){main{padding:22px 15px}.stats{grid-template-columns:repeat(2,1fr)}.stat{padding:15px}h1{font-size:21px}}
  </style><main><header><div class="brand"><div class="logo">CK</div><div><h1>CYD Kids Device Monitor</h1><p>Private device check-ins</p></div></div><a href="/">Refresh</a></header>
  <section class="stats">${cards}</section><section class="panel"><div class="panel-head"><h2>Registered devices</h2><p>Reports every 24 hours · Overdue after 25 hours since last report</p><p>Approve only a code shown on a CYD you are setting up. Use neutral device names, not child names; leave blank and save to restore the code.</p><p>Delete removes a device record; a device that checks in again will need approval.</p></div>
  ${rows.length?'<div class="scroll"><table><thead><tr><th>DEVICE NAME / CODE</th><th>STATUS</th><th>FIRMWARE</th><th>BOARD</th><th>LAST REPORT</th><th>ACTIONS</th></tr></thead><tbody>'+tr+'</tbody></table></div>':'<div class="empty"><b>No devices registered yet</b><p>Connect the CYD to Wi-Fi. New devices request enrollment automatically; approve the matching code here.</p></div>'}</section>
  <footer>Page refreshed ${esc(iso(now))}. This dashboard stores a hashed installation token, firmware, board type, registration and check-in times. Optional administrator-provided device labels are stored here only. Devices do not send child names, learning activity, location, Wi-Fi credentials or MAC addresses. Overdue means no recent report, not necessarily a device fault.</footer></main></html>`;
}
function confirmDelete(row, formToken, challenge) {
  const code="CYD-"+row.token_hash.slice(0,12).toUpperCase();
  return `<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Delete device · CYD Kids</title><style>
  *{box-sizing:border-box}body{margin:0;background:#f3f5fa;color:#17243b;font:15px system-ui,sans-serif;line-height:1.5}main{max-width:540px;margin:60px auto;padding:28px;background:white;border:1px solid #e0e5ef;border-radius:14px}h1{font-size:23px;margin:0 0 15px}p{color:#56647a}strong{overflow-wrap:anywhere}form{display:flex;gap:10px;flex-wrap:wrap;margin-top:24px}button,a{font:inherit;font-weight:600;border:0;border-radius:8px;padding:10px 16px;text-decoration:none;cursor:pointer}button{background:#a52125;color:white}a{color:#34465d;background:#eef1f5}@media(max-width:600px){main{margin:24px 16px}}
  </style><main><h1>Delete this device?</h1><strong>${esc(row.label||code)}</strong><p>${esc(code)} · ${esc(row.state)} · Last report: ${esc(iso(row.last_seen))}</p><p>This removes the device's name, approval and last-report data from this dashboard. It does not erase the physical device. If the device checks in again, it will appear as Pending approval.</p><form action="/admin/device" method="post"><input type="hidden" name="id" value="${esc(row.token_hash)}"><input type="hidden" name="csrf" value="${esc(formToken)}"><input type="hidden" name="confirm" value="${esc(challenge)}"><button name="action" value="delete">Delete device</button><a href="/">Cancel</a></form></main></html>`;
}
async function handle(request, env) {
  const url=new URL(request.url), path=url.pathname, now=Date.now();
  if(!env.DB||typeof env.ADMIN_PASSWORD!=="string"||env.ADMIN_PASSWORD.length<24)
    return reply("Configure D1 binding DB and ADMIN_PASSWORD secret (24+ characters).",503);
  if(path==="/api/enroll"||path==="/api/checkin"){
    if(request.method!=="POST")return reply("Method not allowed",405,{"Allow":"POST"});
    const token=/^Bearer ([a-f0-9]{64})$/i.exec(request.headers.get("Authorization")||"");
    if(!token)return json({error:"unauthorized"},401);
    const key=await hash(token[1]);
    // Existing enrollment is idempotent; only the dashboard approves it.
    if(path==="/api/enroll"){
      let row=await env.DB.prepare("SELECT state FROM devices WHERE token_hash=?").bind(key).first();
      if(!row)row=await pendingEnrollment(env.DB,key,now);
      if(!row)return json({error:"pending_capacity"},429);
      return json({status:row.state,device_code:key.slice(0,12).toUpperCase()},row.state==="approved"?200:row.state==="pending"?202:403);
    }
    // Limit the report body even if the client omits Content-Length.
    if(Number(request.headers.get("Content-Length")||0)>1024)return json({error:"too_large"},413);
    let body;
    try {
      let bytes=0, chunks=[]; const reader=request.body?.getReader();
      if(!reader)return json({error:"invalid_report"},400);
      for(;;){const {done,value}=await reader.read();if(done)break;bytes+=value.length;if(bytes>1024){await reader.cancel();return json({error:"too_large"},413);}chunks.push(value);}
      const buffer=new Uint8Array(bytes);let at=0;for(const c of chunks){buffer.set(c,at);at+=c.length;}
      body=JSON.parse(new TextDecoder().decode(buffer));
    } catch{return json({error:"invalid_report"},400);}
    const fw=body?.firmware, board=body?.board??null;
    if(typeof fw!=="string"||!/^\d{1,5}\.\d{1,5}\.\d{1,5}$/.test(fw)||
       (board!==null&&!["ili9341","ili9341-battery","ili9342","st7789","st7796-4inch"].includes(board)))
      return json({error:"invalid_report"},400);
    const res=await env.DB.prepare("UPDATE devices SET firmware=?,board=?,last_seen=? WHERE token_hash=? AND state='approved'").bind(fw,board,now,key).run();
    if(res.meta.changes===1)return json({status:"ok"});
    let row=await env.DB.prepare("SELECT state FROM devices WHERE token_hash=?").bind(key).first();
    if(!row)row=await pendingEnrollment(env.DB,key,now);
    if(!row)return json({error:"pending_capacity"},429);
    // Pending is retryable by existing firmware; 401 stops its monitoring.
    if(row.state==="pending")return json({status:"pending",device_code:key.slice(0,12).toUpperCase()},202);
    if(row.state==="approved"){
      // Approval may race the initial update; retry once against approved only.
      const retry=await env.DB.prepare("UPDATE devices SET firmware=?,board=?,last_seen=? WHERE token_hash=? AND state='approved'").bind(fw,board,now,key).run();
      if(retry.meta.changes===1)return json({status:"ok"});
      return json({status:"retry"},409);
    }
    return json({error:"not_approved"},401);
  }
  if(path!=="/"&&path!=="/admin/device")return reply("Not found",404);
  if(!await admin(request,env))return reply("Authentication required",401,{"WWW-Authenticate":'Basic realm="CYD Kids monitor", charset="UTF-8"'});
  // First authenticated visit creates the empty database table.
  await ensureSchema(env.DB);
  if(path==="/admin/device"){
    if(request.method!=="POST")return reply("Method not allowed",405);
    const origin=request.headers.get("Origin");
    if((origin && origin!=="null" && origin!==url.origin) || request.headers.get("Sec-Fetch-Site")==="cross-site")
      return reply("Cross-origin request denied",403);
    const form=await request.formData(), id=form.get("id"), action=form.get("action"), proof=form.get("csrf");
    const window=csrfWindow(now);
    if(typeof proof!=="string"||!/^([a-f0-9]{64})$/.test(proof)||
       (!equal(proof,await csrf(env,url.origin,window))&&!equal(proof,await csrf(env,url.origin,window-1))))
      return reply("Form expired or invalid. Refresh the dashboard and try again.",403);
    if(typeof id!=="string"||!/^([a-f0-9]{64})$/.test(id)||!["approve","revoke","rename","delete_confirm","delete"].includes(action))return reply("Invalid action",400);
    if(action==="delete_confirm"||action==="delete"){
      const row=await env.DB.prepare("SELECT token_hash,created_at,state,last_seen,label FROM devices WHERE token_hash=?").bind(id).first();
      if(!row)return reply("Device no longer exists. Return to the dashboard.",404);
      if(action==="delete_confirm"){
        return reply(confirmDelete(row,await csrf(env,url.origin,window),await deleteProof(env,url.origin,row,window)),200,{"Content-Type":"text/html; charset=utf-8"});
      }
      const challenge=form.get("confirm");
      if(typeof challenge!=="string"||!/^([a-f0-9]{64})$/.test(challenge)||
        (!equal(challenge,await deleteProof(env,url.origin,row,window))&&!equal(challenge,await deleteProof(env,url.origin,row,window-1))))
        return reply("Delete confirmation expired or invalid. Return to the dashboard and try again.",403);
      // Bind the delete to the exact enrollment shown on the confirmation page.
      await env.DB.prepare("DELETE FROM devices WHERE token_hash=? AND created_at=?").bind(id,row.created_at).run();
    }
    else if(action==="approve")await env.DB.prepare("UPDATE devices SET state='approved' WHERE token_hash=? AND state='pending'").bind(id).run();
    else if(action==="revoke")await env.DB.prepare("UPDATE devices SET state='revoked' WHERE token_hash=? AND state!='revoked'").bind(id).run();
    else {
      const raw=form.get("label");
      if(typeof raw!=="string"||raw.length>40||/[\u0000-\u001f\u007f]/.test(raw))return reply("Invalid device name (40 characters maximum).",400);
      await env.DB.prepare("UPDATE devices SET label=? WHERE token_hash=?").bind(raw.trim()||null,id).run();
    }
    return new Response(null,{status:303,headers:{...headers,Location:"/"}});
  }
  if(request.method!=="GET")return reply("Method not allowed",405);
  const {results}=await env.DB.prepare("SELECT token_hash,state,created_at,last_seen,firmware,board,label FROM devices ORDER BY CASE state WHEN 'pending' THEN 0 WHEN 'approved' THEN 1 ELSE 2 END, COALESCE(last_seen,created_at) DESC").all();
  return reply(page(results,now,await csrf(env,url.origin,csrfWindow(now))),200,{"Content-Type":"text/html; charset=utf-8"});
}
export default {async fetch(request,env){try{return await handle(request,env);}catch{return reply("Service temporarily unavailable. Check database configuration.",503);}}};


