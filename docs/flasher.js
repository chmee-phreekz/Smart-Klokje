// ESP Web-Flasher: flasht eine .bin-Datei per Web Serial mit esptool-js.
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
  addrOverride: $("addrOverride"), eraseAll: $("eraseAll"), summary: $("summary"),
};

// App-Flash: App an 0x10000 (Standard-Partitionstabelle von ESP-IDF/Arduino/PlatformIO, für alle Chips gleich).
const APP_ADDR = 0x10000;
// Bootloader-Adresse je Chip und Chip-ID aus dem Image-Header (Byte 12/13). Werte wie in esptool.
const CHIPS = {
  "ESP32":     { boot: 0x1000, id: 0 },
  "ESP32-S2":  { boot: 0x1000, id: 2 },
  "ESP32-S3":  { boot: 0x0,    id: 9 },
  "ESP32-C2":  { boot: 0x0,    id: 12 },
  "ESP32-C3":  { boot: 0x0,    id: 5 },
  "ESP32-C5":  { boot: 0x2000, id: 23 },
  "ESP32-C6":  { boot: 0x0,    id: 13 },
  "ESP32-C61": { boot: 0x0,    id: 20 },
  "ESP32-H2":  { boot: 0x0,    id: 16 },
  "ESP32-P4":  { boot: 0x2000, id: 18 },
};
const chipById = (id) => Object.keys(CHIPS).find((k) => CHIPS[k].id === id) || null;

const state = {
  file: null,         // { name, data, kind, chip }
  port: null,
  transport: null,
  loader: null,
  chipName: null,     // z. B. "ESP32-C3" vom verbundenen Board
  chipSelect: $("chipSelect"),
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
  $("boardInfo").querySelector("summary").textContent =
    stateName === "on" || stateName === "busy" ? "Board-Informationen" : "Board-Informationen (letzte Verbindung)";
  ui.connTitle.textContent = title;
  ui.connDetail.textContent = detail;
  refresh();
}

