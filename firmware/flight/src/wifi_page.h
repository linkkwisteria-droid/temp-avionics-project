#pragma once
#include <Arduino.h>

// 火箭 WiFi 的網頁：只有檔案清單、下載與刪除。
const char kFilesPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-Hant"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>飛行紀錄</title>
<style>
:root{color-scheme:light dark}
body{font:16px/1.5 system-ui,sans-serif;max-width:640px;margin:0 auto;padding:16px}
h1{font-size:22px;margin:0 0 4px}
#info{margin:0 0 12px}
#msg{min-height:24px;font-weight:600}
li{display:flex;align-items:center;gap:8px;padding:10px 0;border-top:1px solid #8886}
ul{list-style:none;margin:0;padding:0}
.n{flex:1;min-width:0}.n small{display:block;opacity:.75}
a,button{font:inherit;padding:10px 14px;border-radius:8px;border:1px solid #888;background:none;color:inherit;text-decoration:none;cursor:pointer}
a{background:#1457b8;border-color:#1457b8;color:#fff}
button:disabled{opacity:.4;cursor:default}
</style></head><body>
<h1>飛行紀錄</h1><p id="info">讀取中…</p>
<p id="msg" role="status"></p><ul id="list"></ul>
<p>一次下載一個檔案。先確認電腦上的檔案打得開，再刪除記憶卡上的。</p>
<p>用完後從地面站把 <b>ROCKET WIFI</b> 關掉。WiFi 開著時不能按 GO。</p>
<script>
const $=i=>document.getElementById(i);
const size=b=>b<1e6?Math.ceil(b/1e3)+' KB':(b/1e6).toFixed(1)+' MB';
async function load(){
  try{
    const d=await (await fetch('/api/files')).json();
    $('info').textContent=!d.card?'記憶卡沒有回應':
      `記憶卡 ${(d.card_mb/1024).toFixed(1)} GB，${d.files.length} 個紀錄，共 ${size(d.files.reduce((s,f)=>s+f.size,0))}`+
      (d.logging?'':'。目前沒有在記錄，刪除檔案後要重新開機');
    $('list').replaceChildren(...d.files.sort((a,b)=>b.name.localeCompare(a.name)).map(f=>{
      const li=document.createElement('li'),n=document.createElement('div'),s=document.createElement('small');
      n.className='n';n.textContent=f.name;s.textContent=size(f.size)+(f.current?'，正在記錄':'');n.append(s);
      const a=document.createElement('a');a.textContent='下載';a.href='/download?name='+f.name;
      const b=document.createElement('button');b.textContent='刪除';b.disabled=f.current;
      b.onclick=()=>del(f.name);li.append(n,a,b);return li;}));
  }catch(e){$('info').textContent='連不上火箭，請確認 WiFi 還開著，再重新整理'}
}
async function del(name){
  if(!confirm(`永久刪除 ${name}？刪除後不能復原。`))return;
  try{
    const r=await fetch('/delete?name='+name,{method:'POST',headers:{'X-Avionics':'delete'}});
    $('msg').textContent=r.ok?name+' 已刪除':r.status==409?'檔案使用中，等下載完再試':'刪除失敗';
  }catch(e){$('msg').textContent='連不上火箭，不確定有沒有刪除'}
  load();
}
load();
</script></body></html>)HTML";
