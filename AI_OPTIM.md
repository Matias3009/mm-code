# AI_OPTIM: optimization log

This file documents every change made to optimize mmcode for **speed** (faster
than Lua) and **low memory** (ESP32-class microcontrollers). Each function,
variable, type or flag that was created or changed has its own subtitle with:

- **What it does**
- **Why I chose it**

Back to the [README](README.md). API reference: [MINIDOC.md](MINIDOC.md).

---

## 1. Results

Same machine, same algorithm (count the primes below 200,000 by trial division),
best of 7 runs, measured with `make bench` (`bench/bench.py`).

### Speed and memory

| Version | `primes.mm` | Max RSS |
|---|---|---|
| Previous version, built by the old makefile (`-O0`) | 0.790 s | 3.9 MB |
| Previous version, built with `-O2` | 0.216 s | 3.7 MB |
| **This version (`make`)** | **0.054 s** (4× / 14.6× faster) | **2.0 MB** |
| Lua 5.4 | 0.109 s | 2.6 MB |
| Python 3.13 | 0.656 s | 10.7 MB |

| Benchmark | mmcode | Lua 5.4 | Python 3.13 |
|---|---|---|---|
| `primes` (modulo as `n - (n/d)*d`) | **0.060 s** (1.8× Lua) | 0.109 s | 0.656 s |
| `primes_mod` (new `mod` / Lua and Python `%`) | **0.050 s** (1.6× Lua) | 0.081 s | 0.554 s |
| Max RSS of the process | **1.9 MB** | 2.6 MB | 10.7 MB |

The times include starting the process. Inside the VM alone (`-t`), `primes.mm`
runs in about 60–68 ms.

### Size (what matters on a microcontroller)

| | Previous version | This version |
|---|---|---|
| Bytes per instruction (`T = int32_t`) | 12 (3 cells) | **8** (6 with `int16_t`) |
| `primes.mm` program | 244 bytes, inside data memory | **176 bytes**, apart from data |
| Interpreter machine code (32-bit `-Os`, `run()` + table) | n/a (needed exceptions, iostream, `std::function`) | **≈ 8 KB** |
| VM RAM, runtime-only, `mmcode<int32_t, 1024>` (32-bit) | ≈ 4.4 KB + heap | **4.2 KB, no heap** |
| Heap used while running | `std::function` objects | **0 bytes** |
| Lua 5.4 for comparison | `liblua` = 250 KB of code, ≈ 21 KB heap for an empty state | |

Verified: 71 unit checks and 14 examples pass in 64-bit and **32-bit** builds,
with `-fno-exceptions -fno-rtti`, and under AddressSanitizer + UBSan. It was
**not** compiled with the Xtensa (ESP32) toolchain, which isn't available here.

---

## 2. The big ideas

These are the design decisions behind the smaller changes listed afterwards.

1. **Code and data are stored separately (Harvard architecture).**
   The program can't overwrite itself, so every direct address and every jump
   target is checked **once**, when compiling or loading, and never again.
2. **Computed-goto dispatch (direct threading).** Each handler jumps straight
   to the next one, instead of going back through a `switch`.
3. **The program always ends in `hlt`.** The loop has no "end of program" test.
4. **Fused `cmp` + jump.** The compiler turns `cmp a b` followed by `jXX tag`
   into one instruction (when no tag points between them).
5. **Compact 8-byte instructions** with 16-bit addresses when `N <= 65536`.
6. **No exceptions, no RTTI, no heap and no iostream at runtime.** Errors are
   status codes. Everything has a fixed size chosen with template parameters.
7. **Runtime-only build.** The compiler can be removed (`MMCODE_NO_COMPILER`):
   programs are compiled on the PC, exported as a `const` C array (which lives
   in flash on the ESP32) and run with `load()`.
8. **No undefined behaviour.** Overflow wraps, shifts are masked,
   `INT_MIN / -1` is defined. A critical machine must never depend on UB.

---

## 3. Configuration flags (macros)

### `MMCODE_NO_COMPILER` (new)
- **What it does:** removes the text compiler (`initialize`, `compile`,
  `export_c`, the code buffer, names and line tables) and its includes
  (`<string>`, `<unordered_map>`, `<vector>`, `<charconv>`).
