// Page logic: welcome page, console view, sending typed lines to the
// C++ program, and saving the program's text files in this browser.

const STORAGE_KEY = "foodhub-files-v2";
const LINE_SLOT_SIZE = 4096;

const landing = document.getElementById("landing");
const appView = document.getElementById("app");
const screen = document.getElementById("screen");
const form = document.getElementById("inputForm");
const inputBox = document.getElementById("inputBox");
const sendBtn = document.getElementById("sendBtn");
const statusEl = document.getElementById("status");
const filesDialog = document.getElementById("filesDialog");
const filesList = document.getElementById("filesList");
const quickKeys = document.querySelectorAll(".quick-keys button");

let worker = null;
let programRunning = false;
let sab, control, lineBytes;
let waitingForInput = false;
let queuedLines = [];
let currentFiles = loadFiles();

function loadFiles() {
  try {
    return JSON.parse(localStorage.getItem(STORAGE_KEY)) || {};
  } catch (e) {
    return {};
  }
}

function saveFiles(files) {
  currentFiles = files;
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(files));
  } catch (e) {
    /* storage unavailable: data lasts for this visit only */
  }
}

// ---------- switching between welcome page and console ----------
function showConsole() {
  landing.classList.add("hidden");
  appView.classList.remove("hidden");
  window.scrollTo(0, 0);
  if (!inputBox.disabled) inputBox.focus({ preventScroll: true });
}

function showLanding() {
  appView.classList.add("hidden");
  landing.classList.remove("hidden");
  window.scrollTo(0, 0);
}

// The welcome page buttons start the program and "type" the first choices.
// Main menu: 1 = Browse Menu, 3 = Sign In / Sign Up, 4 = Admin Section
function startFrom(kind, category) {
  showConsole();
  if (programRunning) return;   // keep the current session (cart, sign-in)
  let firstLines = [];
  if (kind === "browse") firstLines = ["1"];
  if (kind === "cat") firstLines = ["1", String(category)];
  if (kind === "account") firstLines = ["3"];
  if (kind === "admin") firstLines = ["4"];
  startProgram(firstLines);
}

document.querySelectorAll("[data-start]").forEach((button) => {
  button.addEventListener("click", () => startFrom(button.dataset.start, button.dataset.cat));
});
document.getElementById("homeBtn").addEventListener("click", showLanding);

// ---------- screen output ----------
let outputBuffer = "";
let flushScheduled = false;

function appendText(text, className) {
  if (className) {
    flushScreen();
    const span = document.createElement("span");
    span.className = className;
    span.textContent = text;
    screen.appendChild(span);
    scrollDown();
    return;
  }
  outputBuffer += text;
  if (!flushScheduled) {
    flushScheduled = true;
    requestAnimationFrame(flushScreen);
  }
}

function flushScreen() {
  flushScheduled = false;
  if (!outputBuffer) return;
  screen.appendChild(document.createTextNode(outputBuffer));
  outputBuffer = "";
  while (screen.childNodes.length > 1500) screen.removeChild(screen.firstChild);
  scrollDown();
}

function scrollDown() {
  screen.scrollTop = screen.scrollHeight;
}

function setStatus(text, waiting) {
  statusEl.textContent = text;
  statusEl.classList.toggle("waiting", !!waiting);
}

function setInputEnabled(enabled) {
  inputBox.disabled = !enabled;
  sendBtn.disabled = !enabled;
  quickKeys.forEach((b) => (b.disabled = !enabled));
  if (enabled && !appView.classList.contains("hidden")) inputBox.focus({ preventScroll: true });
}

// ---------- talking to the program ----------
function deliverLine(line) {
  const bytes = new TextEncoder().encode(line + "\n").slice(0, LINE_SLOT_SIZE);
  lineBytes.set(bytes);
  Atomics.store(control, 1, bytes.length);
  Atomics.store(control, 0, 1);
  Atomics.notify(control, 0);
  waitingForInput = false;
  setStatus("Running…", false);
}

