// Smart-Klokje Web-Flasher: flasht .bin-Images per Web Serial mit esptool-js.
import { ESPLoader, Transport } from "./vendor/esptool-js-0.7.1.js";

const $ = (id) => document.getElementById(id);
const logEl = $("log");
const statusEl = $("status");
const progressEl = $("progress");
const ui = {
  conn: $("conn"), connTitle: $("connTitle"), connDetail: $("connDetail"),
  connect: $("connect"), disconnect: $("disconnect"),
  flash: $("flash"), monitor: $("monitor"), stopMonitor: $("stopMonitor"),
  filebox: $("filebox"), file: $("file"), fileinfo: $("fileinfo"),
  advanced: $("advanced"), addrOverride: $("addrOverride"),
  eraseAll: $("eraseAll"), summary: $("summary"),
};

const ADDR = { full: 0x0, app: 0x10000 };
// Chip-IDs aus dem erweiterten Image-Header (Byte 12/13)
const CHIP_IDS = { 0: "ESP32", 2: "ESP32-S2", 5: "ESP32-C3", 9: "ESP32-S3", 12: "ESP32-C2", 13: "ESP32-C6", 16: "ESP32-H2" };

const state = {
  expectedChip: "ESP32-C3",
  release: null,      // { name, full, app } aus firmware.json
  local: null,        // { name, data, kind, chip }
  port: null,
  transport: null,
  loader: null,
  connected: false,
  busy: false,
  monitor: null,      // { port, reader, stopped }
};

// ---------- Ausgabe ----------
function log(text = "", newline = true) {
  logEl.textContent += text + (newline ? "\n" : "");
  logEl.scrollTop = logEl.scrollHeight;
}
function setStatus(text, kind = "") {
  statusEl.textContent = text;
  statusEl.className = kind;
}
const terminal = {
  clean() { logEl.textContent = ""; },
  writeLine(data) { log(data); },
  write(data) { log(data, false); },
};
const hex = (n) => "0x" + n.toString(16);
const kb = (n) => (n / 1024).toFixed(0) + " KB";
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// ---------- Verbindungsanzeige ----------
function setConn(stateName, title, detail = "") {
  ui.conn.dataset.state = stateName;
  ui.connTitle.textContent = title;
  ui.connDetail.textContent = detail;
  refreshButtons();
}

function refreshButtons() {
  const plan = buildPlan();
  const supported = "serial" in navigator && window.isSecureContext;
  ui.connect.hidden = state.connected;
  ui.disconnect.hidden = !state.connected;
  ui.connect.disabled = !supported || state.busy || !!state.monitor;
  ui.disconnect.disabled = state.busy;
  ui.flash.disabled = !state.connected || state.busy || !plan.ok;
  ui.monitor.disabled = !supported || state.busy;
  ui.monitor.hidden = !!state.monitor;
  ui.stopMonitor.hidden = !state.monitor;
  const hint = !state.connected ? "Zuerst in Schritt 1 mit dem Board verbinden." : (!plan.ok ? plan.text : "");
  ui.flash.title = hint;
  $("flashHint").textContent = state.busy ? "" : hint;
}

// ---------- Startprüfungen ----------
const hasSerial = "serial" in navigator;
if (!hasSerial) $("unsupported").hidden = false;
if (!window.isSecureContext) $("insecure").hidden = false;

// Kabel gezogen oder Board neu gestartet
if (hasSerial) {
  navigator.serial.addEventListener("disconnect", (e) => {
    if (state.port && e.target === state.port && state.connected && !state.busy) {
      state.connected = false;
      state.loader = null;
      state.transport = null;
      state.port = null;
      setConn("error", "Verbindung verloren", "Das Board wurde abgezogen oder neu gestartet. Bitte erneut verbinden.");
    }
  });
}

// ---------- Firmware-Liste ----------
async function loadReleases() {
  try {
    const res = await fetch("firmware/firmware.json", { cache: "no-cache" });
    const data = await res.json();
    if (data.chip) state.expectedChip = data.chip;
    state.release = (data.releases || [])[0] || null;
  } catch (e) {
    log("Firmware-Liste konnte nicht geladen werden: " + e.message);
  }
  if (state.release) {
    $("builtinName").textContent = state.release.name;
  } else {
    document.querySelector('input[name=source][value=builtin]').disabled = true;
    document.querySelector('input[name=source][value=local]').checked = true;
  }
  onSelectionChange();
}