- **Why I chose it:** a microcontroller only needs to *run* programs. Without
  the compiler there is no heap use at all, about 4 KB less RAM (code buffer)
  and much less flash.

### `MMCODE_NO_LOG` (new)
- **What it does:** turns every error message into nothing.
- **Why I chose it:** removes the `stdio` dependency and the message strings
  from flash, for firmware that reads `status()` instead.

### `MMCODE_LOG(...)` (new)
- **What it does:** the single place where messages are printed
  (`fprintf(stderr, ...)` by default). It can be redefined before including.
- **Why I chose it:** replaces `std::cerr`. `<iostream>` adds a large amount of
  flash on a microcontroller (often 100 KB or more) plus static constructors;
  `fprintf` is already part of newlib, the ESP32's C library.

### `MMCODE_NO_COMPUTED_GOTO` (new) / `MMCODE_COMPUTED_GOTO` (new)
- **What it does:** `MMCODE_COMPUTED_GOTO` is 1 on GCC/Clang (labels as values).
  Defining `MMCODE_NO_COMPUTED_GOTO` switches to a portable `switch` loop.
- **Why I chose it:** computed goto was 1.5× faster than the `switch` here
  (0.060 s vs 0.090 s). Xtensa GCC supports it too. The fallback keeps the
  code valid for MSVC or other compilers (and it still beats Lua).

### `MMCODE_HOT` (new)
- **What it does:** attribute placed on `run()`. Default: `__attribute__((hot))`.
- **Why I chose it:** on the ESP32, `-DMMCODE_HOT=IRAM_ATTR` puts the
  interpreter loop in internal RAM, so it doesn't wait for the flash cache.

### `MMCODE_ARGS` (unchanged), `MMCODE_COMMENT_CHAR` (unchanged)
Still 8 argument cells and `#` for comments.

### `CHAR_SPACE` (removed)
- **What it does:** it was the whitespace set for `trim()`.
- **Why I chose it:** the new tokenizer checks whitespace directly while it
  scans the line once; a global macro with a generic name is no longer needed.

---

## 4. Types and constants

### `namespace mm` (new)
- **What it does:** holds `op`, `mode`, `cond`, `status`, `status_str` and the
  `OP_*` constants.
- **Why I chose it:** `op` and `cond` were global names that could collide with
  firmware code. The class keeps its name `mmcode`.

### `mm::op` (changed: added `MOD`, `XOR`; now `std::uint8_t`)
- **What it does:** the binary operations. Opcode = `op * 6 + mode`.
- **Why I chose it:** `mod` removes 3 instructions from every modulo (the
  `primes_mod` benchmark is 17% faster than `primes`). `xor` completes the bit
  operations. One byte is enough.

### `mm::mode` (new, replaces `MODE_R` and `MODE_L`)
- **What it does:** the 6 addressing modes: destination {Direct, Indirect} ×
  source {Direct, Raw `$`, Indirect `*`}: `DD, DR, DI, ID, IR, II`.
- **Why I chose it:** adds **reading through a pointer** (`mov x *p`), which
  the language lacked (it needed `cll load`). One opcode per mode means the
  handler knows its operands without testing bits at runtime.

### `mm::cond` (changed: now `enum class`, `std::uint8_t`)
- **What it does:** `EQ, NE, LT, GT, LE, GE` (signed comparison).
- **Why I chose it:** scoped and one byte, like the rest.

### `mm::OP_CMPJ`, `OP_JMP`, `OP_JCC`, `OP_CALL`, `OP_JSR`, `OP_RET`, `OP_HLT`, `OP_COUNT` (new, replace `BINARY_END` and `special_op`)
- **What it does:** the opcode map: 72 binary opcodes, 36 fused cmp+jump,
  `jmp`, 6 conditional jumps, `cll`, `jsr`, `ret`, `hlt` (119 in total, one byte).
- **Why I chose it:** one handler per opcode, a dense dispatch table, and a
  `static_assert` that it fits in a byte.