function refreshButtons(plan = buildPlan()) {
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

if (hasSerial) {
  navigator.serial.addEventListener("disconnect", (e) => {
    if (state.port && e.target === state.port && state.connected && !state.busy) {
      Object.assign(state, { connected: false, loader: null, transport: null, port: null, chipName: null });
      setConn("error", "Verbindung verloren", "Das Board wurde abgezogen oder neu gestartet. Bitte erneut verbinden.");
    }
  });
}

const mode = () => document.querySelector("input[name=mode]:checked")?.value;
function setMode(m) {
  const el = document.querySelector(`input[name=mode][value=${m}]`);
  if (el) el.checked = true;
}

// ---------- Datei analysieren ----------
// Die Partitionstabelle liegt im Flash immer an 0x8000 (Magic 0xAA 0x50). Wo sie in der Datei steht,
// verrät, ab welcher Flash-Adresse die Datei beginnt (base). Davor muss der Bootloader (0xE9) liegen.
function analyze(data) {
  const isAt = (o, a, b) => data.length > o + 1 && data[o] === a && (b == null || data[o + 1] === b);
  for (const pt of [0x8000, 0x7000, 0x6000]) {
    if (!isAt(pt, 0xaa, 0x50)) continue;
    const hdr = [0x0, 0x1000, 0x2000].find((o) => o < pt && isAt(o, 0xe9));
    if (hdr == null) continue;
    const base = 0x8000 - pt;
    return { kind: "full", base, bootAt: base + hdr, chip: chipById(data[hdr + 12] | (data[hdr + 13] << 8)) };
  }
  if (isAt(0, 0xe9)) return { kind: "app", base: APP_ADDR, chip: chipById(data[12] | (data[13] << 8)) };
  return { kind: "unknown", chip: null };
}

async function useFile(file) {
  if (!file) return;
  const data = new Uint8Array(await file.arrayBuffer());
  const info = analyze(data);
  state.file = { name: file.name, data, ...info };
  if (info.kind === "full" || info.kind === "app") setMode(info.kind);
  refresh();
}

ui.file.addEventListener("change", () => useFile(ui.file.files[0]));
ui.filebox.addEventListener("dragover", (e) => { e.preventDefault(); ui.filebox.classList.add("drag"); });
ui.filebox.addEventListener("dragleave", () => ui.filebox.classList.remove("drag"));
ui.filebox.addEventListener("drop", (e) => {
  e.preventDefault();
  ui.filebox.classList.remove("drag");
  const f = e.dataTransfer.files[0];
  if (f) useFile(f);
});

function renderFileInfo() {
  const f = state.file;
  ui.fileinfo.hidden = !f;
  if (!f) return;
  const kindText = {
    full: "Full-Image (Bootloader + Partitionstabelle + App)",
    app: "App-Image",
    unknown: "kein ESP-Image erkannt",
  }[f.kind];
  ui.fileinfo.innerHTML = "";
  const line = document.createElement("div");
  line.append(document.createTextNode(`${f.name}, ${kb(f.data.length)}. Erkannt: `));
  const k = document.createElement("span");
  k.className = "kind";
  k.textContent = kindText;
  line.append(k);
  if (f.chip) line.append(document.createTextNode(`, für ${f.chip}`));
  ui.fileinfo.append(line);
}

// ---------- Was wird geschrieben? ----------
function parseAddress(text) {
  const t = String(text).trim().toLowerCase();
  const n = t.startsWith("0x") ? parseInt(t.slice(2), 16) : parseInt(t, 10);
  if (!Number.isFinite(n) || n < 0 || n % 0x1000 !== 0) return null;
  return n;
}

// Welcher Chip gilt? Manuelle Auswahl > verbundenes Board > Angabe in der Datei
function targetChip() {
  const sel = state.chipSelect.value;
  if (sel !== "auto") return { name: sel, from: "Auswahl" };
  if (state.chipName) return { name: state.chipName, from: "verbundenes Board" };
  if (state.file?.chip) return { name: state.file.chip, from: "Datei" };
  return null;
}

// Liefert { ok, text, name, address, data, neutral }
function buildPlan() {
  const f = state.file;
  const chip = targetChip();
  if (state.chipSelect.value !== "auto" && state.chipName && state.chipName !== state.chipSelect.value) {
    return { ok: false, text: `Ausgewählt ist ${state.chipSelect.value}, verbunden ist aber ein ${state.chipName}.` };
  }
  if (!f) return { ok: false, neutral: true, text: "Bitte eine .bin-Datei auswählen." };
  const m = mode();
  const override = ui.addrOverride.value.trim();
  let address;
  if (override) {
    address = parseAddress(override);
    if (address == null) return { ok: false, text: `Ungültige Adresse „${override}“ (Vielfaches von 0x1000, z. B. 0x8000).` };
  } else {
    if (f.kind === "unknown") {
      return { ok: false, text: "Kein ESP-Image erkannt (fehlendes Magic-Byte 0xE9). Unter „Erweitert“ kann eine Adresse erzwungen werden." };
    }
    if (f.kind === "full" && m === "app") {
      return { ok: false, text: `Die Datei ist ein Full-Image und gehört an ${hex(f.base)}. Bitte „Full-Flash“ wählen.` };
    }
    if (f.kind === "app" && m === "full") {
      return { ok: false, text: `Die Datei ist nur eine App und gehört an ${hex(APP_ADDR)}. Bitte „App-Flash“ wählen, sonst startet das Board nicht.` };
    }
    if (f.chip && chip && f.chip !== chip.name) {
      return { ok: false, text: `Die Datei ist für ${f.chip} gebaut, Ziel ist aber ${chip.name} (${chip.from}).` };
    }
    address = f.base;
    if (f.kind === "full" && chip && CHIPS[chip.name] && f.bootAt !== CHIPS[chip.name].boot) {
      return { ok: false, text: `Der Bootloader in der Datei landet an ${hex(f.bootAt)}, ${chip.name} erwartet ihn an ${hex(CHIPS[chip.name].boot)}. Die Datei passt nicht zu diesem Chip.` };
    }
  }
  let text = `Schreibt ${f.name} (${kb(f.data.length)}) an ${hex(address)}`;
  if (chip && !override) text += ` für ${chip.name}`;
  text += ".";
  if (f.kind === "full" && address !== 0 && !override) text += ` (Die Datei beginnt direkt mit dem Bootloader, daher ${hex(address)} statt 0x0.)`;
  if (ui.eraseAll.checked) text += " Vorher wird der ganze Flash gelöscht.";
  return { ok: true, name: f.name, address, data: f.data, text };
}

function refresh() {
  renderFileInfo();
  const plan = buildPlan();
  ui.summary.textContent = plan.text;
  ui.summary.classList.toggle("bad", !plan.ok && !plan.neutral);
  refreshButtons(plan);
}
document.addEventListener("change", (e) => {
  if (e.target.name === "mode" || e.target === ui.eraseAll || e.target === state.chipSelect) refresh();
});
ui.addrOverride.addEventListener("input", refresh);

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
    setConn("busy", "Verbinde …", "Lese Board-Informationen aus …");
    const info = await readBoardInfo(loader, port, chip);
    renderBoardInfo(info);
    const mac = info.find(([k]) => k === "MAC-Adresse")?.[1];
    const flash = info.find(([k]) => k === "Flash-Größe")?.[1];
    Object.assign(state, { port, transport, loader, connected: true, chipName: loader.chip.CHIP_NAME });
    const details = [mac && `MAC ${mac}`, flash && `${flash} Flash`].filter(Boolean).join(" · ");
    state.busy = false;
    setConn("on", `Verbunden mit ${chip}`, details || "Bereit zum Flashen.");
    setStatus("");
  } catch (e) {
    console.error(e);
    log("Fehler: " + (e?.message || e));
    try { await transport.disconnect(); } catch { /* egal */ }
    state.busy = false;
    setConn("error", "Verbindung fehlgeschlagen",
      "BOOT gedrückt halten, kurz RST drücken, BOOT loslassen und erneut verbinden. " + (e?.message || ""));
  }
}

