<div align="center">

```
  ____  ______   ____  _          _ _
 / ___||___  /  / ___|| |__   ___| | |
 \___ \   / /   \___ \| '_ \ / _ \ | |
  ___) | / /___  ___) | | | |  __/ | |
 |____/ /______||____/|_| |_|\___|_|_|
```

**A cross-platform, Bash-compatible shell written in modern C++17.**

Run the same Bash commands and scripts on **Windows, macOS, and Linux** — no WSL, no Cygwin, no compromises.

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-lightgrey.svg)]()
[![Build System](https://img.shields.io/badge/build-CMake%203.20%2B-orange.svg)]()

</div>

---

## The Problem SzShell Solves

If you work across Windows and Unix systems, you know the pain: a perfectly written Bash script runs flawlessly on macOS or Linux, then completely breaks on Windows. Tools like WSL help, but require an extra installation layer and don't feel native.

**SzShell is a native Windows shell that speaks Bash.** It runs `.sh` scripts, understands pipes and redirections, expands variables, and behaves like a real shell — compiled directly to a Windows `.exe` with no dependencies.

---

## Features

| Feature | Status |
|---|---|
| Interactive REPL with coloured prompt | ✅ |
| Pipes `cmd1 \| cmd2 \| cmd3` | ✅ |
| Output redirect `>` and append `>>` | ✅ |
| Input redirect `<` | ✅ |
| Stderr redirect `2>` | ✅ |
| Background jobs `cmd &` | ✅ |
| `&&` / `\|\|` / `;` command chaining | ✅ |
| `$VAR` and `${VAR}` variable expansion | ✅ |
| `$(...)` subshell / command substitution | ✅ |
| Single-quoted strings (no expansion) | ✅ |
| Double-quoted strings (`$VAR` expanded) | ✅ |
| `\n` `\t` escape sequences in `echo` | ✅ |
| `.sh` script execution | ✅ |
| Variable assignment (`NAME=value`) | ✅ |
| Aliases (`alias ll="ls -la"`) | ✅ |
| Command history saved to disk | ✅ |
| Startup config file (`~/.szshellrc`) | ✅ |
| ANSI colour prompt (`user@host:dir$`) | ✅ |
| **Windows** (MinGW-w64 / MSVC) | ✅ |
| **macOS** (clang++) | ✅ |
| **Linux** (GCC / clang++) | ✅ |

---

## Built-in Commands

These commands are implemented directly inside SzShell and work identically on every platform:

| Command | Description |
|---|---|
| `cd [dir]` | Change directory. Supports `~`, `-` (previous dir), and `~/path` |
| `pwd` | Print the current working directory |
| `echo [-n] [args...]` | Print text. `-n` suppresses trailing newline |
| `export [NAME=value]` | Export a variable to the environment for child processes |
| `unset NAME...` | Remove one or more variables |
| `env` | Print all current environment variables |
| `alias [name=value]` | Define a new alias, or list all aliases |
| `unalias name...` | Remove an alias |
| `source <file>` / `. <file>` | Execute a script file in the current shell context |
| `type <name>` | Show whether a name is a builtin, alias, or external binary |
| `history [n]` | Show the last `n` history entries (default: all) |
| `help` | Show the built-in help screen |
| `exit [code]` | Exit the shell with an optional exit code |
| `true` / `false` | Return exit code `0` or `1` |

---

## Getting Started

### Requirements

| Platform | Toolchain |
|---|---|
| **Windows** | MinGW-w64 with GCC 9+ **or** MSVC 2019+ |
| **macOS** | Xcode Command Line Tools (`clang++`) |
| **Linux** | GCC 9+ or Clang 10+ |

- CMake **3.20** or newer
- CLion (recommended) or any CMake-compatible IDE / terminal

---

### Building in CLion (Recommended)

1. **Clone or download** this repository and unzip it somewhere on your machine
2. Open **CLion** → `File` → `Open` → select the `SzShell/` folder (the one containing `CMakeLists.txt`)
3. CLion will detect the CMake project automatically — click **"Load CMake Project"** if prompted
4. Wait for indexing to finish (watch the progress bar at the bottom)
5. Make sure the run target in the top-right dropdown says **`szshell`**
6. Press **`Shift+F10`** (Windows/Linux) or **`Ctrl+R`** (macOS), or click the green **▶** button
7. SzShell will launch in CLion's built-in terminal

The compiled binary appears at:
```
cmake-build-debug/szshell.exe   (Windows)
cmake-build-debug/szshell       (macOS / Linux)
```

---

### Building from the Terminal

```bash
# Clone the repo
git clone https://github.com/Szymdows/SzShell.git
cd SzShell

# Configure and build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Run
./build/szshell          # macOS / Linux
.\build\szshell.exe      # Windows (PowerShell)
```

---

## Usage

```bash
# Start an interactive shell session
./szshell

# Run a .sh script
./szshell myscript.sh
./szshell myscript.sh arg1 arg2

# Execute a single command string inline
./szshell -c "echo Hello World"
./szshell -c "ls -la | grep .cpp"

# Print the version
./szshell --version

# Show help
./szshell --help
```

### Example session

```
  ____  ______   ____  _          _ _
 / ___||___  /  / ___|| |__   ___| | |
 \___ \   / /   \___ \| '_ \ / _ \ | |
  ___) | / /___  ___) | | | |  __/ | |
 |____/ /______||____/|_| |_|\___|_|_|
  v1.0.0  -- Cross-platform Bash-compatible shell
  Type help for built-in commands, exit to quit.

user@MYPC:~$ NAME=Alice
user@MYPC:~$ echo "Hello, $NAME!"
Hello, Alice!
user@MYPC:~$ export GREETING="Good morning"
user@MYPC:~$ echo $GREETING
Good morning
user@MYPC:~$ alias ll="ls -la"
user@MYPC:~$ ll
...
user@MYPC:~$ echo "one" > out.txt && echo "two" >> out.txt
user@MYPC:~$ exit
```

---

## Personalisation

Copy the example config to your home directory — SzShell sources it automatically every time it starts:

```bash
# macOS / Linux
cp scripts/szshellrc.example ~/.szshellrc

# Windows (PowerShell)
copy scripts\szshellrc.example $env:USERPROFILE\.szshellrc
```

The `.szshellrc` file supports any SzShell command — aliases, exports, and custom greetings:

```bash
# ~/.szshellrc

alias ll="ls -la"
alias ..="cd .."
alias gs="git status"

export EDITOR="code"

echo "SzShell ready."
```

---

## Project Structure

```
SzShell/
├── CMakeLists.txt          <- CMake build configuration
├── README.md               <- You are here
├── SECURITY.md             <- Security policy
├── include/
│   ├── common.h            <- Shared types: Token, Command, Pipeline, ExecResult
│   ├── shell.h             <- Top-level Shell class (REPL, eval, script runner)
│   ├── lexer.h             <- Tokeniser interface
│   ├── parser.h            <- Parser interface
│   ├── executor.h          <- Pipeline runner interface
│   ├── builtins.h          <- Built-in command dispatch table
│   ├── environment.h       <- Variable and alias storage
│   ├── history.h           <- Command history interface
│   └── platform.h          <- Cross-platform abstraction layer
├── src/
│   ├── main.cpp            <- Entry point, CLI argument handling
│   ├── shell.cpp           <- REPL loop, eval(), script runner
│   ├── lexer.cpp           <- Tokeniser: quoting, $VAR, $(...), escapes
│   ├── parser.cpp          <- Builds Pipeline/Command structs from tokens
│   ├── executor.cpp        <- Runs pipelines, &&/||/;, background jobs
│   ├── builtins.cpp        <- cd, echo, export, alias, history, source, ...
│   ├── environment.cpp     <- Variable + alias get/set/export
│   ├── history.cpp         <- History save/load (~/.szshell_history)
│   └── platform.cpp        <- fork+exec (Unix) / CreateProcess (Windows)
└── scripts/
    ├── test_features.sh    <- Feature test script (cross-platform)
    └── szshellrc.example   <- Sample startup config
```

---

## Architecture

SzShell follows a classic shell pipeline architecture:

```
  User input (or script file)
          |
          v
       LEXER
  Turns raw text into a flat list of Tokens.
  Handles: single/double quotes, $VAR expansion,
           $(...) subshell substitution, \ escapes.
          |
          v
       PARSER
  Turns tokens into a Script — a list of Statements,
  each containing a Pipeline of Commands with
  redirections, connectors (&&/||/;), and flags.
          |
          v
      EXECUTOR
  Walks the Script and runs each Pipeline.
  Handles: pipes between processes, &&/||/; logic,
           background jobs (&).
          |
     _____|_____
    |           |
 BUILTINS    platform::spawn()
 (cd, echo,  fork+exec on Unix
  export...) CreateProcess on Windows
```

The key design principle is **`platform.cpp` as the only place with `#ifdef`**. Every other file is platform-agnostic — all Windows vs Unix differences are hidden behind the `platform::` namespace.

---

## Roadmap

These features are planned or would make great first contributions:

- [ ] `readline`-style line editing (arrow keys, `Ctrl+A`/`E`/`R` history search)
- [ ] Tab completion for commands and file paths
- [ ] `if / then / else / elif / fi` control flow
- [ ] `for`, `while`, `until` loops
- [ ] Shell functions (`function name() { ... }`)
- [ ] Here-documents (`<< EOF`)
- [ ] Job control (`fg`, `bg`, `jobs`)
- [ ] Glob / wildcard expansion (`*.cpp`, `**/*.h`)
- [ ] Arithmetic expansion (`$(( 2 + 2 ))`)
- [ ] `set` builtin (`set -e`, `set -x` debug mode)
- [ ] Windows-native path handling improvements
- [ ] A test suite with automated CI (GitHub Actions)

---

## Contributing

Contributions of all sizes are welcome — from fixing a typo to implementing a whole new feature.

### How to contribute

1. **Fork** this repository on GitHub
2. **Create a branch** for your change:
   ```bash
   git checkout -b feature/tab-completion
   ```
3. **Make your changes.** Please keep each PR focused on one thing.
4. **Test your changes** on at least one platform. If you can test on multiple, even better.
5. **Commit** with a clear message:
   ```bash
   git commit -m "Add tab completion for built-in commands"
   ```
6. **Push** your branch and open a **Pull Request** against `main`

### Guidelines

- Follow the existing code style — C++17, 4-space indentation, clear comments
- All platform-specific code belongs in `platform.cpp` only — keep the rest of the codebase platform-agnostic
- New built-in commands go in `builtins.cpp` and must be registered in `Builtins::register_all()`
- If you're adding a significant feature, update `README.md` and the `help` output too
- Be kind and constructive in code review — this is a friendly open-source project

### Good first issues

If you're new to the codebase, these are approachable starting points:

- Add more built-in commands (`printf`, `read`, `test`/`[`)
- Improve error messages to be more descriptive
- Add a `--norc` flag to skip loading `.szshellrc`
- Write a GitHub Actions workflow to build on all three platforms automatically
- Improve `~/` tilde expansion to handle more edge cases

---

## License

SzShell is released under the **MIT License** — you are free to use, modify, and distribute it, including in commercial projects. See [`LICENSE`](LICENSE) for the full text.

---

## Security

Please do **not** report security vulnerabilities as public GitHub issues. See [`SECURITY.md`](SECURITY.md) for the responsible disclosure policy.

---

<div align="center">
Made with C++ — contributions welcome!
</div>