### `mm::status` (new)
- **What it does:** result of `run()`: `no_code, ok, halted, suspended,
  running, bounds, div_zero, stack_overflow, stack_underflow, bad_code,
  native_error`. `no_code` is 0.
- **Why I chose it:** replaces exceptions (ESP-IDF builds have them disabled by
  default, and they cost flash and time). `no_code = 0` makes an all-zero VM a
  valid empty VM, so a `static` VM goes to `.bss` (RAM only) instead of `.data`
  (RAM **and** a copy in flash).

### `mm::status_str(status)` (new)
- **What it does:** short English text for a status.
- **Why I chose it:** readable errors without exceptions' `what()`.

---

## 5. Template parameters

`template <typename T, std::size_t N, std::size_t C = 256, std::size_t F = 16, std::size_t S = 16, std::size_t A = N - MMCODE_ARGS> class mmcode`

### `C`: maximum instructions (new)
- **What it does:** size of the code buffer (`C * sizeof(instr)` bytes). In
  runtime-only builds it only sets the type of the jsr stack entries.
- **Why I chose it:** fixed, known RAM use: no `std::vector` growing at runtime.

### `F`: maximum native functions (new)
- **What it does:** size of the native function table (≤ 255).
- **Why I chose it:** replaces a `std::vector<std::function>` (heap) with a
  fixed array of plain pointers (4 bytes each on the ESP32).

### `S`: `jsr` stack depth (new)
- **What it does:** how many nested `jsr` calls are allowed.
- **Why I chose it:** subroutines need a return stack; 16 entries × 2 bytes =
  32 bytes. Overflow is a clean error, never memory corruption.

### `A`: first argument cell (new, replaces the `args_base` variable)
- **What it does:** where `[arg0]`..`[arg7]` live. Default: the last 8 cells.
- **Why I chose it:** as a compile-time constant, `arg(i)` is a fixed address,
  no runtime check of `args_base` is needed, and the VM can be all zeros
  (`.bss`). A `static_assert` checks that the 8 cells fit.

### `T`, `N` (unchanged meaning, new checks)
- **What it does:** `static_assert`s check that `T` is an integer (not `bool`),
  that it can hold every address (`N - 1`) and every jump target (`C`).
- **Why I chose it:** mistakes are found when compiling the firmware, not when
  running it.

---

## 6. Class types and variables

### `addr_t` (new)
- **What it does:** `uint16_t` if `N <= 65536`, otherwise `uint32_t`.
- **Why I chose it:** addresses take 2 bytes in every instruction on MCU-sized
  memories.

### `instr` (new)
- **What it does:** one instruction: `op` (1 byte), `aux` (1, padding),
  `a` (`addr_t`), `b` (`T`). 8 bytes for `int32_t`, 6 for `int16_t`.
- **Why I chose it:** 33% smaller than 3 cells of `T`; the opcode is read as
  one byte; the layout has no hidden padding; it can be a `const` array in flash.

### `native_fn` (changed: `void (*)(mmcode&)` instead of `std::function`)
- **What it does:** type of a native function.
- **Why I chose it:** `std::function` may allocate on the heap, is 32 bytes
  and calls through an extra indirection. A plain pointer is 4 bytes and is
  what an RTOS expects. Captureless lambdas still convert to it; context goes
  through `user`.

### `memory` (changed: data only, `{}` initialized)
- **What it does:** the data memory. All `N` cells belong to the program's data.
- **Why I chose it:** with the code apart, programs no longer have to keep
  their data away from the code, and code can't be corrupted by data writes.

### `args_base` (changed: `static constexpr` = `A`)
- **What it does:** first cell of the argument area, read-only.
- **Why I chose it:** see `A`. Existing code that reads `args_base` still works.

### `user` (new)
- **What it does:** a free `void*` for native functions (context, devices, counters).
- **Why I chose it:** replaces lambda captures without heap use.

### `code_`, `code_len_` (new)
- **What it does:** the program being run: the internal buffer or an external
  `const` array given to `load()`.
- **Why I chose it:** lets the program stay in flash without being copied to RAM.

### `pc_`, `sp_`, `ca_`, `cb_` (new; `ca_`/`cb_` replace `flag_zero`/`flag_borr`)
- **What it does:** state saved when `run()` stops, so it can resume.
  `ca_`/`cb_` are the two operands of the last `cmp`.
