// The Sticky's settings page. Placeholders (%NAME%) are filled in by net.cpp.
#pragma once
#if defined(ARDUINO)
#include <pgmspace.h>

static const char kSettingsPage[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>RelaxOS settings</title>
<style>
body{font:17px/1.4 system-ui,-apple-system,sans-serif;margin:0;background:#fff;color:#111}
main{max-width:520px;margin:0 auto;padding:20px}
h1{font-size:28px;margin:8px 0 2px}.status{color:#555;margin:0 0 20px}
fieldset{border:2px solid #111;border-radius:14px;margin:0 0 18px;padding:12px 16px 16px}
legend{font-weight:700;padding:0 6px}
label{display:block;font-weight:600;margin:12px 0 4px}
input,select{width:100%;box-sizing:border-box;font:inherit;padding:10px 12px;border:2px solid #111;border-radius:10px;background:#fff}
.row{display:flex;gap:10px}.row>div{flex:1}
.hint{color:#555;font-size:14px;margin:4px 0 0}
button{width:100%;font:inherit;font-weight:700;padding:14px;border:0;border-radius:12px;background:#111;color:#fff}
</style></head><body><main>
<h1>RelaxOS</h1><p class="status">%STATUS%</p>
<p><a href="/content" style="font-weight:700;color:#111">Notes, to-do lists and photos →</a></p>
<p><a href="/wall" style="font-weight:700;color:#111">Wall editor: put widgets on your walls →</a></p>
<form method="post" action="/save">
<fieldset><legend>Wi-Fi</legend>
<label for="ssid">Network</label>
<select id="ssid" name="ssid"><option value="%SSID%">%SSID%</option>%NETWORKS%</select>
<label for="ssid_manual">Or type its name</label>
<input id="ssid_manual" name="ssid_manual" autocomplete="off" placeholder="Hidden network">
<label for="password">Password</label>
<input id="password" name="password" type="password" placeholder="Leave empty to keep the saved one">
</fieldset>
<fieldset><legend>Place and time</legend>
<label for="city">City (for the weather)</label>
<input id="city" name="city" value="%CITY%">
<div class="row"><div><label for="lat">Latitude</label><input id="lat" name="lat" value="%LAT%" inputmode="decimal"></div>
<div><label for="lon">Longitude</label><input id="lon" name="lon" value="%LON%" inputmode="decimal"></div></div>
<label for="tz">Time zone</label>
<select id="tz" name="tz">
<option value="Europe/Prague|CET-1CEST,M3.5.0,M10.5.0/3">Central Europe (Prague, Berlin, Paris)</option>
<option value="Europe/London|GMT0BST,M3.5.0/1,M10.5.0">UK, Ireland, Portugal</option>
<option value="Europe/Helsinki|EET-2EEST,M3.5.0/3,M10.5.0/4">Eastern Europe (Helsinki, Kyiv)</option>
<option value="America/New_York|EST5EDT,M3.2.0,M11.1.0">US Eastern</option>
<option value="America/Chicago|CST6CDT,M3.2.0,M11.1.0">US Central</option>
<option value="America/Los_Angeles|PST8PDT,M3.2.0,M11.1.0">US Pacific</option>
<option value="UTC|UTC0">UTC</option>
</select>
<p class="hint">Now set: %TZNAME%</p>
</fieldset>
<fieldset><legend>Calendar</legend>
<label for="ics">Calendar link (ICS)</label>
<input id="ics" name="ics" value="%ICS%" placeholder="https://… .ics">
<p class="hint">Google Calendar: Settings → your calendar → “Secret address in iCal format”.</p>
</fieldset>
<fieldset><legend>Battery</legend>
<label for="sleep">Deep sleep when not used for</label>
<select id="sleep" name="sleep">
<option value="1">1 minute</option><option value="3">3 minutes</option>
<option value="5">5 minutes</option><option value="10">10 minutes</option>
<option value="30">30 minutes</option><option value="60">1 hour</option><option value="0">Never</option>
</select>
<p class="hint">Asleep, the screen keeps its picture and the battery lasts months. Press any button to wake it (it takes a few seconds).</p>
</fieldset>
<button type="submit">Save</button>
</form>
<script>
var sl="%SLEEP%";for(var o of document.getElementById('sleep').options){if(o.value==sl)o.selected=true}
var tz="%TZNAME%";for(var o of document.getElementById('tz').options){if(o.value.split('|')[0]==tz)o.selected=true}
</script>
</main></body></html>)HTML";
#endif
