// RundUhr Web-Flasher: flasht .bin-Images per Web Serial mit esptool-js.
import { ESPLoader, Transport } from "./vendor/esptool-js-0.7.1.js";

const $ = (id) => document.getElementById(id);
const logEl = $("log");
const statusEl = $("status");
const progressEl = $("progress");
const flashBtn = $("flash");
const monitorBtn = $("monitor");
const stopBtn = $("stop");

let images = [];
let expectedChip = "ESP32-C3";
let busy = false;
let monitor = null; // { port, reader, stop }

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

// ---------- Startprüfungen ----------
const hasSerial = "serial" in navigator;
if (!hasSerial) $("unsupported").hidden = false;
if (!window.isSecureContext) $("insecure").hidden = false;
if (!hasSerial || !window.isSecureContext) {
  flashBtn.disabled = true;
  monitorBtn.disabled = true;
}

// ---------- Firmware-Liste ----------
async function loadImages() {
  try {
    const res = await fetch("firmware/firmware.json", { cache: "no-cache" });
    const data = await res.json();
    images = data.images || [];
    if (data.chip) expectedChip = data.chip;
  } catch (e) {
    log("Firmware-Liste konnte nicht geladen werden: " + e.message);
  }
  const box = $("images");
  images.forEach((img, i) => {
    const label = document.createElement("label");
    label.className = "choice";
    label.innerHTML =
      `<input type="radio" name="image" value="${i}" ${i === 0 ? "checked" : ""}>` +
      `<span><strong></strong><small></small></span>`;
    label.querySelector("strong").textContent = img.name;
    label.querySelector("small").textContent = `${img.hint} Adresse ${img.address}.`;
    box.appendChild(label);
  });
  if (!images.length) document.querySelector('input[value="custom"]').checked = true;
  updateCustomVisibility();
}

function selectedValue() {
  return document.querySelector('input[name="image"]:checked')?.value;
}
function updateCustomVisibility() {
  $("custom").hidden = selectedValue() !== "custom";
}
document.addEventListener("change", (e) => {
  if (e.target.name === "image") updateCustomVisibility();
});
$("addrPreset").addEventListener("change", () => {
  $("addrOtherWrap").hidden = $("addrPreset").value !== "other";
});
$("file").addEventListener("change", () => {
  // Kleiner Komfort: Dateien mit "app" oder "firmware" im Namen gehören meist an 0x10000.
  const f = $("file").files[0];
  if (!f) return;
  const n = f.name.toLowerCase();
  if (/(^|[-_.])(app|firmware)([-_.]|$)/.test(n) && !/full|merged|factory/.test(n)) {
    $("addrPreset").value = "0x10000";
  } else if (/full|merged|factory/.test(n)) {
    $("addrPreset").value = "0x0";
  }
  $("addrOtherWrap").hidden = $("addrPreset").value !== "other";
});

function parseAddress(text) {
  const t = String(text).trim().toLowerCase();
  const n = t.startsWith("0x") ? parseInt(t.slice(2), 16) : parseInt(t, 10);
  if (!Number.isFinite(n) || n < 0 || n % 0x1000 !== 0) {
    throw new Error(`Ungültige Adresse "${text}" (muss ein Vielfaches von 0x1000 sein).`);
  }
  return n;
}
const hex = (n) => "0x" + n.toString(16);

// Liefert { name, data: Uint8Array, address }
async function getImage() {
  const v = selectedValue();
  if (v === "custom") {
    const f = $("file").files[0];
    if (!f) throw new Error("Bitte zuerst eine .bin-Datei auswählen.");
    const preset = $("addrPreset").value;
    const address = parseAddress(preset === "other" ? $("addrOther").value : preset);
    return { name: f.name, data: new Uint8Array(await f.arrayBuffer()), address };
  }
  const img = images[Number(v)];
  setStatus(`Lade ${img.file} …`);
  const res = await fetch("firmware/" + img.file, { cache: "no-cache" });
  if (!res.ok) throw new Error(`${img.file} konnte nicht geladen werden (HTTP ${res.status}).`);
  return { name: img.file, data: new Uint8Array(await res.arrayBuffer()), address: parseAddress(img.address) };
}

function sanityCheck(img) {
  if (!img.data.length) throw new Error("Die Datei ist leer.");
  // ESP-Images (Bootloader an 0x0, App an 0x10000) beginnen mit dem Magic-Byte 0xE9.
  if ((img.address === 0 || img.address === 0x10000) && img.data[0] !== 0xe9) {
    const ok = confirm(
      `${img.name} sieht nicht wie ein ESP-Image aus (erstes Byte ist nicht 0xE9).\n` +
      `Trotzdem an ${hex(img.address)} schreiben?`
    );
    if (!ok) throw new Error("Abgebrochen.");
  }
  if (img.address === 0x10000 && img.data.length > 0x10000 && img.data[0x8000] === 0xaa && img.data[0x8001] === 0x50) {
    log("Hinweis: Die Datei enthält offenbar eine Partitionstabelle, gehört also eher an 0x0.");
  }
}