function sendLine(line) {
  if (!programRunning) return;
  appendText(line + "\n", "typed");   // echo what the user typed, like a console
  if (waitingForInput) {
    deliverLine(line);
  } else {
    queuedLines.push(line);
  }
}

function startProgram(firstLines) {
  if (worker) worker.terminate();
  screen.textContent = "";
  queuedLines = [];
  waitingForInput = false;
  programRunning = false;

  if (!window.crossOriginIsolated || typeof SharedArrayBuffer === "undefined") {
    appendText(
      "This page needs cross-origin isolation to run the C++ program.\n" +
      "Deploy it with the included vercel.json (or serve.json for local testing).\n",
      "sys"
    );
    setStatus("Not supported", false);
    setInputEnabled(false);
    return;
  }

  sab = new SharedArrayBuffer(8 + LINE_SLOT_SIZE);
  control = new Int32Array(sab, 0, 2);
  lineBytes = new Uint8Array(sab, 8);

  worker = new Worker("worker.js", { type: "module" });
  worker.onmessage = (event) => {
    const msg = event.data;
    if (msg.type === "out") {
      appendText(msg.text);
    } else if (msg.type === "files") {
      saveFiles(msg.files);
    } else if (msg.type === "input") {
      if (queuedLines.length > 0) {
        deliverLine(queuedLines.shift());
      } else {
        waitingForInput = true;
        setStatus("Waiting for input", true);
        setInputEnabled(true);
      }
    } else if (msg.type === "exit") {
      programRunning = false;
      setInputEnabled(false);
      setStatus("Program ended", false);
      appendText("\n[Program finished. Press Restart or go Home to start again.]\n", "sys");
    } else if (msg.type === "error") {
      programRunning = false;
      setInputEnabled(false);
      setStatus("Error", false);
      appendText("\n[Could not run the program: " + msg.message + "]\n", "sys");
    }
  };
  worker.onerror = (e) => {
    setStatus("Error", false);
    appendText("\n[Worker error: " + (e.message || "unknown") + "]\n", "sys");
  };

  programRunning = true;
  setStatus("Starting…", false);
  setInputEnabled(true);
  worker.postMessage({ sab, files: currentFiles });
  (firstLines || []).forEach((line) => sendLine(line));
}

form.addEventListener("submit", (event) => {
  event.preventDefault();
  const line = inputBox.value;
  inputBox.value = "";
  sendLine(line);
  inputBox.focus({ preventScroll: true });
});

quickKeys.forEach((button) => {
  button.addEventListener("click", () => sendLine(button.dataset.key));
});

screen.addEventListener("click", () => {
  if (!inputBox.disabled && !window.getSelection().toString()) inputBox.focus({ preventScroll: true });
});

// ---------- buttons ----------
document.getElementById("restartBtn").addEventListener("click", () => startProgram([]));

document.getElementById("resetBtn").addEventListener("click", () => {
  if (!confirm("Delete all accounts, orders and menu changes saved in this browser?")) return;
  saveFiles({});
  try { localStorage.removeItem(STORAGE_KEY); } catch (e) { /* ignore */ }
  startProgram([]);
});

document.getElementById("filesBtn").addEventListener("click", () => {
  filesList.innerHTML = "";
  ["menu.txt", "customers.txt", "orders.txt"].forEach((name) => {
    const block = document.createElement("div");
    block.className = "file-block";
    const title = document.createElement("h3");
    title.textContent = name;
    const pre = document.createElement("pre");
    pre.textContent = currentFiles[name] ? currentFiles[name] : "(empty: not created yet)";
    block.appendChild(title);
    block.appendChild(pre);
    filesList.appendChild(block);
  });
  filesDialog.showModal();
});

document.getElementById("closeFiles").addEventListener("click", () => filesDialog.close());