const source = () => document.querySelector('input[name=source]:checked')?.value;
const mode = () => document.querySelector('input[name=mode]:checked')?.value;
function setMode(m) {
  const el = document.querySelector(`input[name=mode][value=${m}]`);
  if (el) el.checked = true;
}

// ---------- Eigene Datei analysieren ----------
function analyze(data) {
  const isImage = data.length > 24 && data[0] === 0xe9;
  const hasPartitionTable = data.length > 0x8001 && data[0x8000] === 0xaa && data[0x8001] === 0x50;
  const chipId = isImage ? data[12] | (data[13] << 8) : null;
  let kind = "unknown";
  if (isImage && hasPartitionTable) kind = "full";
  else if (isImage) kind = "app";
  return { kind, chip: chipId != null ? (CHIP_IDS[chipId] || `unbekannt (ID ${chipId})`) : null };
}

async function useLocalFile(file) {
  if (!file) return;
  const data = new Uint8Array(await file.arrayBuffer());
  const info = analyze(data);
  state.local = { name: file.name, data, ...info };
  if (info.kind === "full" || info.kind === "app") setMode(info.kind);
  onSelectionChange();
}

ui.file.addEventListener("change", () => useLocalFile(ui.file.files[0]));
ui.filebox.addEventListener("dragover", (e) => { e.preventDefault(); ui.filebox.classList.add("drag"); });
ui.filebox.addEventListener("dragleave", () => ui.filebox.classList.remove("drag"));
ui.filebox.addEventListener("drop", (e) => {
  e.preventDefault();
  ui.filebox.classList.remove("drag");
  const f = e.dataTransfer.files[0];
  if (f) useLocalFile(f);
});

function renderFileInfo() {
  const l = state.local;
  ui.fileinfo.hidden = !l;
  if (!l) return;
  const kindText = {
    full: "Full-Image (Bootloader + Partitionstabelle + App)",
    app: "App-Image",
    unknown: "kein ESP-Image erkannt",
  }[l.kind];
  ui.fileinfo.innerHTML = "";
  const line = document.createElement("div");
  line.append(document.createTextNode(`${l.name}, ${kb(l.data.length)}. Erkannt: `));
  const k = document.createElement("span");
  k.className = "kind";
  k.textContent = kindText;
  line.append(k);
  if (l.chip) line.append(document.createTextNode(`, für ${l.chip}`));
  ui.fileinfo.append(line);
}

// ---------- Was wird geschrieben? ----------
function parseAddress(text) {
  const t = String(text).trim().toLowerCase();
  const n = t.startsWith("0x") ? parseInt(t.slice(2), 16) : parseInt(t, 10);
  if (!Number.isFinite(n) || n < 0 || n % 0x1000 !== 0) return null;
  return n;
}

// Liefert { ok, text, name, address, getData }
function buildPlan() {
  const m = mode();
  if (source() === "builtin") {
    const r = state.release;
    if (!r) return { ok: false, text: "Keine mitgelieferte Firmware gefunden." };
    const file = r[m];
    return {
      ok: true, name: file, address: ADDR[m], expectChip: true,
      text: `Schreibt ${file} an ${hex(ADDR[m])}.`,
      getData: async () => {
        const res = await fetch("firmware/" + file, { cache: "no-cache" });
        if (!res.ok) throw new Error(`${file} konnte nicht geladen werden (HTTP ${res.status}).`);
        return new Uint8Array(await res.arrayBuffer());
      },
    };
  }
  const l = state.local;
  if (!l) return { ok: false, text: "Bitte eine .bin-Datei auswählen." };
  const override = ui.addrOverride.value.trim();
  let address = ADDR[m];
  if (override) {
    address = parseAddress(override);
    if (address == null) return { ok: false, text: `Ungültige Adresse „${override}“ (Vielfaches von 0x1000, z. B. 0x8000).` };
  } else {
    if (l.kind === "full" && m === "app") {
      return { ok: false, text: "Die Datei ist ein Full-Image und gehört an 0x0. Bitte „Full-Flash“ wählen." };
    }
    if (l.kind === "app" && m === "full") {
      return { ok: false, text: "Die Datei ist nur eine App und gehört an 0x10000. Bitte „Nur App“ wählen, sonst startet das Board nicht." };
    }
    if (l.kind === "unknown") {
      return { ok: false, text: "Die Datei beginnt nicht mit 0xE9 und ist damit kein ESP-Image. Unter „Erweitert“ kann eine Adresse erzwungen werden." };
    }
  }
  if (l.chip && !override && l.chip !== state.expectedChip) {
    return { ok: false, text: `Die Datei ist für ${l.chip} gebaut, das Board ist ein ${state.expectedChip}.` };
  }
  return {
    ok: true, name: l.name, address, expectChip: false,
    text: `Schreibt ${l.name} (${kb(l.data.length)}) an ${hex(address)}.`,
    getData: async () => l.data,
  };
}