- **Why I chose it:** storing the operands makes `cmp` two plain stores; each
  conditional jump does one comparison. Inside `run()` they live in local
  variables (registers); members are only written when leaving.

### `error_pc_` (new)
- **What it does:** instruction that caused the last error.
- **Why I chose it:** errors can point to a line (host) or an instruction (MCU).

### `scratch_` (new)
- **What it does:** cell returned by `at()` when the address is out of range.
- **Why I chose it:** `at()` can't throw; returning a valid reference keeps the
  native function safe while the VM stops with `status::bounds`.

### `status_` (new; replaces `halted_` and `is_loaded`)
- **What it does:** current status (`running` while inside `run()`).
- **Why I chose it:** one byte covers loaded/halted/error/suspended.

### `nfuns_`, `funs_` (changed), `fun_names_` (new; replaces the `fun_names` map)
- **What it does:** fixed arrays of function pointers and names (`const char*`).
- **Why I chose it:** no heap, no `std::string` copies. The names are only kept
  when the compiler is enabled.

### `stack_` (new)
- **What it does:** return addresses for `jsr`/`ret` (`pc_t` entries).
- **Why I chose it:** subroutines with a fixed, tiny memory cost.

### `code_buf_` (new; compiler builds only)
- **What it does:** where `compile()` writes the program.
- **Why I chose it:** fixed size `C`; removed in runtime-only builds (where
  the program comes from `load()`), which saves `C * 8` bytes of RAM.

### `lines_` (new; compiler builds only)
- **What it does:** source line of every instruction.
- **Why I chose it:** runtime errors on the PC say `--in line: n`.

### `cctx` (new; replaces the members `var_names`, `tag_names`, `blind_tags`, `now_`, `end_`)
- **What it does:** compiler state that only exists while `compile()` runs.
- **Why I chose it:** the old maps lived in the object for its whole life; now
  they are freed automatically when compilation ends.

### `UT`, `UW`, `pc_t`, `SHIFT_MASK` (new, private)
- **What it does:** `UT` = unsigned `T`; `UW` = unsigned type for wrapping math
  (at least `unsigned`); `pc_t` = smallest type for an instruction index;
  `SHIFT_MASK` = bits of `T` minus 1.
- **Why I chose it:** `UW` avoids the classic trap where `int16_t * int16_t` is
  promoted to `int` and overflows (UB). `SHIFT_MASK` makes shifts defined.

### Removed: `is_loaded`, `halted_`, `now_`, `end_`, `var_names`, `tag_names`, `blind_tags`
Replaced as described above (`status_`, `cctx`, `code_len_`).

---

## 7. Methods

### `mmcode()` (changed: `= default`)
- **What it does:** creates an empty VM (all zeros).
- **Why I chose it:** no code to run at construction, and a `static` VM is
  constant-initialized into `.bss`.

### `initialize(const std::string&)` (changed)
- **What it does:** reads the whole file with `fopen`/`fread` and calls `compile()`.
  Logs an error if the file can't be opened.
- **Why I chose it:** `std::ifstream` pulls in iostream; the old version also
  returned `false` silently for a missing file.

### `compile(std::string_view)` (changed: public, takes text)
- **What it does:** compiles source text; every error is logged with its line;
  appends the final `hlt`, resolves jumps and validates the result.
- **Why I chose it:** compiling from a string works without a file system
  (MCUs, tests). Collecting all errors at once is friendlier.

### `export_c(FILE*, const char*)` (new)
- **What it does:** writes the bytecode as `static const MMCODE_VM::instr name[]`,
  with the native function order in a comment. `mmcode_test file.mm -o out.h`.
- **Why I chose it:** the PC compiles, the MCU only runs: the array goes to
  flash and the firmware doesn't need the compiler.

### `load(const instr*, std::size_t)` (new)
- **What it does:** validates an external program once and runs it in place.
- **Why I chose it:** zero-copy execution from flash, and the same safety
  guarantees as a compiled program.

