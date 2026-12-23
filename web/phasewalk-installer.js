import { Updater } from "./vendor/fm1-base/fm1ota.js";
import {
  checkUfw,
  logicalImage,
  productOf,
  sha256hex,
  ufwEntries,
} from "./vendor/fm1-base/fm1pkg.js";

const PACKAGE_URL = "./downloads/phasewalk-usb.fwsc";
const EXPECTED_PRODUCT = "${package_identity}";
const RELEASE_VERSION = "${version}";
const SPLASH_VERSION = "${version}";
const EXPECTED_PACKAGE_BYTES = null;
const EXPECTED_PACKAGE_SHA256 = null;

const root = document.querySelector("#phasewalk-installer");
if (!root) throw new Error("Phasewalk installer root is missing");

const fileInput = document.querySelector("#phasewalk-package-file");
const prepareButton = document.querySelector("#phasewalk-prepare");
const connectButton = document.querySelector("#phasewalk-connect");
const installButton = document.querySelector("#phasewalk-install");
const status = document.querySelector("#phasewalk-package-status");
const progress = document.querySelector("#phasewalk-progress");
const logOutput = document.querySelector("#phasewalk-log");

const state = {
  bytes: null,
  image: null,
  product: null,
  sha256: null,
  access: null,
  device: null,
  installing: false,
};

function say(message) {
  status.textContent = message;
}

function log(message) {
  logOutput.textContent += `${message}\n`;
  logOutput.scrollTop = logOutput.scrollHeight;
}

function formatBytes(value) {
  return `${value.toLocaleString()} bytes`;
}

function resetDeviceState() {
  if (state.device && state.device.link) state.device.link.close();
  state.access = null;
  state.device = null;
  connectButton.disabled = true;
  installButton.disabled = true;
}

function updateInstallAvailability() {
  installButton.disabled = state.installing
    || !state.image
    || !state.access
    || !state.device;
}

async function validatePackage(bytes) {
  if (!(bytes instanceof Uint8Array))
    throw new Error("the selected file could not be read");
  if (bytes.byteLength !== EXPECTED_PACKAGE_BYTES)
    throw new Error(`wrong package size: ${formatBytes(bytes.byteLength)}`);

  const sha256 = await sha256hex(bytes);
  if (sha256 !== EXPECTED_PACKAGE_SHA256)
    throw new Error(`package SHA-256 does not match the Phasewalk release: ${sha256}`);

  const product = productOf(bytes);
  if (product !== EXPECTED_PRODUCT)
    throw new Error(`unexpected FM-1 package identity: ${product || "(none)"}`);

  const image = logicalImage(bytes);
  checkUfw(image);
  const entries = ufwEntries(image);
  if (!entries[0] || entries[0].off !== 0x400 || entries[0].len !== 0x93000)
    throw new Error("package application layout is not the validated FM-1 application layout");
  if (!entries[100])
    throw new Error("package has no update-loader entry");

  return { bytes, image, product, sha256 };
}

async function prepare(bytes, source) {
  say(`Checking ${source}…`);
  log(`Package source: ${source}`);
  const checked = await validatePackage(bytes);
  Object.assign(state, checked);
  resetDeviceState();
  connectButton.disabled = !navigator.requestMIDIAccess;
  say(`Phasewalk package verified: ${formatBytes(bytes.byteLength)}, ${checked.product}`);
  log(`SHA-256: ${checked.sha256}`);
  log("UFW integrity and validated application layout: OK");
  if (!navigator.requestMIDIAccess)
    log("Web MIDI is unavailable. Use Chrome or Edge over HTTPS.");
}

async function readSelectedFile() {
  const file = fileInput.files && fileInput.files[0];
  if (!file) throw new Error("choose a .fwsc file first");
  return prepare(new Uint8Array(await file.arrayBuffer()), file.name);
}

async function loadReleasePackage() {
  try {
    const response = await fetch(PACKAGE_URL, { cache: "no-store" });
    if (!response.ok) throw new Error(`release download returned HTTP ${response.status}`);
    await prepare(new Uint8Array(await response.arrayBuffer()), `Phasewalk v${RELEASE_VERSION} package`);
  } catch (error) {
    resetDeviceState();
    say("Choose phasewalk-usb.fwsc to load the verified release package.");
    log(`Automatic package load: ${error.message}`);
  }
}

async function requestAccess() {
  if (!navigator.requestMIDIAccess)
    throw new Error("Web MIDI is unavailable; use Chrome or Edge over HTTPS");
  state.access = await navigator.requestMIDIAccess({ sysex: true });
  const updater = new Updater(state.access, (message) => log(message));
  const device = await updater.findAny((id) => !/^ota-/i.test(id.text));
  if (!device) {
    state.access = null;
    throw new Error("FM-1 not found; connect it by USB and close other MIDI applications");
  }
  state.device = device;
  log(`FM-1 identity: ${device.id.text}`);
  if (device.id.model !== "FM-1")
    throw new Error(`unsupported device identity: ${device.id.text}`);
  say(`FM-1 found: ${device.id.text}. The application-only update is ready.`);
  updateInstallAvailability();
}

function onStep(step, a, b, percent) {
  const labels = {
    start: `Connected to ${a}`,
    verify: `Reading current application (${a} requests, ${b} bytes)`,
    loader: "Waiting for the update loader",
    mode: `Write mode: ${a}`,
    write: `Writing and verifying (${percent ?? 0}%)`,
    reboot: "Waiting for Phasewalk to restart",
    done: `Installed and verified: ${a}`,
  };
  log(labels[step] || `${step} ${a ?? ""} ${b ?? ""}`);
  if (typeof percent === "number") {
    progress.hidden = false;
    progress.value = percent;
  }
  say(labels[step] || "Working…");
}

async function install() {
  if (!state.image || !state.access || !state.device)
    throw new Error("check the package and FM-1 connection first");
  if (state.installing) return;

  state.installing = true;
  prepareButton.disabled = true;
  connectButton.disabled = true;
  installButton.disabled = true;
  progress.hidden = false;
  progress.value = 0;
  log("Starting Phasewalk application update; bootloader installation is disabled.");
  try {
    const updater = new Updater(state.access, (message) => log(message));
    await updater.stages(state.device, state.image, state.product, onStep);
    say(`Done. Power-cycle the FM-1 and confirm VERSION: ${SPLASH_VERSION} on the splash screen.`);
    progress.value = 100;
    updater.unwatch();
  } finally {
    state.installing = false;
    prepareButton.disabled = false;
    resetDeviceState();
  }
}

prepareButton.addEventListener("click", async () => {
  try {
    await readSelectedFile();
  } catch (error) {
    say(error.message);
    log(`Package check failed: ${error.message}`);
  }
});

fileInput.addEventListener("change", () => {
  if (fileInput.files && fileInput.files[0]) prepareButton.click();
});

connectButton.addEventListener("click", async () => {
  try {
    connectButton.disabled = true;
    await requestAccess();
  } catch (error) {
    resetDeviceState();
    say(error.message);
    log(`Connection failed: ${error.message}`);
  }
});

installButton.addEventListener("click", async () => {
  try {
    await install();
  } catch (error) {
    say(`Install stopped: ${error.message}`);
    log(`Install stopped: ${error.message}`);
    state.installing = false;
    prepareButton.disabled = false;
    resetDeviceState();
  }
});

if (!navigator.requestMIDIAccess)
  log("Web MIDI is unavailable. Use Chrome or Edge over HTTPS.");
loadReleasePackage();
