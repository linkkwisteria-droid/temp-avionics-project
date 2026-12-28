#pragma once
#include <Arduino.h>

// 給附近的人看的網頁。只能看，沒有任何按鈕會改變地面站或火箭。
// 發射場可能沒有網路，所以不引用外部檔案。
const char kPublicPage[] PROGMEM = R"HTML(<!doctype html><html lang="zh-Hant"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>NCKU ISP 即時遙測</title><style>
body{margin:0;background:#0b0d10;color:#d7dee6;font:16px system-ui,"Noto Sans TC",sans-serif;padding:16px;max-width:640px;margin:auto}
h1{font-size:20px;margin:0 0 4px}.s{color:#9aa5b1}#st{font-size:34px;font-weight:700;margin:12px 0 4px}
.g{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:12px 0}.g div{background:#14171b;border-radius:6px;padding:10px 12px}
.g b{display:block;font-size:26px;font-variant-numeric:tabular-nums}canvas{width:100%;height:200px;background:#14171b;border-radius:6px}
a{color:#4aa3ff}#w{color:#ffb020;min-height:1.5em}</style>
<h1>NCKU ISP 火箭即時遙測</h1><div class="s">唯讀頁面</div><div id="st">等待資料</div><div id="w" role="status"></div>
<div class="g"><div>高度<b id="h">--</b>m</div><div>最高高度<b id="mx">--</b>m</div><div>垂直速度<b id="v">--</b>m/s</div><div>訊號<b id="r">--</b>dBm</div></div>
<canvas id="c" width="1200" height="400"></canvas><p id="p" class="s"></p><p><a href="/data.csv">下載資料 CSV</a></p><script>
const N={BOOT:"開機",SELF_TEST:"自我檢查",CONFIG:"設定中",PAD:"待發射",BOOST:"推進中",COAST:"慣性爬升",DESCENT:"下降",LANDED:"已落地"},$=i=>document.getElementById(i);
async function t(){try{const d=await(await fetch("/api/live",{cache:"no-store"})).json();
if(d.state){$("st").textContent=N[d.state]||d.state;$("h").textContent=d.alt.toFixed(0);$("mx").textContent=d.max.toFixed(0);$("v").textContent=d.vel.toFixed(1);$("r").textContent=d.rssi==null?"--":d.rssi.toFixed(0);
$("w").textContent=(d.sim?"這是模擬資料，不是真實飛行。":"")+(d.age>5000?"已 "+Math.round(d.age/1000)+" 秒沒有收到資料。":"");
$("p").textContent=d.lat==null?"GPS 尚未定位":"位置 "+d.lat.toFixed(6)+", "+d.lon.toFixed(6);g(d.track)}}catch(e){$("w").textContent="和地面站的連線中斷"}setTimeout(t,1000)}
function g(a){const c=$("c"),x=c.getContext("2d"),W=c.width,H=c.height,m=Math.max(10,...a);x.clearRect(0,0,W,H);x.fillStyle="#9aa5b1";x.font="26px sans-serif";x.fillText(m.toFixed(0)+" m",10,32);
x.strokeStyle="#39d353";x.lineWidth=4;x.beginPath();a.forEach((v,i)=>x.lineTo(i/Math.max(1,a.length-1)*W,H-10-Math.max(0,v)/m*(H-60)));x.stroke()}t()</script></html>)HTML";