### `run(std::uint32_t max_jumps = 0)` (new)
- **What it does:** the interpreter. Runs or resumes; with `max_jumps > 0`
  returns `status::suspended` after that many taken jumps.
- **Why I chose it:** on an RTOS a script must not block other tasks or the
  watchdog. Counting only *taken jumps* (every loop has one) costs nothing
  measurable (68.3 ms vs 68.3 ms in the benchmark) but bounds the time slice.

### `run_code()` (changed)
- **What it does:** runs to the end (resuming suspensions) and logs any error
  with its source line.
- **Why I chose it:** keeps the old simple API on top of `run()`.

### `reset()` (new)
- **What it does:** next `run()` starts from the first instruction.
- **Why I chose it:** to restart a suspended program; memory is kept.

### `register_fun(const char*, native_fn)` (changed)
- **What it does:** adds a function to the fixed table; rejects full tables,
  null functions and repeated names.
- **Why I chose it:** no `std::string` copy and no heap; the name is a literal.

### `arg(std::size_t)` (changed: inline, no check)
- **What it does:** `memory[A + (i % 8)]`.
- **Why I chose it:** `A` is validated at compile time, `i % 8` is a single AND,
  so it can never go out of memory and needs no branch.

### `at(I)` (changed: no exceptions)
- **What it does:** bounds-checked access; out of range sets `status::bounds`
  and returns `scratch_`.
- **Why I chose it:** safe for native functions without exceptions; the VM
  stops right after the native function returns.

### `halt()` (changed), `trap(status)` (new)
- **What it does:** stop the program from a native function, normally or with an error.
- **Why I chose it:** native code can report failures without exceptions.

### `status()`, `error_pc()`, `code()`, `code_size()` (new)
- **What it does:** read the last status, the failing instruction and the program.
- **Why I chose it:** the firmware needs this information without logs.

### `in_mem(T)` (new, private)
- **What it does:** `0 <= v < N`, with one comparison for unsigned types.
- **Why I chose it:** one shared, branch-cheap range check.

### `validate(const instr*, std::size_t, std::size_t&)` (new, private)
- **What it does:** checks opcodes, direct addresses, jump targets, function
  indexes, fused pairs, and that the program can't run past its end.
- **Why I chose it:** this is what allows the interpreter to skip those checks
  on every instruction. Compiled programs go through it too.

### `c_error(cctx&, const char*, ...)` (new, replaces `error_print`)
- **What it does:** printf-style error with the line number; marks the
  compilation as failed; returns `false`.
- **Why I chose it:** no `std::string` building for every message.

### `c_line(cctx&, std::string_view)` (new; replaces `convert_line`, `trim`, `separator`, `to_memory`, `var_bind`, `res_name`)
- **What it does:** one pass over the line: strips the comment, splits up to
  4 tokens (as `string_view`, no copies), finds the mnemonic in a `constexpr`
  table, and emits the instruction. Performs the cmp+jump fusion.
- **Why I chose it:** the old path copied the line several times and built a
  `std::vector<std::string>` per line. The fusion lives here because the
  compiler knows where tags are.

### `c_operand(cctx&, std::string_view, char&, T&)` (new; replaces `var_bind` and parts of `mem_wbinaries`)
- **What it does:** parses `600`, `$5`, `*600`, `[x]`, `$[x]`, `*[x]`; checks
  that addresses are `< N`.
- **Why I chose it:** this check is what makes direct addresses safe at runtime
  (the previous version could crash with `mov 600 100000000`).

### `c_number(cctx&, std::string_view, T&)` (new; replaces `parse_n` and `is_number`)
- **What it does:** decimal, `0x` hex, `0b` binary and `'c'` char literals
  (with `\n \t \r \0 \\ \'`), range-checked for `T`. Hex/binary accept any bit
  pattern of `T` (e.g. `0xFFFFFFFF`).
- **Why I chose it:** masks and characters are common on microcontrollers.

### `c_emit(cctx&, int, std::size_t, T)` (new, replaces `mem_w`), `c_emit_jump(...)` (new, replaces `mem_wdest`)
- **What it does:** append an instruction (always keeping a slot for the final
  `hlt`); jumps are recorded and resolved at the end.
