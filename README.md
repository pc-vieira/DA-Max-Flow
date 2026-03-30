# Scientific Conference Organization Tool

## Build

Start from the project root (`DA-Max-Flow`).

**Linux / macOS**
```bash
mkdir build && cd build
cmake ..
make
```

**Windows** (requires CMake and a C++ compiler — MinGW or MSVC)
```bat
mkdir build
cd build
cmake ..
cmake --build .
```

> If you are using MinGW on Windows, replace `cmake ..` with `cmake .. -G "MinGW Makefiles"` and `cmake --build .` with `mingw32-make`.

---

## Running — Interactive Menu

**Linux / macOS**
```bash
cd build
./DA_Max_Flow
```

**Windows**
```bat
cd build
.\DA_Max_Flow.exe
```

When prompted to load a file, use a path relative to the executable:
```
../data/input/dataset1.csv
```

---

## Running — Batch Mode

**Linux / macOS**
```bash
cd scripts
bash bash.sh
```

**Windows** (requires Git Bash or WSL)
```bash
cd scripts
bash bash.sh
```

Without Git Bash or WSL, open `bash.sh` and run the commands it contains manually in a terminal.

---

## Checking Results

**Linux / macOS**
```bash
cd scripts
bash check.sh
```

**Windows** (requires Git Bash or WSL)
```bash
cd scripts
bash check.sh
```