// ---------- Board-Informationen ----------
const USB_VENDORS = {
  0x303a: "Espressif (eingebautes USB)", 0x10c4: "Silicon Labs CP210x", 0x1a86: "WCH CH340/CH9102",
  0x0403: "FTDI", 0x067b: "Prolific PL2303", 0x2341: "Arduino",
};
const FLASH_VENDORS = {
  0xef: "Winbond", 0xc8: "GigaDevice", 0x20: "XMC / Micron", 0x68: "Boya", 0x5e: "Zbit", 0x0b: "XTX",
  0xc2: "Macronix", 0x9d: "ISSI", 0x1c: "EON", 0x85: "Puya", 0xa1: "Fudan", 0xba: "Zetta", 0xd8: "ESMT", 0x46: "XMC",
};
const h2 = (n, w = 2) => "0x" + n.toString(16).toUpperCase().padStart(w, "0");

async function readBoardInfo(loader, port, chipDesc) {
  const rows = [];
  const c = loader.chip;
  const add = (k, v) => { if (v !== undefined && v !== null && v !== "") rows.push([k, String(v)]); };
  const tryGet = async (fn) => { try { return await fn(); } catch { return undefined; } };

  add("Chip", chipDesc);
  add("Chip-Familie", c.CHIP_NAME);
  if (c.getMajorChipVersion && c.getMinorChipVersion) {
    const maj = await tryGet(() => c.getMajorChipVersion(loader));
    const min = await tryGet(() => c.getMinorChipVersion(loader));
    if (maj !== undefined && min !== undefined) add("Chip-Revision", `v${maj}.${min}`);
  } else if (c.getChipRevision) {
    add("Chip-Revision", await tryGet(() => c.getChipRevision(loader)));
  }
  if (c.getPkgVersion) add("Gehäuse-Version (eFuse)", await tryGet(() => c.getPkgVersion(loader)));
  const features = await tryGet(() => c.getChipFeatures(loader));
  if (features?.length) add("Features", features.join(", "));
  const xtal = await tryGet(() => c.getCrystalFreq(loader));
  if (xtal) add("Quarz", `${xtal} MHz`);
  add("MAC-Adresse", await tryGet(() => c.readMac(loader)));

  const fid = await tryGet(() => loader.readFlashId());
  if (fid !== undefined) {
    const manu = fid & 0xff;
    const dev = ((fid >> 8) & 0xff) << 8 | ((fid >> 16) & 0xff);
    add("Flash-Hersteller", `${FLASH_VENDORS[manu] || "unbekannt"} (${h2(manu)})`);
    add("Flash-Device-ID", h2(dev, 4));
    add("Flash-Größe", loader.DETECTED_FLASH_SIZES?.[(fid >> 16) & 0xff] || "nicht erkannt");
  }
  if (c.BOOTLOADER_FLASH_OFFSET !== undefined) add("Bootloader-Adresse", hex(c.BOOTLOADER_FLASH_OFFSET));

  const usb = port.getInfo?.() || {};
  if (usb.usbVendorId !== undefined) {
    add("USB-Schnittstelle", `${USB_VENDORS[usb.usbVendorId] || "unbekannt"} (VID ${h2(usb.usbVendorId, 4)}, PID ${h2(usb.usbProductId ?? 0, 4)})`);
  }
  const jtag = c.usesUsbJtagSerial ? await tryGet(() => c.usesUsbJtagSerial(loader)) : undefined;
  const otg = await tryGet(() => loader.usesUsbOtg());
  if (jtag !== undefined || otg !== undefined) {
    add("USB-Modus", jtag ? "USB-Serial/JTAG (eingebaut)" : otg ? "USB-OTG (eingebaut)" : "UART über USB-Wandler");
  }

  const sec = await tryGet(() => loader.getSecurityInfo());
  if (sec) {
    const f = sec.parsedFlags || {};
    const yes = (b) => (b ? "an" : "aus");
    add("Secure Boot", yes(f.SECURE_BOOT_EN));
    let ones = 0; for (let n = sec.flashCryptCnt; n; n >>= 1) ones += n & 1;
    add("Flash-Verschlüsselung", ones % 2 ? "an" : "aus");
    add("Secure Download Mode", yes(f.SECURE_DOWNLOAD_ENABLE));
    add("JTAG", f.HARD_DIS_JTAG ? "dauerhaft gesperrt" : f.SOFT_DIS_JTAG ? "per Software gesperrt" : "frei");
    if (f.DIS_USB) add("USB", "per eFuse gesperrt");
    if (sec.chipId != null) add("Chip-ID (ROM)", sec.chipId);
    if (sec.apiVersion != null) add("ROM-API-Version", sec.apiVersion);
  }
  add("Ausgelesen am", new Date().toLocaleString("de-DE"));
  return rows;
}

