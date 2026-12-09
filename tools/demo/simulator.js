// CoopTronic-Demo: simuliert die HTTP-Schnittstelle der Klappe im Browser.
// Die Seiten (PAGES) sind das unveränderte HTML, das die Firmware ausliefert.
// Dieses Skript beantwortet nur die Anfragen, die diese Seiten stellen.
(function () {
'use strict';

// ---------- Hilfen ----------
const pad = n => String(n).padStart(2, '0');
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const MIN = 60000;
const fmt1 = v => (Math.round(v * 10) / 10).toFixed(1);
const hhmmToMin = t => { const m = /^(\d{1,2}):(\d{2})/.exec(t || ''); return m ? (+m[1]) * 60 + (+m[2]) : -1; };
const BASE_DAY = Date.UTC(2026, 5, 14); // 14.06.2026

// ---------- Zustand ----------
function freshState() {
  return {
    simMs: 7 * 60 * MIN + 42 * MIN,   // Simulationszeit seit 14.06.2026 00:00
    speed: 60,
    weather: 1, luxManual: false, luxManualVal: 400,
    luxSensorOk: true, mqttOk: true, shellyOk: true, offline: false, blockNext: false,
    theme: 'auto',
    // Hauptklappe
    doorOpen: true, motor: 'stop', motorReason: 'Lichtautomatik', motorT0: 0, motorDur: 6000, motorFrom: 100, motorTarget: 100,
    blockAt: -1, overrideUntil: 0, nightLock: false, nightLockDay: 0, forceCloseDay: -1,
    lightAboveSince: 0, lightBelowSince: 0, delayLogged: false,
    preOpenDone: false, preCloseDone: false, lastTimeOpenDay: -1, lastTimeCloseDay: -1,
    // Zweite Türe
    door2Open: false, motor2: 'stop', motor2T0: 0, motor2Dur: 5000, motor2Reason: '', d2OpenDay: -1, d2CloseDay: -1, d2BelowSince: 0,
    // Licht
    light: 'off', lightUntil: 0, manualLight: false, stall: false, stallUntil: 0, rgbRed: false, redBr: 60,
    // Einstellungen (wie im Demo-Stand der Firmware)
    openMode: 'light', closeMode: 'light', openTime: '07:00', closeTime: '21:30',
    openThr: 120, closeThr: 15, preOpen: 15, postOpen: 10, preClose: 20, postClose: 10, closeDelay: 10,
    d2OpenMode: 'time', d2CloseMode: 'light', d2OpenTime: '08:00', d2CloseTime: '21:00', d2OpenThr: 150, d2CloseThr: 10, d2CloseDelay: 5,
    stallAutoOff: true, stallMin: 30, blockadeOn: true, blockadeThr: 2.2, peak: 1.12,
    // Klima
    climSrc: 1, temp: 14.6, hum: 72, bat: 88, bmeTemp: 14.8, bmeHum: 71.5, bmePress: 1012.4,
    // Statistik und Protokoll
    statOpen: 1, statClose: 0, openSinceMs: 5 * 60 * MIN + 24 * MIN, openAccum: 0, lastStatDay: 0,
    logs: [], forms: {},
    simLuxOverride: null, simOffsetMin: 0, curve: null,
  };
}
let S = freshState();

function seedLogs() {
  S.logs = [
    '13.06.2026 05:09 – Locklicht vor Öffnung gestartet (Prognose stabil) – 64.2 lx',
    '13.06.2026 05:25 – Öffnung gestartet (Schwellen-Erfüllung)',
    '13.06.2026 05:25 – Klappe geöffnet (Lichtautomatik) – 123.8 lx',
    '13.06.2026 05:25 – Locklicht nach Öffnung gestartet – 123.8 lx',
    '13.06.2026 05:35 – Locklicht nach Öffnung beendet',
    '13.06.2026 08:00 – Klappe2 Öffnung gestartet (Zeitautomatik)',
    '13.06.2026 08:00 – Klappe2 geöffnet (Zeitautomatik)',
    '13.06.2026 18:05 – BME280 ESP-NOW Timeout',
    '13.06.2026 18:06 – ESP-NOW BME280 aktiv, MAC: 24:6F:28:A1:3C:5E',
    '13.06.2026 20:54 – Klappe2 Schließvorgang (Lichtautomatik)',
    '13.06.2026 20:54 – Klappe2 geschlossen (Lichtautomatik)',
    '13.06.2026 21:18 – Locklicht vor Schließen gestartet (Dämmerung) – 31.5 lx',
    '13.06.2026 21:31 – Lux-Schwelle erreicht – Schließverzögerung 10 min – 14.6 lx',
    '13.06.2026 21:41 – Schließvorgang gestartet (Schwellen-Erfüllung)',
    '13.06.2026 21:41 – Klappe geschlossen (Lichtautomatik) – 9.3 lx',
    '13.06.2026 21:41 – Nacht-Sperre aktiv (durch Abschluss Schließen)',
    '13.06.2026 21:41 – Locklicht nach Schließen gestartet (10 min) – 9.3 lx',
    '13.06.2026 21:51 – Locklicht nach Schließen beendet',
    '14.06.2026 03:00 – 📊 Tagesstatistik: 1× geöffnet, 1× geschlossen, offen 976 min',
    '14.06.2026 04:31 – Stalllicht AN (Auto-Aus in 30 min)',
    '14.06.2026 05:01 – Stalllicht ausgeschaltet',
    '14.06.2026 05:04 – Nacht-Sperre zurückgesetzt',
    '14.06.2026 05:08 – Locklicht vor Öffnung gestartet (Prognose stabil) – 61.0 lx',
    '14.06.2026 05:24 – Öffnung gestartet (Schwellen-Erfüllung)',
    '14.06.2026 05:24 – Klappe geöffnet (Lichtautomatik) – 121.7 lx',
    '14.06.2026 05:24 – Locklicht nach Öffnung gestartet – 121.7 lx',
    '14.06.2026 05:34 – Locklicht nach Öffnung beendet',
  ];
}

// ---------- Zeit ----------
function simDate(ms) { return new Date(BASE_DAY + ms); }
function nowParts() {
  const d = simDate(S.simMs + S.simOffsetMin * MIN);
  return { day: d.getUTCDate(), month: d.getUTCMonth() + 1, year: d.getUTCFullYear(), h: d.getUTCHours(), m: d.getUTCMinutes(), s: d.getUTCSeconds(), dayIdx: Math.floor((S.simMs + S.simOffsetMin * MIN) / (1440 * MIN)) };
}
function stamp() { const p = nowParts(); return `${pad(p.day)}.${pad(p.month)}.${p.year} ${pad(p.h)}:${pad(p.m)}`; }
function addLog(text) { S.logs.push(stamp() + ' – ' + text); if (S.logs.length > 500) S.logs.shift(); }
function addLogLux(text) { const l = currentLux(); addLog(text + (l == null ? ' – n/a lx' : ' – ' + fmt1(l) + ' lx')); }

// ---------- Helligkeit ----------
// Juni in Mitteleuropa: Sonnenaufgang ca. 05:05, Sonnenuntergang ca. 21:35.
function daylightLux(minOfDay, weather) {
  const rise = 5 * 60 + 5, set = 21 * 60 + 35;
  const night = -0.6, horizon = 1.7, noon = 4.65;
  let L;
  const ramp = (x, a, b) => clamp((x - a) / (b - a), 0, 1);
  if (minOfDay < rise - 50 || minOfDay > set + 50) L = night;
  else if (minOfDay < rise + 40) L = night + (horizon + 0.9 - night) * Math.pow(ramp(minOfDay, rise - 50, rise + 40), 1.25);
  else if (minOfDay > set - 40) L = night + (horizon + 0.9 - night) * Math.pow(ramp(minOfDay, set + 50, set - 40), 1.25);
  else { const mid = (rise + set) / 2, half = (set - rise) / 2 - 40; L = horizon + 0.9 + (noon - horizon - 0.9) * Math.sin(Math.PI / 2 * (1 - Math.abs(minOfDay - mid) / half)); }
  return Math.max(0, Math.pow(10, L) * (L > 0 ? weather : 1));
}
function currentLux() {
  if (!S.luxSensorOk) return null;
  if (S.simLuxOverride != null) return S.simLuxOverride;
  if (S.curve) { const k = clamp((S.simMs - S.curve.t0) / (S.curve.dur * MIN), 0, 1); return S.curve.start + (S.curve.end - S.curve.start) * k; }
  if (S.luxManual) return S.luxManualVal;
  const p = nowParts();
  return daylightLux(p.h * 60 + p.m + p.s / 60, S.weather);
}
const sliderToLux = v => v <= 0 ? 0 : Math.round(Math.pow(10, v / 100 * 5) * 10) / 10;   // 0 … 100 000 lx
const luxToSlider = l => l <= 1 ? 0 : clamp(Math.log10(l) / 5 * 100, 0, 100);

// ---------- Motor ----------
const WALL = () => performance.now();
function doorPct() {
  if (S.motor === 'stop') return S.doorOpen ? 100 : 0;
  const k = clamp((WALL() - S.motorT0) / S.motorDur, 0, 1);
  return Math.round(S.motorFrom + (S.motorTarget - S.motorFrom) * k);
}
function startMotor(dir, reason) {
  if (S.motor !== 'stop') return false;
  if (S.motor2 !== 'stop') { addLog(dir === 'open' ? '⚠️ Klappe1: Öffnung blockiert – Klappe 2 Motor läuft' : '⚠️ Klappe1: Schließen blockiert – Klappe 2 Motor läuft'); return false; }
  S.motorFrom = S.doorOpen ? 100 : 0;
  S.motor = dir; S.motorReason = reason; S.motorT0 = WALL();
  S.motorTarget = dir === 'open' ? 100 : 0;
  S.motorDur = 6000 * Math.abs(S.motorTarget - S.motorFrom) / 100 || 1;
  S.doorOpen = dir === 'open';           // wie in der Firmware: Zielzustand wird beim Start gesetzt
  S.blockAt = (S.blockNext && dir === 'close' && S.blockadeOn) ? 0.45 : -1;
  if (S.blockAt > 0) { S.blockNext = false; document.getElementById('fBlock').checked = false; }
  return true;
}
function stopMotor(logText) {
  if (S.motor === 'stop') return;
  S.motor = 'stop';
  if (logText) addLog(logText);
}
function isManual(r) { return /manuell|Taster|Web/.test(r || ''); }
function finishMotor() {
  const reason = S.motorReason;
  S.motor = 'stop';
  if (S.doorOpen) {
    S.statOpen++; S.openSinceMs = S.simMs;
    if (reason.includes('Licht')) addLogLux('Klappe geöffnet (' + reason + ')'); else addLog('Klappe geöffnet (' + reason + ')');
    if (!isManual(reason)) {
      S.light = 'post_open'; S.lightUntil = S.simMs + S.postOpen * MIN; S.manualLight = false;
      addLogLux('Locklicht nach Öffnung gestartet');
    } else if (S.light === 'pre_open') S.light = 'off';
  } else {
    S.statClose++; if (S.openSinceMs) { S.openAccum += S.simMs - S.openSinceMs; S.openSinceMs = 0; }
    addLogLux('Klappe geschlossen (' + reason + ')');
    if (S.openMode === 'light' && S.closeMode === 'light') { S.nightLock = true; addLog('Nacht-Sperre aktiv (durch Abschluss Schließen)'); }
    if (!isManual(reason) || S.light === 'pre_close') { S.light = 'post_close'; S.lightUntil = S.simMs + S.postClose * MIN; S.manualLight = false; addLogLux('Locklicht nach Schließen gestartet (' + S.postClose + ' min)'); }
  }
  S.preOpenDone = false; S.preCloseDone = false;
}
function blockade() {
  const amps = S.blockadeThr + 1.3;
  S.peak = Math.max(S.peak, amps);
  addLog('Blockade erkannt (' + fmt1(amps) + 'A)');
  // Firmware: kurz zurück nach oben, Klappe gilt als offen, Locklicht nach Öffnung
  S.motor = 'stop';
  S.doorOpen = true;
  S.light = 'post_open'; S.lightUntil = S.simMs + S.postOpen * MIN; S.manualLight = false;
  S.motorFrom = doorPctAt(S.blockAt); S.motorTarget = 100; S.motor = 'open'; S.motorReason = 'Blockade'; S.motorT0 = WALL(); S.motorDur = 900; S.blockAt = -1; S.blockReverse = true;
}
function doorPctAt(k) { return Math.round(S.motorFrom + (S.motorTarget - S.motorFrom) * k); }

function startMotor2(dir, reason) {
  if (S.motor2 !== 'stop' || S.motor !== 'stop') return false;
  S.motor2 = dir; S.motor2Reason = reason; S.motor2T0 = WALL(); S.door2Open = dir === 'open';
  return true;
}

// ---------- Automatik (vereinfachte Nachbildung von logic.cpp) ----------
let lastTickWall = WALL();
function tick() {
  const nowW = WALL();
  const dtWall = nowW - lastTickWall; lastTickWall = nowW;
  const dtSim = dtWall * S.speed;
  const before = nowParts();
  S.simMs += dtSim;
  const p = nowParts();
  const nowMin = p.h * 60 + p.m;
  const lux = currentLux();
  const luxOk = lux != null;

  // Motoren
  if (S.motor !== 'stop') {
    const k = (nowW - S.motorT0) / S.motorDur;
    if (S.blockAt > 0 && k >= S.blockAt) blockade();
    else if (k >= 1) {
      if (S.blockReverse) { S.blockReverse = false; S.motor = 'stop'; }
      else finishMotor();
    }
  }
  if (S.motor2 !== 'stop' && nowW - S.motor2T0 >= S.motor2Dur) {
    S.motor2 = 'stop';
    addLog('Klappe2 ' + (S.door2Open ? 'geöffnet' : 'geschlossen') + ' (' + S.motor2Reason + ')');
  }

  // Tageswechsel / 03:00
  if (before.h < 3 && p.h >= 3 || (p.dayIdx > before.dayIdx && p.h >= 3)) {
    const openMin = Math.round((S.openAccum + (S.openSinceMs ? S.simMs - S.openSinceMs : 0)) / MIN);
    if (S.statOpen || S.statClose) addLog('📊 Tagesstatistik: ' + S.statOpen + '× geöffnet, ' + S.statClose + '× geschlossen, offen ' + openMin + ' min');
    S.statOpen = 0; S.statClose = 0; S.openAccum = 0; if (S.openSinceMs) S.openSinceMs = S.simMs;
  }

  // Lichttimer
  if ((S.light === 'post_open' || S.light === 'post_close' || S.light === 'pre_open') && S.simMs >= S.lightUntil) {
    addLog(S.light === 'post_open' ? 'Locklicht nach Öffnung beendet' : S.light === 'post_close' ? 'Locklicht nach Schließen beendet' : 'Locklicht vor Öffnung beendet');
    S.light = 'off';
  }
  if (S.stall && S.stallAutoOff && S.stallUntil && S.simMs >= S.stallUntil) { S.stall = false; addLog('Stalllicht ausgeschaltet'); }

  const allowed = !S.overrideUntil || S.simMs >= S.overrideUntil;
  if (S.overrideUntil && S.simMs >= S.overrideUntil) S.overrideUntil = 0;

  // Nacht-Sperre morgens zurücksetzen
  if (S.openMode === 'light' && S.closeMode === 'light' && S.nightLock && p.h >= 4 && p.h < 15 && S.nightLockDay !== p.dayIdx) {
    S.nightLock = false; S.nightLockDay = p.dayIdx; addLog('Nacht-Sperre zurückgesetzt');
  }

  const useLightOpen = S.openMode === 'light' && luxOk;
  const useLightClose = S.closeMode === 'light' && luxOk;
  const fallbackOpen = S.openMode === 'light' && !luxOk;
  const fallbackClose = S.closeMode === 'light' && !luxOk;

  if (allowed && S.motor === 'stop') {
    // ---- Öffnen ----
    if (!S.doorOpen && !S.nightLock) {
      if (useLightOpen && p.h >= 4 && p.h <= 14) {
        if (!S.preOpenDone && S.preOpen > 0 && lux >= S.openThr * 0.35 && lux < S.openThr) {
          S.preOpenDone = true; S.light = 'pre_open'; S.lightUntil = S.simMs + 45 * MIN; S.manualLight = false;
          addLogLux('Locklicht vor Öffnung gestartet (Prognose stabil)');
        }
        if (lux >= S.openThr) {
          if (!S.lightAboveSince) S.lightAboveSince = S.simMs;
          if (S.simMs - S.lightAboveSince >= 30000) { S.lightAboveSince = 0; addLog('Öffnung gestartet (Schwellen-Erfüllung)'); startMotor('open', 'Lichtautomatik'); }
        } else if (lux < S.openThr - 10) S.lightAboveSince = 0;
      } else if (S.openMode === 'time' || fallbackOpen) {
        const om = hhmmToMin(S.openTime);
        let diff = om - nowMin; if (diff < 0) diff += 1440;
        if (S.openMode === 'time' && !S.preOpenDone && S.preOpen > 0 && diff > 0 && diff <= S.preOpen) {
          S.preOpenDone = true; S.light = 'pre_open'; S.lightUntil = S.simMs + S.preOpen * MIN + MIN; S.manualLight = false; addLog('Locklicht vor Öffnung (Zeitmodus)');
        }
        if (nowMin >= om && nowMin < om + 60 && S.lastTimeOpenDay !== p.dayIdx) {
          S.lastTimeOpenDay = p.dayIdx;
          const reason = fallbackOpen ? 'Zeit-Fallback' : 'Zeitautomatik';
          addLog('Öffnung gestartet (' + reason + ')'); startMotor('open', reason);
        }
      }
    }
    // ---- Schließen ----
    else if (S.doorOpen) {
      const inCloseWindow = p.h >= 15 && p.h <= 23;
      if (useLightClose && inCloseWindow) {
        if (!S.preCloseDone && S.preClose > 0 && lux <= S.closeThr + 20) {
          S.preCloseDone = true; S.light = 'pre_close'; S.lightUntil = S.simMs + 180 * MIN; S.manualLight = false;
          addLogLux('Locklicht vor Schließen gestartet (Dämmerung)');
        }
        if (lux <= S.closeThr) {
          if (!S.lightBelowSince) { S.lightBelowSince = S.simMs; S.delayLogged = false; }
          if (S.closeDelay > 0 && !S.delayLogged) { S.delayLogged = true; addLogLux('Lux-Schwelle erreicht – Schließverzögerung ' + S.closeDelay + ' min'); }
          if (S.simMs - S.lightBelowSince >= 30000 + S.closeDelay * MIN) { S.lightBelowSince = 0; addLog('Schließvorgang gestartet (Schwellen-Erfüllung)'); startMotor('close', 'Lichtautomatik'); }
        } else if (lux > S.closeThr + 10) S.lightBelowSince = 0;
      } else if (S.closeMode === 'time' || fallbackClose) {
        const cm = hhmmToMin(S.closeTime);
        let diff = cm - nowMin; if (diff < 0) diff += 1440;
        if (S.closeMode === 'time' && !S.preCloseDone && S.preClose > 0 && diff > 0 && diff <= S.preClose) {
          S.preCloseDone = true; S.light = 'pre_close'; S.lightUntil = S.simMs + S.preClose * MIN + MIN; S.manualLight = false; addLog('Locklicht vor Schließen (Zeitmodus)');
        }
        if (nowMin >= cm && nowMin < cm + 60 && S.lastTimeCloseDay !== p.dayIdx) {
          S.lastTimeCloseDay = p.dayIdx;
          const reason = fallbackClose ? 'Zeit-Fallback' : 'Zeitautomatik';
          addLog('Schließvorgang gestartet (' + reason + ')'); startMotor('close', reason);
        }
      }
      // Notschluss-Sicherheitsnetz
      if (S.motor === 'stop' && S.doorOpen && (p.h >= 23 || p.h < 3) && S.forceCloseDay !== p.dayIdx) {
        S.forceCloseDay = p.dayIdx;
        addLog('🔒 Notschluss – Klappe war nach 23 Uhr noch offen (Sicherheitsnetz)'); startMotor('close', 'Notschluss 23 Uhr');
      }
    }
  }

  // ---- Zweite Türe (ohne Licht) ----
  if (S.motor2 === 'stop' && S.motor === 'stop') {
    if (!S.door2Open) {
      if (S.d2OpenMode === 'time') {
        const om = hhmmToMin(S.d2OpenTime);
        if (nowMin >= om && nowMin < om + 60 && S.d2OpenDay !== p.dayIdx) { S.d2OpenDay = p.dayIdx; addLog('Klappe2 Öffnung gestartet (Zeitautomatik)'); startMotor2('open', 'Zeitautomatik'); }
      } else if (luxOk && lux >= S.d2OpenThr && p.h >= 4 && p.h <= 14 && S.d2OpenDay !== p.dayIdx) { S.d2OpenDay = p.dayIdx; addLog('Klappe2 Öffnung (Lichtautomatik)'); startMotor2('open', 'Lichtautomatik'); }
    } else {
      if (S.d2CloseMode === 'time') {
        const cm = hhmmToMin(S.d2CloseTime);
        if (nowMin >= cm && nowMin < cm + 60 && S.d2CloseDay !== p.dayIdx) { S.d2CloseDay = p.dayIdx; addLog('Klappe2 Schließvorgang (Zeitautomatik)'); startMotor2('close', 'Zeitautomatik'); }
      } else if (luxOk && p.h >= 15 && lux <= S.d2CloseThr) {
        if (!S.d2BelowSince) S.d2BelowSince = S.simMs;
        if (S.simMs - S.d2BelowSince >= 30000 + S.d2CloseDelay * MIN && S.d2CloseDay !== p.dayIdx) { S.d2CloseDay = p.dayIdx; S.d2BelowSince = 0; addLog('Klappe2 Schließvorgang (Lichtautomatik)'); startMotor2('close', 'Lichtautomatik'); }
      } else S.d2BelowSince = 0;
    }
  }
  updatePanel();
}

// ---------- Antworten der Klappe ----------
function statusJson() {
  const p = nowParts();
  const lux = currentLux();
  const moving = S.motor !== 'stop';
  const doc = {};
  doc.time = `${pad(p.h)}:${pad(p.m)}:${pad(p.s)}`;
  doc.date = `${p.day}.${p.month}.${p.year}`;
  doc.door = S.doorOpen ? 'Offen' : 'Geschlossen';
  doc.moving = moving ? '1' : '0';
  doc.doorBool = S.doorOpen ? '1' : '0';
  let pct = S.doorOpen ? 100 : 0;
  if (moving) pct = S.motor === 'open' ? clamp(doorPct(), 0, 99) : clamp(doorPct(), 1, 100);
  doc.doorPct = pct;
  doc.automatik = S.openMode === 'light' && S.closeMode === 'light' ? '🌞 Lichtautomatik aktiv' : S.openMode === 'time' && S.closeMode === 'time' ? '⏰ Zeitautomatik aktiv' : '🔁 Mischbetrieb';
  doc.closeWindowActive = p.h >= 15 && p.h <= 23; doc.closeWindowStart = 15; doc.closeWindowEnd = 23;
  doc.overrideSec = S.overrideUntil && S.overrideUntil > S.simMs ? Math.floor((S.overrideUntil - S.simMs) / 1000) : 0;
  doc.next = !S.doorOpen
    ? (S.openMode === 'time' ? 'Öffnet um ' + S.openTime : 'Öffnet automatisch bei zunehmendem Licht (≈ ' + S.openThr + ' lx)')
    : (S.closeMode === 'time' ? 'Schließt um ' + S.closeTime : 'Schließt automatisch bei abnehmendem Licht (≈ ' + S.closeThr + ' lx)');
  doc.light = lux != null ? fmt1(lux) + ' lx' : 'n/a';
  doc.lightFallback = (lux == null && (S.openMode === 'light' || S.closeMode === 'light')) ? '1' : '0';
  const lightOn = S.light !== 'off' || S.manualLight;
  doc.lightState = lightOn ? 'An' : 'Aus';
  doc.lightRemainSec = (lightOn && !S.manualLight && S.light !== 'pre_close' && S.lightUntil > S.simMs) ? Math.floor((S.lightUntil - S.simMs) / 1000) : (S.light === 'pre_close' ? Math.floor((S.lightUntil - S.simMs) / 1000) : 0);
  doc.lightPhase = { pre_open: 'vor Öffnung', post_open: 'nach Öffnung', pre_close: 'vor Schließen', post_close: 'nach Schließen' }[S.light] || '';
  doc.stallLight = S.stall ? 'An' : 'Aus';
  doc.manualLight = S.manualLight ? '1' : '0';
  doc.learning = 'nein';
  doc.fw = FW;
  doc.sysError = (!S.luxSensorOk || !S.mqttOk) ? '1' : '0';
  doc.statOpen = S.statOpen; doc.statClose = S.statClose;
  doc.statDuration = Math.round((S.openAccum + (S.openSinceMs ? S.simMs - S.openSinceMs : 0)) / MIN) + ' min';
  doc.rgbred = S.rgbRed ? 'An' : 'Aus';
  doc.door2 = S.door2Open ? 'Offen' : 'Geschlossen';
  doc.moving2 = S.motor2 !== 'stop' ? '1' : '0';
  doc.door2Bool = S.door2Open ? '1' : '0';
  doc.climateSource = S.climSrc; doc.climateMqtt = S.mqttOk;
  if (S.climSrc === 1) {
    doc.climateSeen = true;
    const age = S.shellyOk && S.mqttOk ? 42 : 1260;
    doc.climateAge = age; doc.climateFresh = age < 300;
    doc.climateTemp = S.temp; doc.climateHumidity = S.hum; doc.climateBattery = S.bat; doc.climateRssi = -71;
  }
  doc.bmeOk = S.climSrc !== 2;
  if (doc.bmeOk) { doc.bmeTemp = fmt1(S.climSrc === 0 ? S.temp : S.bmeTemp); doc.bmeHumidity = fmt1(S.climSrc === 0 ? S.hum : S.bmeHum); doc.bmePressure = fmt1(S.bmePress); }
  doc.recentLogs = S.logs.slice(-4).reverse();
  return doc;
}

function parseBody(opts) {
  const out = {};
  const b = opts && opts.body;
  if (!b) return out;
  if (typeof b === 'string') { new URLSearchParams(b).forEach((v, k) => out[k] = v); return out; }
  if (typeof b.forEach === 'function') { b.forEach((v, k) => { out[k] = typeof v === 'string' ? v : (v && v.name) || ''; }); }
  return out;
}

const T = (body, status = 200) => ({ status, body: String(body), type: 'text/plain; charset=utf-8' });
const J = (obj, status = 200) => ({ status, body: JSON.stringify(obj), type: 'application/json' });
const REDIRECT = to => ({ status: 303, redirect: to });

function api(method, path, q, f) {
  const p = nowParts();
  switch (path) {
    case '/status': return J(statusJson());
    case '/mini': return T('OK');
    // ---- Hauptklappe ----
    case '/door': {
      const action = q.get('action');
      if (action) {
        if ((action === 'stop' && S.motor === 'stop') || (action === 'open' && S.motor === 'stop' && S.doorOpen) || (action === 'close' && S.motor === 'stop' && !S.doorOpen)) return T('Keine Aktion erforderlich');
        if (action !== 'stop' && S.motor !== 'stop') return T('Motor laeuft bereits', 409);
      }
      if (S.motor !== 'stop') { S.motor = 'stop'; S.motorReason = 'Stop/Manuell'; addLog('Motor gestoppt'); return T('STOP'); }
      if (S.motor2 !== 'stop') return T('Klappe 2 Motor läuft', 409);
      if (S.doorOpen) { startMotor('close', 'manuell/Web (Toggle)'); S.preOpenDone = false; S.overrideUntil = S.simMs + 5 * MIN; addLog('Schließvorgang gestartet (Toggle)'); return T('Closing'); }
      startMotor('open', 'manuell/Web (Toggle)'); S.preOpenDone = false; S.preCloseDone = false; S.overrideUntil = S.simMs + 15 * MIN; S.nightLock = false;
      addLog('Öffnung gestartet (Toggle) – Automatik pausiert 15 min'); return T('Opening');
    }
    case '/open': if (S.doorOpen) return T('Already open'); if (S.motor !== 'stop') return T('Motor running'); startMotor('open', 'manuell/Web'); S.overrideUntil = S.simMs + 5 * MIN; return T('Opening');
    case '/close': if (!S.doorOpen) return T('Already closed'); if (S.motor !== 'stop') return T('Motor running'); startMotor('close', 'manuell/Web'); S.overrideUntil = S.simMs + 5 * MIN; return T('Closing');
    case '/clear-override': S.overrideUntil = 0; return T('OK');
    case '/motor/up': if (S.motor === 'stop') startMotor('open', 'Service'); return T('OK');
    case '/motor/down': if (S.motor === 'stop') startMotor('close', 'Service'); return T('OK');
    case '/motor/stop': S.motor = 'stop'; return T('OK');
    case '/calib-status': return J({ open: 14200, close: 13800 });
    case '/learn-status': return J({ active: false, phase: 1 });
    case '/learn': case '/learn-start':
      if (S.motor !== 'stop') return T('Motor running', 409);
      addLog('Einlernen gestartet – fahre Richtung OPEN'); startMotor('open', 'Einlernen'); return T('Learning started');
    // ---- Zweite Türe ----
    case '/door2':
      if (S.motor2 !== 'stop') { S.motor2 = 'stop'; addLog('Klappe2 Motor gestoppt'); return T('STOP'); }
      if (S.motor !== 'stop') return T('Anderer Motor läuft', 409);
      if (S.door2Open) { startMotor2('close', 'manuell/Web'); addLog('Klappe2 Schließvorgang (Web)'); return T('Closing2'); }
      startMotor2('open', 'manuell/Web'); addLog('Klappe2 Öffnung (Web)'); return T('Opening2');
    case '/motor2/up': case '/motor2/down': return (S.motor !== 'stop' || S.motor2 !== 'stop') ? T('Gesperrt', 503) : T('OK');
    case '/motor2/stop': return T('OK');
    case '/save-door2-open': S.d2OpenMode = f.openMode || S.d2OpenMode; S.d2OpenTime = f.openTime || S.d2OpenTime; S.d2OpenThr = +f.openLightThreshold || S.d2OpenThr; addLog('Klappe2 Öffnungs-Einstellungen gespeichert'); return T('OK');
    case '/save-door2-close': S.d2CloseMode = f.closeMode || S.d2CloseMode; S.d2CloseTime = f.closeTime || S.d2CloseTime; S.d2CloseThr = +f.closeLightThreshold || S.d2CloseThr; S.d2CloseDelay = +f.closeDelayMin || 0; addLog('Klappe2 Schließ-Einstellungen gespeichert'); return T('OK');
    case '/set-door2-limit-switches': addLog('Klappe2 Endschalter ' + (f.enabled === '1' ? 'aktiviert' : 'deaktiviert')); return T('OK');
    case '/save-door2-calib': { let ms = +f.ms; if (ms < 500 || ms > 60000) ms = 6000; addLog('Klappe2 ' + f.dir + ' kalibriert: ' + ms + ' ms'); return T('OK'); }
    case '/save-door2-calib-manual': addLog('Klappe2 manuell kalibriert: open=' + f.open + ' close=' + f.close + ' ms'); return T('OK');
    case '/save-door2-blockade': addLog('Klappe2 Blockade-Schwelle: ' + fmt1(+f.threshold || 2) + ' A'); return T('OK');
    // ---- Einstellungen Hauptklappe ----
    case '/save-open': {
      const mode = f.openMode, thr = +f.openLightThreshold;
      if (mode === 'light' && S.closeMode === 'light' && thr <= S.closeThr) return T('Fehler: Öffnen-Lux muss größer sein als Schließen-Lux!', 400);
      S.openMode = mode; S.openTime = f.openTime; S.openThr = thr; S.preOpen = +f.lampPreOpen; S.postOpen = +f.lampPostOpen;
      addLog('Öffnungs-Einstellungen gespeichert'); return T('OK');
    }
    case '/save-close': {
      const mode = f.closeMode, thr = +f.closeLightThreshold;
      if (mode === 'light' && S.openMode === 'light' && S.openThr <= thr) return T('Fehler: Öffnen-Lux muss größer sein als Schließen-Lux!', 400);
      S.closeMode = mode; S.closeTime = f.closeTime; S.closeThr = thr; S.preClose = +f.lampPreClose; S.postClose = +f.lampPostClose; S.closeDelay = clamp(+f.closeDelayMin || 0, 0, 45);
      addLog('Schließ-Einstellungen gespeichert'); return T('OK');
    }
    case '/set-limit-switches': addLog('Endschalter ' + (f.enabled === '1' ? 'aktiviert' : 'deaktiviert')); return T('OK');
    // ---- Licht ----
    case '/light':
      if (S.manualLight) { S.manualLight = false; S.light = 'off'; addLog('Locklicht manuell AUS'); return T('OFF'); }
      S.manualLight = true; S.light = 'off'; addLog('Locklicht manuell AN'); return T('ON');
    case '/stalllight': toggleStall(); return T(S.stall ? 'ON' : 'OFF');
    case '/rgbred': S.rgbRed = !S.rgbRed; addLog(S.rgbRed ? '🔴 Rotlicht EIN' : '🔴 Rotlicht AUS'); return T(S.rgbRed ? 'ON' : 'OFF');
    case '/red-brightness': S.redBr = clamp(+f.v || 1, 1, 255); return T('OK');
    case '/live-rgb': return T('OK');
    case '/save-rgb': return T('OK');
    case '/save-stalllight': S.stallAutoOff = f.autooff === '1'; S.stallMin = clamp(+f.minutes || 30, 1, 120); return T('OK');
    // ---- Blockade ----
    case '/save-blockade': S.blockadeOn = f.enabled === '1'; S.blockadeThr = clamp(+f.threshold || 2, 0.5, 10); addLog('Blockade: ' + (S.blockadeOn ? 'aktiv' : 'deaktiviert') + ', Schwelle=' + fmt1(S.blockadeThr) + 'A'); return T('OK');
    case '/blockade-all': {
      const live = S.motor !== 'stop' ? (0.85 + Math.random() * 0.25) : (0.03 + Math.random() * 0.04);
      if (S.motor !== 'stop') S.peak = Math.max(S.peak, live);
      return J({ live: live.toFixed(2), peak: S.peak.toFixed(2), base: '0.06' });
    }
    case '/blockade-live': return T((S.motor !== 'stop' ? 0.9 : 0.05).toFixed(2));
    case '/blockade-peak': return T(S.peak.toFixed(2));
    case '/blockade-baseline': return T('0.06');
    case '/blockade-peak-reset': S.peak = 0; return T('OK');
    // ---- Klima ----
    case '/climate-scan':
      if (method === 'POST') { S.scanAt = WALL(); return T('OK'); }
      return J({ scanning: !!S.scanAt && WALL() - S.scanAt < 6000, mqtt: S.mqttOk, devices: S.scanAt && S.mqttOk ? [
        { mac: '7c:c6:b6:72:48:07', temp: S.temp, humidity: S.hum },
        ...(WALL() - S.scanAt > 2500 ? [{ mac: '38:39:8f:a0:11:5d', temp: 19.4, humidity: 55 }] : []) ] : [] });
    case '/save-climate': {
      const src = f.source;
      if (!['0', '1', '2'].includes(src) || !/^([0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}$/.test(f.mac || '') || +f.timeout < 180 || +f.timeout > 900) return T('Ungültige Einstellungen oder Speicherfehler', 400);
      S.climSrc = +src; document.getElementById('climSel').value = src; return REDIRECT('/climate');
    }
    // ---- ESP-NOW ----
    case '/bme-mac': return T('A0:B7:65:1C:2E:90|6');
    case '/espnow-status': return J({ bmeEnabled: true, bmeOk: S.climSrc !== 2, bmeLastSeen: 'vor 23 s', bmeSenderMac: '24:6F:28:A1:3C:5E', relayEnabled: true, relayMac: '34:85:18:07:B2:4C', relayOnline: true, relayLastSeen: 'vor 8 s' });
    case '/save-bme-source': case '/save-relay': return T('OK');
    // ---- MQTT / Telegram ----
    case '/save-mqtt': return REDIRECT('/mqtt');
    case '/mqtt-test': return T(S.mqttOk ? 'OK' : 'FAIL');
    case '/save-telegram':
      addLog('Telegram ' + (f.enabled ? 'aktiviert' : 'deaktiviert'));
      if (f.nNight) addLog('Nacht-Alarm aktiv um ' + (+f.nh) + ':' + pad(+f.nm));
      return REDIRECT('/telegram');
    case '/telegram-test': return T('OK');
    // ---- System ----
    case '/systemtest-status': {
      const lux = currentLux();
      return J({ wifi: true, rssi: -58, mqtt: S.mqttOk, lux: lux == null ? -1 : lux, bhOk: lux != null, rtcOk: 1, rtcStatus: 'OK', bmeOk: S.climSrc !== 2, bmeTemp: fmt1(S.bmeTemp), bmeHumidity: fmt1(S.bmeHum), bmePressure: fmt1(S.bmePress), heap: 214632, uptime: 11820, useLimitSwitches: false });
    }
    case '/systemtest-motor': return T('OK');
    case '/set-theme': if (['dark', 'light', 'auto'].includes(f.theme)) S.theme = f.theme; return T('OK');
    case '/reset': return T('Restarting');
    case '/log/clear': S.logs = []; addLog('Logbuch manuell gelöscht'); return T('OK');
    // ---- Simulation (Seite der Firmware) ----
    case '/simulation-status': {
      const lux = currentLux();
      const sim = nowParts();
      return J({ simTime: pad(sim.h) + ':' + pad(sim.m), simDate: pad(sim.day) + '.' + pad(sim.month) + '.' + sim.year, simActive: S.simOffsetMin !== 0,
        offsetH: Math.trunc(S.simOffsetMin / 60), offsetM: S.simOffsetMin % 60, realHour: Math.floor((S.simMs / MIN) % 1440 / 60), realMin: Math.floor((S.simMs / MIN) % 60),
        lux: lux == null ? -1 : Math.round(lux * 10) / 10, luxOverride: S.simLuxOverride != null, luxOverrideVal: S.simLuxOverride || 0,
        curveActive: !!S.curve, curveLux: S.curve ? Math.round(currentLux()) : 0, curveElapsed: S.curve ? (S.simMs - S.curve.t0) / 1000 : 0, curveDuration: S.curve ? S.curve.dur * 60 : 1200,
        door: S.doorOpen ? 'Offen' : 'Geschlossen', lightState: (S.light !== 'off' || S.manualLight) ? 'An' : 'Aus',
        automatik: S.openMode === 'light' && S.closeMode === 'light' ? 'Lichtautomatik' : S.openMode === 'time' && S.closeMode === 'time' ? 'Zeitautomatik' : 'Mischbetrieb' });
    }
    case '/simulation-set': {
      const h = parseInt(q.get('h')) || 0, m = parseInt(q.get('m')) || 0;
      S.simOffsetMin = h * 60 + m;
      addLog(h === 0 && m === 0 ? '🕐 Simulations-Offset zurückgesetzt' : '🕐 Simulations-Offset: ' + h + 'h ' + m + 'min');
      return T('OK');
    }
    case '/simulation-lux':
      if (q.get('action') === 'set') { const v = clamp(parseFloat(q.get('lux')) || 0, 0, 120000); S.simLuxOverride = v; addLog('💡 Sim-Lux: ' + fmt1(v) + ' lx'); }
      else { S.simLuxOverride = null; addLog('💡 Sim-Lux deaktiviert'); }
      return T('OK');
    case '/test/forecast/start':
      S.curve = { start: parseFloat(q.get('start')) || 300, end: parseFloat(q.get('end')) || 0, dur: parseFloat(q.get('dur')) || 20, t0: S.simMs };
      S.overrideUntil = 0;
      addLog('TEST: Lux-Kurve ' + Math.round(S.curve.start) + '→' + Math.round(S.curve.end) + ' lx über ' + Math.round(S.curve.dur) + ' min');
      return T('Prognose-Test gestartet');
    case '/test/forecast/stop': S.curve = null; addLog('TEST: Prognose-Test beendet'); return T('Prognose-Test beendet');
  }
  return null;
}

function toggleStall(src) {
  if (S.stall) { S.stall = false; addLog('Stalllicht ausgeschaltet'); return; }
  S.stall = true; S.stallUntil = S.stallAutoOff ? S.simMs + S.stallMin * MIN : 0;
  addLog(S.stallAutoOff ? 'Stalllicht AN (Auto-Aus in ' + S.stallMin + ' min)' : 'Stalllicht AN (Dauerbetrieb)');
}

// ---------- Seiten ausliefern ----------
const PAGE_OF = { '/': 'index', '/settings': 'settings', '/door2-settings': 'door2-settings', '/climate': 'climate', '/advanced': 'advanced',
  '/espnow': 'espnow', '/rgb': 'rgb', '/fw': 'fw', '/blockade': 'blockade', '/systemtest': 'systemtest', '/mqtt': 'mqtt', '/telegram': 'telegram',
  '/calibration': 'calibration', '/learn-page': 'learn-page', '/log': 'log', '/simulation': 'simulation' };

function esc(s) { return String(s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])); }
function logLevel(m) {
  const l = m.toLowerCase();
  if (m.includes('❌') || l.includes('blockade erkannt (') || l.includes('blockade klappe2 (')) return 'error';
  if (m.includes('⚠') || l.includes('warn') || l.includes('bme280 esp-now timeout')) return 'warn';
  if (l.includes('error') || l.includes('fehler')) return 'error';
  return 'info';
}
function renderLogItems() {
  let out = '';
  for (let i = S.logs.length - 1; i >= 0; i--) {
    const e = S.logs[i], sep = e.indexOf(' – ');
    const stamp = sep > 0 ? e.slice(0, sep) : '', msg = sep > 0 ? e.slice(sep + 3) : e, lvl = logLevel(msg);
    out += "<div class='log-item' data-level='" + lvl + "'><time>" + esc(stamp) + "</time><span class='log-dot' aria-hidden='true'></span><div>" +
      (lvl === 'warn' ? "<span class='log-kind'>Warnung</span>" : lvl === 'error' ? "<span class='log-kind'>Fehler</span>" : '') +
      "<div class='log-message'>" + esc(msg) + '</div></div></div>';
  }
  return out;
}

const SHIM = `<script>(function(){
var D=parent.__coopDemo;
window.fetch=function(u,o){return D.fetch(window,u,o);};
window.__demoLoc={set href(v){D.navigate(v);},get href(){return location.href;},reload:function(){D.reload();}};
function FakeXHR(){this.upload={};this.status=0;}
FakeXHR.prototype.open=function(m,u){this._u=u;};
FakeXHR.prototype.setRequestHeader=function(){};
FakeXHR.prototype.send=function(){var x=this,p=0;var t=setInterval(function(){p+=10;if(x.upload.onprogress)x.upload.onprogress({lengthComputable:true,loaded:p,total:100});if(p>=100){clearInterval(t);x.status=200;x.responseText='Update erfolgreich';if(x.onload)x.onload();}},180);};
window.XMLHttpRequest=FakeXHR;
document.addEventListener('click',function(e){var a=e.target.closest&&e.target.closest('a[href]');if(!a)return;var h=a.getAttribute('href');if(!h||h.charAt(0)!=='/')return;e.preventDefault();e.stopImmediatePropagation();D.navigate(h);},true);
document.addEventListener('submit',function(e){var f=e.target;var act=f.getAttribute('action');if(!act||act.charAt(0)!=='/')return;e.preventDefault();e.stopImmediatePropagation();D.submit(window,f);},true);
document.addEventListener('DOMContentLoaded',function(){D.restore(window);});
})();<\/script>`;

const ICON_PATHS = ['/icon192', '/icon-192.png', '/icon512', '/icon-512.png', '/apple-touch-icon.png'];
function buildPage(path) {
  let h = PAGES[PAGE_OF[path]];
  h = h.replace('<head>', '<head>' + SHIM);
  h = h.replace(/data-theme="[a-z]*"/, 'data-theme="' + S.theme + '"');
  for (const ip of ICON_PATHS) h = h.split('"' + ip + '"').join('"' + ICON + '"');
  h = h.replace(/\blocation\.href\s*=/g, '__demoLoc.href=').replace(/\blocation\.reload\(\)/g, '__demoLoc.reload()');
  if (path === '/log') {
    const a = h.indexOf('id="logList">'), b = h.indexOf('<div class="log-empty"');
    if (a > 0 && b > a) h = h.slice(0, a + 13) + '\n' + renderLogItems() + '\n    ' + h.slice(b);
  }
  if (path === '/systemtest') {
    h = h.replace('<span class="label">Türposition</span> <span>Offen</span>', '<span class="label">Türposition</span> <span>' + (S.doorOpen ? 'Offen' : 'Geschlossen') + '</span>');
    if (!S.mqttOk) h = h.replace('<span id="mqttStatus">Verbunden</span>', '<span id="mqttStatus">Getrennt</span>').replace('s="Verbunden"', 's="Getrennt"');
  }
  return h;
}

// ---------- Brücke zum iframe ----------
const frame = document.getElementById('app');
const hist = [];
let current = '/';
function setUrl() { document.getElementById('urlText').textContent = '192.168.178.42' + current; document.getElementById('backBtn').disabled = hist.length === 0; }
function show(path, push, keepOnline) {
  const clean = path.split('?')[0].split('#')[0] || '/';
  if (clean === '/log/download') { downloadLog(); return; }
  if (!PAGE_OF[clean]) { console.warn('Demo: keine Seite für', path); return; }
  if (S.offline && !keepOnline) { if (push && current !== clean) hist.push(current); frame.srcdoc = offlinePage(); current = clean; setUrl(); return; }
  if (push && current !== clean) hist.push(current);
  current = clean;
  frame.srcdoc = buildPage(clean);
  setUrl();
}
function offlinePage() {
  return '<!DOCTYPE html><html lang="de"><body style="font:15px system-ui;margin:0;padding:40px 24px;color:#5b5b5b;background:#f2f2f2"><h2 style="font-size:20px;color:#333">Diese Website ist nicht erreichbar</h2><p>192.168.178.42 hat zu lange gebraucht, um zu antworten.</p><p style="font-size:13px">In der Demo: Haken bei „Klappe nicht erreichbar (WLAN weg)“ entfernen.</p></body></html>';
}
function downloadLog() {
  const blob = new Blob([S.logs.join('\n') + '\n'], { type: 'text/plain' });
  const a = document.createElement('a'); a.href = URL.createObjectURL(blob); a.download = 'logbuch-demo.txt'; a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 2000);
}

