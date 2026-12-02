// Runs the compiled C++ program (foodhub.wasm) in a background thread.
// - cout  -> sent to the page as text
// - cin   -> waits (blocks) until the page sends a typed line
// - files -> kept in memory; copies are sent to the page to save in localStorage

import { WASI, File, PreopenDirectory, Fd, ConsoleStdout, wasi } from "./wasi_shim.js";

let control;    // Int32Array: [0] = "line ready" flag, [1] = line length
let lineBytes;  // Uint8Array holding the typed line
let rootDir;    // the program's working folder (menu.txt, customers.txt, orders.txt)

const decoder = new TextDecoder();
let pendingOutput = "";

function flushOutput() {
  if (pendingOutput) {
    postMessage({ type: "out", text: pendingOutput });
    pendingOutput = "";
  }
}

function sendFiles() {
  const files = {};
  for (const [name, inode] of rootDir.dir.contents) {
    if (inode instanceof File) files[name] = decoder.decode(inode.data);
  }
  postMessage({ type: "files", files });
}

// Standard input: when the C++ program reads with cin/getline and nothing is
// buffered, ask the page for a line and wait until it arrives.
class Stdin extends Fd {
  constructor() {
    super();
    this.buffer = new Uint8Array(0);
  }
  fd_fdstat_get() {
    return { ret: 0, fdstat: new wasi.Fdstat(wasi.FILETYPE_CHARACTER_DEVICE, 0) };
  }
  fd_read(size) {
    if (this.buffer.length === 0) {
      flushOutput();
      sendFiles();
      postMessage({ type: "input" });
      Atomics.wait(control, 0, 0);                 // sleep until a line is ready
      const length = Atomics.load(control, 1);
      this.buffer = lineBytes.slice(0, length);
      Atomics.store(control, 0, 0);                // mark the slot as free again
    }
    const chunk = this.buffer.slice(0, size);
    this.buffer = this.buffer.slice(chunk.length);
    return { ret: 0, data: chunk };
  }
}

onmessage = async (event) => {
  const { sab, files } = event.data;
  control = new Int32Array(sab, 0, 2);
  lineBytes = new Uint8Array(sab, 8);

  // Recreate the saved text files inside the program's folder
  const encoder = new TextEncoder();
  const contents = new Map();
  for (const name of Object.keys(files || {})) {
    contents.set(name, new File(encoder.encode(files[name])));
  }
  rootDir = new PreopenDirectory(".", contents);

  const stdout = new ConsoleStdout((bytes) => {
    pendingOutput += decoder.decode(bytes, { stream: true });
    if (pendingOutput.length > 8192) flushOutput();
  });
  const stderr = new ConsoleStdout((bytes) => {
    pendingOutput += decoder.decode(bytes, { stream: true });
  });

  const runtime = new WASI(["FoodHub"], [], [new Stdin(), stdout, stderr, rootDir], { debug: false });

  let exitCode = 0;
  try {
    const response = await fetch("foodhub.wasm");
    const module = await WebAssembly.compile(await response.arrayBuffer());
    const instance = await WebAssembly.instantiate(module, {
      wasi_snapshot_preview1: runtime.wasiImport,
    });
    exitCode = runtime.start(instance);
  } catch (error) {
    flushOutput();
    postMessage({ type: "error", message: String(error && error.message ? error.message : error) });
    return;
  }

  flushOutput();
  sendFiles();
  postMessage({ type: "exit", code: exitCode });
};