- **Why I chose it:** same job as before, on the new instruction format.

### Removed: `mem_wbinaries`, `handle_tags`, `cmp_res`, `arith`
Their work moved into `c_line`, `compile` and the interpreter handlers.

---

## 8. Interpreter internals (`mmcode_defs.hpp`)

### `MM_TPL`, `MM_CLS`
- **What it does:** shorthand for the template header and class name.
- **Why I chose it:** six template parameters on every definition were unreadable.

### `MM_L`, `MM_NEXT`
- **What it does:** a handler label (`name:` or `case n:`) and "go to the next
  instruction" (`goto *tbl[ip->op]` or `continue`).
- **Why I chose it:** one source for both dispatch styles.

### `tbl` (static dispatch table in `run()`)
- **What it does:** address of each handler, indexed by opcode (`static const`,
  in flash). A `static_assert` checks it has `OP_COUNT` entries.
- **Why I chose it:** this is the computed goto. 476 bytes on 32-bit.

### `MM_DST_D`, `MM_DST_I`, `MM_SRC_D`, `MM_SRC_R`, `MM_SRC_I`
- **What it does:** load the destination pointer and the source value for each
  mode. Only the indirect ones (`*`) check the range.
- **Why I chose it:** direct addresses were validated before running.

### `MM_H`, `MM_H6`, `MM_HJ6`, `MM_JCC`
- **What it does:** generate a handler, the 6 modes of an operation, the fused
  cmp+jump handlers and the conditional jumps.
- **Why I chose it:** 119 small specialized handlers from about 40 lines.

### `MM_BUDGET`
- **What it does:** counts taken jumps for `run(max_jumps)`.
- **Why I chose it:** see `run()`.

### `MM_WRAP`, `MM_U`
- **What it does:** arithmetic in `UW` (unsigned) converted back to `T`.
- **Why I chose it:** wrapping arithmetic with the same machine instructions
  and no undefined behaviour.

### Local hot state in `run()`: `mem`, `code`, `ip`, `ca`, `cb`, `sp`, `budget`
- **What it does:** copies of the state in local variables; `ip` is a pointer.
- **Why I chose it:** the compiler keeps them in registers; using `this->` members
  would force memory reads and writes on each instruction.

### Error exits: `e_bounds`, `e_div0`, `e_stack_over`, `e_stack_under`, `e_bad`, `fail`, `e_suspend`
- **What it does:** set the status and the failing instruction, then return.
- **Why I chose it:** errors are rare: they live at the end, marked `[[unlikely]]`,
  out of the hot path.

---

## 9. Language changes

