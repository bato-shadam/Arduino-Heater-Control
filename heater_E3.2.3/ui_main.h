#pragma once
#include "heater_types.h"

/* ================= UI ================= */
String commonStyle() {
  if (littleFSReady && LittleFS.exists("/style.css")) {
    File f = LittleFS.open("/style.css", "r");

    if (f) {
      String css = "<style>" + f.readString() + "</style>";
      f.close();
      return css;
    }
  }

  return R"rawliteral(
<style>
body{font-family:tahoma;background:#f2f2f2}
.box{width:360px;max-width:90%;margin:40px auto;padding:25px;
border:3px solid #000;border-radius:12px;background:#fff}
input,button{font-size:22px;padding:10px;width:100%;box-sizing:border-box}
h3{font-size:26px}
.settings{position:fixed;bottom:20px;left:20px;font-size:60px}
</style>
)rawliteral";
}

String pageMain() {
  String page;
  String bg = "";

  if (littleFSReady && LittleFS.exists("/bg.jpg")) {
    bg = "body{background:url(/bg.jpg) no-repeat center/cover fixed;} ";
  }

  page += "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  page += commonStyle();

  page += "<style>" + bg + R"rawliteral(
.container{display:flex;justify-content:center;gap:30px;margin-top:80px;flex-wrap:wrap}
.card{width:240px;max-width:75vw;height:200px;border:4px solid #000;border-radius:20px;
background:rgba(255,255,255,.9);text-align:center;font-size:32px;padding:20px;box-sizing:border-box}
.value{font-size:42px}
.version{font-size:14px;text-align:center;margin-top:20px;color:#333}
</style></head><body>
<h2 style='text-align:center'>کنترل هیتر</h2>
)rawliteral";

  page += R"rawliteral(
<div class="container">
<div class="card">🌡️<br>دما<div class="value"><span id="t">--</span>°C</div></div>
<div class="card">💧<br>رطوبت<div class="value"><span id="h">--</span>%</div></div>
</div>
<div class='version'>نسخه برنامه: E3.2.3</div>
<div class="settings"><a href="/settings">⚙️</a></div>
<script>
setInterval(()=>{
  fetch('/data')
    .then(r=>r.json())
    .then(j=>{
      document.getElementById('t').innerHTML=j.t;
      document.getElementById('h').innerHTML=j.h;
    })
    .catch(()=>{});
},2000);
</script>
</body></html>
)rawliteral";

  return page;
}

String pageSettings() {
  return "<html><head><meta charset='utf-8'>" + commonStyle() +
    "</head><body><div class='box'>"
    "<h3>WiFi</h3><form action='/save'>"
    "SSID:<input name='s' maxlength='32'><br>"
    "PASS:<input name='p' type='password' maxlength='39'><br>"
    "<input type='submit' value='ذخیره'></form><hr>"
    "<h3>Firmware</h3><form method='POST' action='/fw' enctype='multipart/form-data'>"
    "<input type='file' name='update'><input type='submit' value='بارگذاری'></form><hr>"
    "<h3>Background</h3><form method='POST' action='/bg' enctype='multipart/form-data'>"
    "<input type='file' name='bg'><input type='submit' value='بارگذاری'></form><hr>"
    "<h3>CSS</h3><form method='POST' action='/css' enctype='multipart/form-data'>"
    "<input type='file' name='css'><input type='submit' value='بارگذاری'></form><hr>"
    "<h3>GPIO & X9C</h3><form method='POST' action='/config' enctype='multipart/form-data'>"
    "<input type='file' name='config'><input type='submit' value='بارگذاری'></form><hr>"
    "<h3>Logs</h3><a href='/log'>نمایش لاگ داخلی</a><hr>"
    "<form action='/reset'><button style='background:red;color:white'>بازنشانی</button></form>"
    "<a href='/'>⬅ بازگشت</a></div></body></html>";
}