// ---------- Flashen ----------
async function flash() {
  if (busy) return;
  await stopMonitor();
  let img;
  try {
    img = await getImage();
    sanityCheck(img);
  } catch (e) {
    setStatus(e.message, "err");
    return;
  }

  let port;
  try {
    port = await navigator.serial.requestPort();
  } catch {
    setStatus("Kein Gerät gewählt.");
    return;
  }

  busy = true;
  flashBtn.disabled = monitorBtn.disabled = true;
  terminal.clean();
  progressEl.hidden = false;
  progressEl.value = 0;
  const eraseAll = $("eraseAll").checked;

  const transport = new Transport(port, true);
  try {
    setStatus("Verbinde …");
    const loader = new ESPLoader({ transport, baudrate: 921600, terminal, debugLogging: false });
    const chip = await loader.main();
    log(`Chip erkannt: ${chip}`);
    if (selectedValue() !== "custom" && !chip.toUpperCase().includes(expectedChip.toUpperCase())) {
      throw new Error(`Falscher Chip: ${chip}. Diese Firmware ist für ${expectedChip}.`);
    }

    setStatus(eraseAll ? "Lösche Flash (dauert etwa 20 s) …" : `Schreibe ${img.name} an ${hex(img.address)} …`);
    log(`Schreibe ${img.name} (${(img.data.length / 1024).toFixed(1)} KB) an ${hex(img.address)}`);
    await loader.writeFlash({
      fileArray: [{ data: img.data, address: img.address }],
      flashSize: "keep",
      flashMode: "keep",
      flashFreq: "keep",
      eraseAll,
      compress: true,
      reportProgress: (_i, written, total) => {
        const pct = Math.round((written / total) * 100);
        progressEl.value = pct;
        setStatus(`Schreibe ${img.name} … ${pct} %`);
      },
    });
    progressEl.value = 100;
    log("Starte Board neu …");
    await loader.after("hard_reset");
    setStatus("Fertig. Das Board startet neu. Über „Serielle Ausgabe“ kannst du den Start mitlesen.", "ok");
  } catch (e) {
    console.error(e);
    log("Fehler: " + (e?.message || e));
    setStatus(
      "Flashen fehlgeschlagen: " + (e?.message || e) +
      " – BOOT gedrückt halten, RST drücken, BOOT loslassen und erneut versuchen.",
      "err"
    );
  } finally {
    try { await transport.disconnect(); } catch { /* bereits getrennt */ }
    busy = false;
    flashBtn.disabled = monitorBtn.disabled = false;
  }
}

// ---------- Serieller Monitor (115200 Baud) ----------
async function startMonitor() {
  if (busy || monitor) return;
  let port;
  try {
    const known = await navigator.serial.getPorts();
    port = known.length === 1 ? known[0] : await navigator.serial.requestPort();
  } catch {
    setStatus("Kein Gerät gewählt.");
    return;
  }
  try {
    await port.open({ baudRate: 115200 });
  } catch (e) {
    setStatus("Port lässt sich nicht öffnen: " + e.message, "err");
    return;
  }
  // DTR/RTS so setzen, dass der Chip normal läuft (nicht im Bootloader hängen bleibt).
  try { await port.setSignals({ dataTerminalReady: false, requestToSend: false }); } catch { /* egal */ }

  terminal.clean();
  setStatus("Serielle Ausgabe läuft (115200 Baud).");
  monitorBtn.hidden = true;
  stopBtn.hidden = false;
  flashBtn.disabled = true;

  const decoder = new TextDecoder();
  const reader = port.readable.getReader();
  monitor = { port, reader, stopped: false };
  try {
    while (true) {
      const { value, done } = await reader.read();
      if (done) break;
      if (value) log(decoder.decode(value, { stream: true }), false);
    }
  } catch (e) {
    if (!monitor?.stopped) setStatus("Verbindung getrennt: " + e.message, "err");
  } finally {
    try { reader.releaseLock(); } catch { /* egal */ }
    try { await port.close(); } catch { /* egal */ }
    monitor = null;
    monitorBtn.hidden = false;
    stopBtn.hidden = true;
    flashBtn.disabled = !hasSerial;
  }
}

async function stopMonitor() {
  if (!monitor) return;
  monitor.stopped = true;
  try { await monitor.reader.cancel(); } catch { /* egal */ }
  // warten, bis die Leseschleife aufgeräumt hat
  for (let i = 0; i < 20 && monitor; i++) await new Promise((r) => setTimeout(r, 50));
  setStatus("Getrennt.");
}

flashBtn.addEventListener("click", flash);
monitorBtn.addEventListener("click", startMonitor);
stopBtn.addEventListener("click", stopMonitor);

loadImages();
