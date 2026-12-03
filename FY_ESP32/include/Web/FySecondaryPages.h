#pragma once
/** @file FySecondaryPages.h
 *  @brief Vorläufige Navigationsziele für Parameter und Info (#195).
 *  @note Noch keine editierbaren Parameter; die Bedienlogik bleibt unverändert.
 */
#include <Arduino.h>
static const char FY_PARAMETERS_PAGE[] PROGMEM = R"FYPARAM(<!doctype html>
<html lang="de">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>FY UVB · Parameter</title><style>
:root{color-scheme:dark;--panel:#152b3a;--edge:#426174;--muted:#9db1c0}
*{box-sizing:border-box}
body{margin:0;background:linear-gradient(150deg,#122b3b,#091722);color:#edf5fa;font:16px/1.5 system-ui,-apple-system,Segoe UI,sans-serif}
.fy-nav{display:flex;align-items:center;gap:5px;flex-wrap:wrap;max-width:1190px;margin:0 auto;padding:12px 20px 2px}
.fy-nav a{display:inline-block;padding:9px 15px;border:1px solid transparent;border-radius:8px;color:#b9d1df;text-decoration:none;font-size:14px;font-weight:650}
.fy-nav a:hover,.fy-nav a:focus-visible{background:#234b5f;border-color:#41697a;color:#fff}
.fy-nav a[aria-current="page"]{background:#1b5367;border-color:#3a8196;color:#edfaff}
main{max-width:1190px;margin:0 auto;padding:22px 20px 35px}
h1{font-size:clamp(23px,3vw,33px);margin:0 0 15px}
section{background:var(--panel);border:1px solid var(--edge);border-radius:10px;padding:20px;max-width:760px}
p{margin:8px 0;color:var(--muted)}
section a{color:#40d4e8}
@media(max-width:650px){.fy-nav{padding:10px 10px 2px;gap:3px}.fy-nav a{padding:8px 10px;font-size:13px}main{padding:14px 10px}}
</style></head>
<body><nav class="fy-nav" aria-label="Hauptnavigation">
<a href="/">Bedienung</a>
<a href="/diagnostics">Diagnose</a>
<a href="/parameters" aria-current="page">Parameter</a>
<a href="/network">Netzwerk</a>
<a href="/info">Info</a>
</nav>
<main><h1>FY UVB · Parameter</h1><section><h2>Parameterseite</h2>
<p>Diese Seite ist im Entwicklungsbranch als Platzhalter angelegt. Die bestehenden Motor- und Gleisparameter werden hier später nach Themen mit Ist-Wert, editierbarem Wert und zentralem Speichern/Abbrechen angezeigt.</p>
<p>Noch keine Parameteränderung oder Speicherung über diese Seite möglich (Issue #195).</p></section></main>
</body></html>)FYPARAM";
static const char FY_INFO_PAGE[] PROGMEM = R"FYINFO(<!doctype html>
<html lang="de">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>FY UVB · Info</title><style>
:root{color-scheme:dark;--panel:#152b3a;--edge:#426174;--muted:#9db1c0}
*{box-sizing:border-box}
body{margin:0;background:linear-gradient(150deg,#122b3b,#091722);color:#edf5fa;font:16px/1.5 system-ui,-apple-system,Segoe UI,sans-serif}
.fy-nav{display:flex;align-items:center;gap:5px;flex-wrap:wrap;max-width:1190px;margin:0 auto;padding:12px 20px 2px}
.fy-nav a{display:inline-block;padding:9px 15px;border:1px solid transparent;border-radius:8px;color:#b9d1df;text-decoration:none;font-size:14px;font-weight:650}
.fy-nav a:hover,.fy-nav a:focus-visible{background:#234b5f;border-color:#41697a;color:#fff}
.fy-nav a[aria-current="page"]{background:#1b5367;border-color:#3a8196;color:#edfaff}
main{max-width:1190px;margin:0 auto;padding:22px 20px 35px}
h1{font-size:clamp(23px,3vw,33px);margin:0 0 15px}
section{background:var(--panel);border:1px solid var(--edge);border-radius:10px;padding:20px;max-width:760px}
p{margin:8px 0;color:var(--muted)}
section a{color:#40d4e8}
@media(max-width:650px){.fy-nav{padding:10px 10px 2px;gap:3px}.fy-nav a{padding:8px 10px;font-size:13px}main{padding:14px 10px}}
</style></head>
<body><nav class="fy-nav" aria-label="Hauptnavigation">
<a href="/">Bedienung</a>
<a href="/diagnostics">Diagnose</a>
<a href="/parameters">Parameter</a>
<a href="/network">Netzwerk</a>
<a href="/info" aria-current="page">Info</a>
</nav>
<main><h1>FY UVB · Info</h1><section><h2>FY UVB</h2>
<p>Hier entsteht unsere Info-Seite. Inhalt und Gestaltung legen wir später gemeinsam fest.</p>
<p>Bereits vorhanden: <a href="/ota">Firmware-Update (OTA)</a></p></section></main>
</body></html>)FYINFO";