function renderBoardInfo(rows) {
  const box = $("boardInfo");
  const dl = $("boardInfoList");
  dl.innerHTML = "";
  for (const [k, v] of rows) {
    const dt = document.createElement("dt"); dt.textContent = k;
    const dd = document.createElement("dd"); dd.textContent = v;
    dl.append(dt, dd);
  }
  box.hidden = rows.length === 0;
  box.dataset.text = rows.map(([k, v]) => `${k}: ${v}`).join("\n");
}

$("copyInfo").addEventListener("click", async () => {
  const text = $("boardInfo").dataset.text || "";
  try {
    await navigator.clipboard.writeText(text);
    $("copyInfo").textContent = "Kopiert";
  } catch {
    log(text);
    $("copyInfo").textContent = "Steht im Protokoll";
  }
  setTimeout(() => { $("copyInfo").textContent = "Kopieren"; }, 2000);
});

// Trennen und Board normal starten lassen
async function disconnect({ reset = true, message } = {}) {
  if (!state.connected) return;
  state.busy = true;
  refresh();
  try {
    if (reset && state.loader) await state.loader.after("hard_reset");
  } catch { /* Board kann schon weg sein */ }
  try { await state.transport?.disconnect(); } catch { /* bereits getrennt */ }
  Object.assign(state, { port: null, transport: null, loader: null, connected: false, busy: false, chipName: null });
  setConn("off", "Nicht verbunden", message || "Board wurde neu gestartet und läuft normal.");
}

// ---------- Flashen ----------
async function flash() {
  const plan = buildPlan();
  if (!state.connected || state.busy || !plan.ok) return;
  state.busy = true;
  refresh();
  progressEl.hidden = false;
  progressEl.value = 0;
  const eraseAll = ui.eraseAll.checked;
  let ok = false;
  try {
    setStatus(eraseAll ? "Lösche Flash (kann bis zu einer Minute dauern) …" : `Schreibe ${plan.name} …`);
    log(`Schreibe ${plan.name} (${kb(plan.data.length)}) an ${hex(plan.address)}`);
    await state.loader.writeFlash({
      fileArray: [{ data: plan.data, address: plan.address }],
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
  refresh();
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
  refresh();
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
    refresh();
  }
}

async function stopMonitor() {
  if (!state.monitor) return;
  state.monitor.stopped = true;
  try { await state.monitor.reader.cancel(); } catch { /* egal */ }
  for (let i = 0; i < 20 && state.monitor; i++) await sleep(50);
  setStatus("Serielle Ausgabe beendet.");
}

for (const [name, c] of Object.entries(CHIPS)) {
  const o = document.createElement("option");
  o.value = name;
  o.textContent = `${name} (Bootloader ${hex(c.boot)})`;
  state.chipSelect.append(o);
}

ui.connect.addEventListener("click", connect);
ui.disconnect.addEventListener("click", () => disconnect());
ui.flash.addEventListener("click", flash);
ui.monitor.addEventListener("click", startMonitor);
ui.stopMonitor.addEventListener("click", stopMonitor);

refresh();