function snapshotForm(win) {
  const doc = win.document, snap = {};
  doc.querySelectorAll('input,select,textarea').forEach(el => {
    const key = el.id ? '#' + el.id : el.name ? '@' + el.name + (el.form && el.form.id ? '@' + el.form.id : '') : null;
    if (!key || el.type === 'file' || el.type === 'password' && !el.value) return;
    snap[key] = (el.type === 'checkbox' || el.type === 'radio') ? !!el.checked : el.value;
  });
  S.forms[current] = Object.assign(S.forms[current] || {}, snap);
}

window.__coopDemo = {
  fetch(win, url, opts) {
    opts = opts || {};
    const method = (opts.method || 'GET').toUpperCase();
    const u = new URL(String(url), 'http://192.168.178.42');
    const R = win.Response;
    if (S.offline) return new Promise((_, rej) => setTimeout(() => rej(new TypeError('Failed to fetch')), 900));
    if (method === 'GET' && PAGE_OF[u.pathname]) return Promise.resolve(new R(buildPage(u.pathname), { status: 200, headers: { 'Content-Type': 'text/html' } }));
    const f = parseBody(opts);
    if (method === 'POST' && u.pathname !== '/reset' && u.pathname !== '/mqtt-test' && u.pathname !== '/telegram-test' && u.pathname !== '/climate-scan') { try { snapshotForm(win); } catch (e) {} }
    let r = null;
    try { r = api(method, u.pathname, u.searchParams, f); } catch (e) { console.error(e); r = T('Demo-Fehler: ' + e.message, 500); }
    if (!r) { console.warn('Demo: unbekannter Endpunkt', method, u.pathname); r = T('Not found', 404); }
    tick();
    if (r.redirect) { setTimeout(() => show(r.redirect, false), 0); r = T(''); }
    return new Promise(res => setTimeout(() => res(new R(r.body, { status: r.status, headers: { 'Content-Type': r.type } })), 60 + Math.random() * 90));
  },
  navigate(href) { show(href, true); },
  reload() { show(current, false); },
  submit(win, form) {
    const fd = new win.FormData(form);
    try { snapshotForm(win); } catch (e) {}
    const act = form.getAttribute('action');
    const r = api('POST', act, new URLSearchParams(), Object.fromEntries([...fd.entries()]));
    tick();
    if (r && r.redirect) show(r.redirect, false);
    else if (r) { win.alert(r.body); }
  },
  restore(win) {
    const snap = S.forms[current]; if (!snap) return;
    const doc = win.document;
    Object.entries(snap).forEach(([key, val]) => {
      let el = null;
      if (key[0] === '#') el = doc.getElementById(key.slice(1));
      else { const [, name, formId] = key.split('@'); el = formId ? doc.querySelector('#' + CSS.escape(formId) + ' [name="' + name + '"]') : doc.querySelector('[name="' + name + '"]'); }
      if (!el) return;
      if (typeof val === 'boolean') el.checked = val; else el.value = val;
    });
    ['toggleOpen', 'toggleClose', 'toggleOpen2', 'toggleClose2', 'updatePreview'].forEach(fn => { try { if (typeof win[fn] === 'function') win[fn](); } catch (e) {} });
  },
};