function onSelectionChange() {
  const local = source() === "local";
  ui.filebox.hidden = !local;
  ui.advanced.hidden = !local;
  if (!local) ui.addrOverride.value = "";
  renderFileInfo();
  const plan = buildPlan();
  let text = plan.text;
  if (plan.ok && ui.eraseAll.checked) text += " Vorher wird der ganze Flash gelöscht.";
  ui.summary.textContent = text;
  ui.summary.classList.toggle("bad", !plan.ok && !(local && !state.local));
  refreshButtons();
}
document.addEventListener("change", (e) => {
  if (["source", "mode"].includes(e.target.name) || e.target === ui.eraseAll) onSelectionChange();
});
ui.addrOverride.addEventListener("input", onSelectionChange);

// ---------- Verbinden / Trennen ----------
async function connect() {
  if (state.busy || state.connected) return;
  let port;
  try {
    port = await navigator.serial.requestPort();
  } catch {
    return; // Auswahl abgebrochen
  }
  state.busy = true;
  terminal.clean();
  setConn("busy", "Verbinde …", "Board wird in den Download-Modus gebracht.");
  const transport = new Transport(port, true);
  try {
    const loader = new ESPLoader({ transport, baudrate: 921600, terminal, debugLogging: false });
    const chip = await loader.main();
    let mac = "";
    let flash = "";
    try { mac = await loader.chip.readMac(loader); } catch { /* optional */ }
    try { flash = (await loader.detectFlashSize()) || ""; } catch { /* optional */ }
    Object.assign(state, { port, transport, loader, connected: true });
    const details = [mac && `MAC ${mac}`, flash && `${flash} Flash`].filter(Boolean).join(" · ");
    const wrongChip = !chip.toUpperCase().includes(state.expectedChip.toUpperCase());
    if (wrongChip) {
      setConn("error", `Verbunden, aber falscher Chip: ${chip}`, `Diese Seite ist für ${state.expectedChip}. ${details}`);
    } else {
      setConn("on", `Verbunden mit ${chip}`, details || "Bereit zum Flashen.");
    }
    setStatus("");
  } catch (e) {
    console.error(e);
    log("Fehler: " + (e?.message || e));
    try { await transport.disconnect(); } catch { /* egal */ }
    setConn("error", "Verbindung fehlgeschlagen",
      "BOOT gedrückt halten, kurz RST drücken, BOOT loslassen und erneut verbinden. " + (e?.message || ""));
  } finally {
    state.busy = false;
    refreshButtons();
  }
}

// Trennen und Board normal starten lassen
async function disconnect({ reset = true, message } = {}) {
  if (!state.connected) return;
  state.busy = true;
  refreshButtons();
  try {
    if (reset && state.loader) await state.loader.after("hard_reset");
  } catch { /* Board kann schon weg sein */ }
  try { await state.transport?.disconnect(); } catch { /* bereits getrennt */ }
  Object.assign(state, { port: null, transport: null, loader: null, connected: false, busy: false });
  setConn("off", "Nicht verbunden", message || "Board wurde neu gestartet und läuft normal.");
}