| Change | Before | Now | Why |
|---|---|---|---|
| Code and data | code at cell 0, inside `memory` | code apart; all cells are data | safety and speed (see §2) |
| Read through pointer | not possible (`cll load`) | `mov x *p`, `*[name]` as source | arrays and structures without natives |
| `mod`, `xor` | no | yes | fewer instructions, complete bit ops |
| Subroutines | no | `jsr tag` / `ret` (stack of `S`) | reusable code |
| `hlt` | only `cll halt` | `hlt` instruction | stop without a native function |
| Literals | decimal | decimal, `0x..`, `0b..`, `'c'` | masks and characters |
| Overflow | undefined behaviour | wraps around (two's complement) | no UB on a critical machine |
| Shifts | UB if `>= 32` | amount masked (`& 31`), like ARM/x86 | defined result |
| `div`/`mod` by `-1` of `INT_MIN` | crash (SIGFPE) | defined (`INT_MIN`, `0`) | no crash |
| Addresses `>= N` | runtime crash | compile error | found before running |
| `"..."` quotes | grouped words into one token | removed (`'c'` is the only quote) | not used by the language |
| More than 3 tokens | silently mis-compiled | error | |
| A jump before any `cmp` | used flags (false) | compares 0 with 0 | operands model |
| Errors | some printed, some ignored | every compile error with its line; runtime errors with line or instruction | |

---

## 10. Files

### `src/main.cpp` (changed)
- **What it does:** command line runner. New options `-s` (sizes) and
  `-o out.h` (export bytecode). Uses `printf`/`scanf`; the VM is `static`;
  `cll count` uses `user` instead of a lambda capture.
- **Why I chose it:** same reasons as the library: no iostream, no big objects
  on the stack.

### `makefile` (changed)
- **What it does:** `-O2 -Wextra` by default; targets `test`, `bench`,
  `embedded`, `minidoc`, `debug`; order-only directories; on Linux links
  `libstdc++` statically; `clean` only removes what it builds.
- **Why I chose it:** the old makefile built without optimization (14.6× slower),
  and `clean` deleted the whole `build/` folder (including `build/test`).
  Static `libstdc++` lowers the RSS from 3.6 MB to 1.9 MB.

### `tests/api_test.cpp`, `tests/run_tests.sh`, `tests/expected/` (new)
- **What it does:** 71 checks of the API, language and edge cases; every
  example against its expected output. `make test`.
- **Why I chose it:** critical software needs tests that run on every change.

### `bench/bench.py`, `bench/primes*.{mm,lua,py}` (new)
- **What it does:** the comparison with Lua and Python (`make bench`).
- **Why I chose it:** precise timer (`perf_counter`) and memory through GNU
  `time`, because a child of Python reports Python's own RSS.

### `embedded/runtime_only.cpp` (new)
- **What it does:** a firmware-like program: `MMCODE_NO_COMPILER`, bytecode from
  `program.h`, cooperative `run(10000)` loop. `make embedded`.
- **Why I chose it:** proves the MCU flow and measures its size.

### `tools/minidoc.py`, `MINIDOC.md` (new)
- **What it does:** builds the API reference from the `// (args)` comments of
  `src/mmcode.hpp` (`make minidoc`).
- **Why I chose it:** the `.minidoc` files from Emacs were empty, so the
  documentation is generated from the same comment format.

### `.gitignore` (changed)
- **What it does:** `*.o` (was `~.o`, a typo) and the generated `embedded/program.h`.

### `examples/01_hello.mm`, `examples/11_bubble_sort.mm` (changed), `examples/14_subroutines.mm` (new)
- **What it does:** hello uses char literals; bubble sort reads through
  pointers instead of `cll load`; the new example shows `jsr`/`ret` and `mod`.

---

## 11. ESP32 guide

| Resource | ESP32 | mmcode |
|---|---|---|
| SRAM | 520 KB (≈ 320 KB usable as DRAM) | `N × sizeof(T)` + `F × 4` + `S × 2` + ≈ 40 bytes |
| Flash | 4 MB typical | ≈ 8 KB interpreter + `8 × instructions` per program |
| Heap | shared with Wi-Fi, etc. | **0 bytes** at runtime |

Recommended setup:

```cpp
#define MMCODE_NO_COMPILER        // compile on the PC, run on the MCU
#define MMCODE_HOT IRAM_ATTR      // optional: interpreter loop in IRAM
#include "mmcode.hpp"
using MMCODE_VM = mmcode<int32_t, 4096, 1024>;   // 16 KB of data
#include "program.h"              // made with: mmcode_test prog.mm -o program.h
static MMCODE_VM vm;              // static: .bss, never on the task stack

extern "C" void app_main()
{
  vm.register_fun("print", fn_print);   // same order as on the PC
  vm.load(mm_program, sizeof mm_program / sizeof mm_program[0]);
  while (vm.run(10000) == mm::status::suspended)
    vTaskDelay(1);                      // other tasks and the watchdog run
}
```

- Use `int32_t` cells: the ESP32 has 32-bit multiply and divide in hardware;
  64-bit cells would be emulated in software.
- Keep the program in flash (`static const`, the default for `program.h`).
  If the flash cache is a bottleneck, copy it to a RAM array and `load()` that.
- The ESP-IDF default (`-fno-exceptions`) is supported: the runtime never throws.

---

## 12. Not done / next ideas

- Compile and measure on a real ESP32 (Xtensa) board.
- `ja`/`jb` (unsigned comparisons) and `push`/`pop` for a data stack.
- Superinstructions for frequent pairs (e.g. `mov` + `mul`).
- `src/run_code.bak` (an old backup of the first `run_code`) is no longer in the repository.