frame.addEventListener('load', () => {
  try { const t = frame.contentDocument.title; document.getElementById('app').title = 'CoopTronic – ' + (t || 'Weboberfläche') + ' (Demo)'; } catch (e) {}
});
document.getElementById('backBtn').onclick = () => { if (hist.length) { current = hist.pop(); show(current, false); } };
document.getElementById('reloadBtn').onclick = () => show(current, false);

// ---------- Bedienfeld ----------
const $ = id => document.getElementById(id);
function updatePanel() {
  const p = nowParts();
  $('clockT').textContent = pad(p.h) + ':' + pad(p.m);
  $('clockD').textContent = pad(p.day) + '.' + pad(p.month) + '.' + p.year + (S.speed === 0 ? ' · angehalten' : S.speed === 1 ? ' · Echtzeit' : ' · Zeitraffer ' + S.speed + '×');
  if (document.activeElement !== $('timeSlider')) $('timeSlider').value = p.h * 60 + p.m;
  $('timeLbl').textContent = pad(p.h) + ':' + pad(p.m);
  const lux = currentLux();
  $('luxLbl').textContent = lux == null ? 'Sensor ausgefallen' : (S.luxManual ? 'eingestellt: ' : 'aktuell: ') + fmt1(lux) + ' lx';
  if (!S.luxManual && lux != null && document.activeElement !== $('luxSlider')) $('luxSlider').value = luxToSlider(lux);
  $('sDoor').textContent = S.motor === 'open' ? 'öffnet … ' + doorPct() + ' %' : S.motor === 'close' ? 'schließt … ' + doorPct() + ' %' : (S.doorOpen ? 'offen' : 'geschlossen') + (S.nightLock ? ' · Nachtsperre' : '');
  $('sDoor2').textContent = S.motor2 !== 'stop' ? 'fährt …' : S.door2Open ? 'offen' : 'geschlossen';
  $('sLight').textContent = S.manualLight ? 'an (manuell)' : ({ off: 'aus', pre_open: 'vor Öffnung', post_open: 'nach Öffnung', pre_close: 'vor Schließen', post_close: 'nach Schließen' })[S.light];
  $('sLux').textContent = lux == null ? 'n/a' : fmt1(lux) + ' lx';
  $('offlineFlag').style.display = S.offline ? 'block' : 'none';
}
function syncControls() {
  $('speedSel').value = String(S.speed);
  $('weatherSel').value = String(S.weather);
  $('luxManual').checked = S.luxManual; $('luxSlider').disabled = !S.luxManual;
  if (S.luxManual) $('luxSlider').value = luxToSlider(S.luxManualVal);
  $('tempSlider').value = S.temp; $('tempLbl').textContent = fmt1(S.temp).replace('.', ',') + ' °C';
  $('humSlider').value = S.hum; $('humLbl').textContent = Math.round(S.hum) + ' %';
  $('batSlider').value = S.bat; $('batLbl').textContent = S.bat + ' %';
  $('climSel').value = String(S.climSrc);
  $('fBlock').checked = S.blockNext; $('fLux').checked = !S.luxSensorOk; $('fMqtt').checked = !S.mqttOk; $('fShelly').checked = !S.shellyOk; $('fOffline').checked = S.offline;
  updatePanel();
}
$('speedSel').onchange = e => { S.speed = +e.target.value; markScenario(null); updatePanel(); };
$('timeSlider').oninput = e => {
  const day = Math.floor(S.simMs / (1440 * MIN));
  S.simMs = day * 1440 * MIN + (+e.target.value) * MIN; S.lightAboveSince = 0; S.lightBelowSince = 0; updatePanel();
};
$('weatherSel').onchange = e => { S.weather = +e.target.value; updatePanel(); };
$('luxManual').onchange = e => { S.luxManual = e.target.checked; $('luxSlider').disabled = !S.luxManual; if (S.luxManual) { S.luxManualVal = currentLux() || 0; $('luxSlider').value = luxToSlider(S.luxManualVal); } updatePanel(); };
$('luxSlider').oninput = e => { S.luxManualVal = sliderToLux(+e.target.value); updatePanel(); };
$('tempSlider').oninput = e => { S.temp = +e.target.value; syncControls(); };
$('humSlider').oninput = e => { S.hum = +e.target.value; syncControls(); };
$('batSlider').oninput = e => { S.bat = +e.target.value; syncControls(); };
$('climSel').onchange = e => { S.climSrc = +e.target.value; };
$('fBlock').onchange = e => { S.blockNext = e.target.checked; };
$('fLux').onchange = e => { S.luxSensorOk = !e.target.checked; addLog(S.luxSensorOk ? '✅ VEML7700 wieder funktionsfähig' : '⚠️ VEML7700 Hard-Error (kein gültiger Wert seit 60s)'); updatePanel(); };
$('fMqtt').onchange = e => { S.mqttOk = !e.target.checked; if (S.mqttOk) addLog('MQTT war 95s weg'); };
$('fShelly').onchange = e => { S.shellyOk = !e.target.checked; };
$('fOffline').onchange = e => { S.offline = e.target.checked; if (!S.offline) show(current, false); updatePanel(); };
document.querySelectorAll('[data-hw]').forEach(b => b.onclick = () => {
  const w = b.dataset.hw;
  if (w === 'door') {
    if (S.motor !== 'stop') { S.motor = 'stop'; S.motorReason = 'Stop/Taster'; addLog('Motor per Taster gestoppt'); }
    else if (S.doorOpen) { startMotor('close', 'manuell/Taster'); S.preOpenDone = false; S.overrideUntil = S.simMs + 5 * MIN; addLog('Schließvorgang gestartet (Taster)'); }
    else { startMotor('open', 'manuell/Taster'); S.preOpenDone = false; S.preCloseDone = false; S.overrideUntil = S.simMs + 5 * MIN; S.nightLock = false; addLog('Öffnung gestartet (Taster) – Automatik pausiert 5 min'); }
  } else if (w === 'door2') {
    if (S.motor2 !== 'stop') { S.motor2 = 'stop'; addLog('Klappe2 Motor per Taster gestoppt'); }
    else if (S.motor !== 'stop') addLog('Klappe2 Taster ignoriert – anderer Motor läuft');
    else if (S.door2Open) { startMotor2('close', 'manuell/Taster'); addLog('Klappe2 Schließvorgang (Taster)'); }
    else { startMotor2('open', 'manuell/Taster'); addLog('Klappe2 Öffnung (Taster)'); }
  } else if (w === 'stall') toggleStall();
  else if (w === 'red') {
    if (S.rgbRed) { S.rgbRed = false; addLog('Rotlicht AUS (HW-Taster)'); }
    else if (S.manualLight) { S.manualLight = false; S.light = 'off'; addLog('Locklicht manuell AUS (HW-Taster)'); }
    else { S.manualLight = true; S.light = 'off'; addLog('Locklicht manuell AN (HW-Taster)'); }
  } else if (w === 'redlong') {
    if (!S.stall && !S.rgbRed) { S.rgbRed = true; addLog('🔴 Rotlicht EIN'); }
  }
  tick();
});
$('resetAll').onclick = () => { S = freshState(); seedLogs(); try { localStorage.removeItem('simpleMode'); } catch (e) {} hist.length = 0; syncControls(); markScenario(null); show('/', false); };