// ---------- Flashen ----------
async function flash() {
  const plan = buildPlan();
  if (!state.connected || state.busy || !plan.ok) return;
  if (plan.expectChip && ui.conn.dataset.state === "error") {
    setStatus(`Falscher Chip, die mitgelieferte Firmware ist nur für ${state.expectedChip}.`, "err");
    return;
  }
  state.busy = true;
  refreshButtons();
  progressEl.hidden = false;
  progressEl.value = 0;
  const eraseAll = ui.eraseAll.checked;
  let ok = false;
  try {
    setStatus(`Lade ${plan.name} …`);
    const data = await plan.getData();
    setStatus(eraseAll ? "Lösche Flash (dauert etwa 20 s) …" : `Schreibe ${plan.name} …`);
    log(`Schreibe ${plan.name} (${kb(data.length)}) an ${hex(plan.address)}`);
    await state.loader.writeFlash({
      fileArray: [{ data, address: plan.address }],
      flashSize: "keep",
      flashMode: "keep",
      flashFreq: "keep",
      eraseAll,
      compress: true,
      reportProgress: (_i, written, total) => {
        const pct = Math.round((written / total) * 100);
        progressEl.value = pct;
        setStatus(`Schreibe ${plan.name} … ${pct} %`);
      },
    });
    progressEl.value = 100;
    ok = true;
  } catch (e) {
    console.error(e);
    log("Fehler: " + (e?.message || e));
    setStatus("Flashen fehlgeschlagen: " + (e?.message || e) + " Bitte trennen, neu verbinden und erneut versuchen.", "err");
  }
  state.busy = false;
  if (ok) {
    log("Starte Board neu …");
    await disconnect({ message: "Firmware geschrieben, das Board startet neu. Für ein weiteres Flashen erneut verbinden." });
    setStatus("Fertig. Über „Serielle Ausgabe“ kannst du den Start mitlesen.", "ok");
  }
  refreshButtons();
}

// ---------- Serieller Monitor (115200 Baud) ----------
async function pickPortForMonitor() {
  const known = (await navigator.serial.getPorts()).filter((p) => !p.readable);
  if (known.length === 1) return known[0];
  return navigator.serial.requestPort();
}

async function startMonitor() {
  if (state.busy || state.monitor) return;
  if (state.connected) {
    await disconnect({ message: "Getrennt für die serielle Ausgabe." });
    await sleep(1500); // USB-Port meldet sich nach dem Neustart neu an
  }
  let port;
  try {
    port = await pickPortForMonitor();
    await port.open({ baudRate: 115200 });
  } catch (e) {
    if (e?.name !== "NotFoundError") setStatus("Port lässt sich nicht öffnen: " + e.message, "err");
    return;
  }
  try { await port.setSignals({ dataTerminalReady: false, requestToSend: false }); } catch { /* egal */ }

  terminal.clean();
  setStatus("Serielle Ausgabe läuft (115200 Baud).");
  const decoder = new TextDecoder();
  const reader = port.readable.getReader();
  state.monitor = { port, reader, stopped: false };
  refreshButtons();
  try {
    while (true) {
      const { value, done } = await reader.read();
      if (done) break;
      if (value) log(decoder.decode(value, { stream: true }), false);
    }
  } catch (e) {
    if (!state.monitor?.stopped) setStatus("Ausgabe getrennt: " + e.message, "err");
  } finally {
    try { reader.releaseLock(); } catch { /* egal */ }
    try { await port.close(); } catch { /* egal */ }
    state.monitor = null;
    refreshButtons();
  }
}

async function stopMonitor() {
  if (!state.monitor) return;
  state.monitor.stopped = true;
  try { await state.monitor.reader.cancel(); } catch { /* egal */ }
  for (let i = 0; i < 20 && state.monitor; i++) await sleep(50);
  setStatus("Serielle Ausgabe beendet.");
}

ui.connect.addEventListener("click", connect);
ui.disconnect.addEventListener("click", () => disconnect());
ui.flash.addEventListener("click", flash);
ui.monitor.addEventListener("click", startMonitor);
ui.stopMonitor.addEventListener("click", stopMonitor);

refreshButtons();
loadReleases();
