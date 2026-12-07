# FoodHub on Vercel (C++ → WebAssembly)

The **same `FoodHub.cpp`** console program, compiled to WebAssembly so it runs in a web browser. Visitors land on a **Welcome to FoodHub** page. **Browse Menu**, the menu cards, **Sign In / Sign Up** and **Admin Login** start the C++ program and jump straight to that screen. The program runs in a console-style window: `cout` output appears on screen, and what you type (or tap on the number buttons) is sent to `cin`.

## What's in this folder

| File | Purpose |
|---|---|
| `FoodHub.cpp` | Your C++ program, **unchanged** |
| `wasm_fstream_support.cpp` | 6-line helper for the web build only. It adds `ifstream`/`ofstream` support that the WebAssembly C++ library leaves out. |
| `foodhub.wasm` | The compiled program, already built and ready to deploy |
| `index.html`, `style.css`, `app.js` | The website: welcome page, console window, number buttons |
| `worker.js` | Runs `foodhub.wasm` in the background. It connects `cin`, `cout` and the text files. |
| `wasi_shim.js`, `wasi.js`, `wasi_defs.js`, `fd.js`, `fs_mem.js`, `fs_opfs.js`, `debug.js`, `strace.js` | Small open-source library (browser_wasi_shim, MIT/Apache) that lets WebAssembly programs use files and the console in a browser |
| `vercel.json` | Required headers. **Don't delete this file.** |
| `build.sh` | Rebuilds `foodhub.wasm` if you change the C++ code |

## Deploy to Vercel

You don't need a build step. Vercel serves the folder as it is.

**Option A: GitHub (recommended)**
1. Create a new GitHub repository and upload **all files in this folder** (there are no subfolders).
2. Go to vercel.com → **Add New… → Project** → import the repository.
3. Set Framework Preset to **Other**. Leave Build Command and Output Directory empty.
4. Click **Deploy**. Your site will be at `https://your-project.vercel.app`.

**Option B: Vercel CLI**
```bash
npm install -g vercel
cd foodhub-web
vercel          # answer the questions; choose "Other" as the framework
vercel --prod   # publish the production URL
```

## Test on your own computer before deploying

The page needs special headers, so double-clicking `index.html` **won't** work. Run a small local server instead (the included `serve.json` sets the headers):
```bash
npx serve .
```
Then open the address it shows, usually http://localhost:3000.

## If you change FoodHub.cpp

Rebuild the `.wasm` file, then redeploy (or push to GitHub):
```bash
pip install ziglang
./build.sh            # Windows: run the python3 command inside build.sh
```

## How it works (for your demo)

1. The C++ code is compiled to **WebAssembly** (`.wasm`), a format that browsers can run at near-native speed.
2. When the program reads with `cin`, `worker.js` pauses it until you press Enter. Then it hands the program your line.
3. When the program writes `menu.txt`, `customers.txt` or `orders.txt` with `ofstream`, the files are stored in an in-memory folder. A copy is also saved in the browser's localStorage, so data survives page reloads.
4. Click **Data files** on the page to show your examiner the actual text files the program created.

**Note:** data is stored per browser. Each visitor gets their own menu, accounts and orders. **Reset data** clears them.