// ---------- Szenarien ----------
const SCENARIOS = [
  { id: 'day', label: '☀️ Tag, alles normal', apply() { setTime(11, 15); S.doorOpen = true; S.door2Open = true; S.speed = 1; } },
  { id: 'dawn', label: '🌅 Morgendämmerung', apply() { setTime(5, 12); S.doorOpen = false; S.door2Open = false; S.nightLock = true; S.nightLockDay = 0; S.speed = 60; S.light = 'off'; } },
  { id: 'dusk', label: '🌇 Abenddämmerung', apply() { setTime(21, 12); S.doorOpen = true; S.door2Open = false; S.speed = 60; S.light = 'off'; } },
  { id: 'night', label: '🌙 Nacht', apply() { setTime(23, 40); S.doorOpen = false; S.door2Open = false; S.nightLock = true; S.forceCloseDay = 1; S.speed = 1; S.light = 'off'; } },
  { id: 'block', label: '⚠️ Blockade beim Schließen', apply() { setTime(21, 24); S.doorOpen = true; S.speed = 60; S.blockNext = true; S.light = 'off'; } },
  { id: 'sensor', label: '🔦 Lichtsensor ausgefallen', apply() { setTime(21, 20); S.doorOpen = true; S.speed = 60; S.luxSensorOk = false; addLog('⚠️ VEML7700 Hard-Error (kein gültiger Wert seit 60s)'); } },
  { id: 'cold', label: '❄️ Frostnacht, Shelly-Batterie schwach', apply() { setTime(6, 30); S.temp = -6.5; S.hum = 91; S.bat = 14; S.speed = 1; } },
  { id: 'offline', label: '📵 Klappe nicht erreichbar', apply() { S.offline = true; } },
];
function setTime(h, m) { const day = Math.floor(S.simMs / (1440 * MIN)); S.simMs = day * 1440 * MIN + (h * 60 + m) * MIN; }
function markScenario(id) { document.querySelectorAll('#scenarios .chip').forEach(c => c.classList.toggle('on', c.dataset.id === id)); }
const sc = $('scenarios');
SCENARIOS.forEach(s => {
  const b = document.createElement('button'); b.type = 'button'; b.className = 'chip'; b.textContent = s.label; b.dataset.id = s.id;
  b.onclick = () => {
    const keepLogs = S.logs, keepTheme = S.theme, keepForms = S.forms;
    S = freshState(); S.logs = keepLogs; S.theme = keepTheme; S.forms = keepForms;
    S.simMs = 1440 * MIN + (S.simMs % (1440 * MIN)); // Folgetag, damit Tageszähler sauber sind
    S.statOpen = 0; S.statClose = 0; S.openSinceMs = 0;
    S.nightLockDay = 1;
    s.apply(); if (S.doorOpen) S.openSinceMs = S.simMs;
    lastTickWall = WALL(); syncControls(); markScenario(s.id); show(S.offline ? '/' : current, false, true);
  };
  sc.appendChild(b);
});

// ---------- Start ----------
seedLogs();
syncControls();
show('/', false);
setInterval(tick, 250);
})();
