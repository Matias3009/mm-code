# mmcode

A tiny assembly-like language and interpreter in a single C++ header.
Every instruction works **memory to memory** (there are no registers), and
programs can call C++ functions with `cll`.
<<<<<<< HEAD

```cpp
mmcode<int, 1024> vm;          // cell type, number of cells
vm.register_fun("print", [](auto& m) { std::cout << m.arg(0) << '\n'; });
=======
🟠 It runs about **2× faster than Lua 5.4** and is built to run on microcontrollers
(ESP32 class): no heap at runtime, no exceptions, about 8 KB of code.

> 🟠 marks what changed in the optimization work. Every change is explained in
> **[AI_OPTIM.md](AI_OPTIM.md)**. API reference: **[MINIDOC.md](MINIDOC.md)**.

```cpp
static mmcode<int, 1024> vm;   // 🟠 cell type, number of data cells (static: off the stack)
vm.register_fun("print", [](auto& m) { std::printf("%d\n", m.arg(0)); });
>>>>>>> 394d6b2 (Heavy AI optimization!)
vm.initialize("program.mm");   // compile
vm.run_code();                 // run
```

## Build

<<<<<<< HEAD
Needs `make` and a C++23 compiler (GCC 11 or newer; tested with GCC 13).
=======
Needs `make` and a C++23 compiler (GCC 11 or newer; tested with GCC 13 and Clang 18).
>>>>>>> 394d6b2 (Heavy AI optimization!)

```bash
make
```

```bash
<<<<<<< HEAD
./build/mmcode_test program.mm [-t] [cell ...]
```

- `-t` prints the compile and run times.
- `cell` prints `memory[cell]` after running, e.g. `./build/mmcode_test fib.mm 205`.

The makefile builds without optimizations. For a build about 3× faster:

```bash
rm -rf build objects && make CC="g++ -std=c++23 -Wall -O2"
```
=======
./build/mmcode_test program.mm [-t] [-s] [-o out.h] [cell ...]
```

- `-t` prints the compile and run times.
- 🟠 `-s` prints the program size and the VM size.
- 🟠 `-o out.h` exports the compiled program as a C array (for microcontrollers).
- `cell` prints `memory[cell]` after running, e.g. `./build/mmcode_test fib.mm 205`.

🟠 `make` now builds optimized (`-O2`). Other targets:

| Command | Does |
|---|---|
| 🟠 `make test` | unit tests + every example against its expected output |
| 🟠 `make bench` | the comparison with Lua and Python below |
| 🟠 `make embedded` | runtime-only build, like microcontroller firmware |
| 🟠 `make debug` | build with AddressSanitizer and UBSan |
| 🟠 `make minidoc` | regenerates [MINIDOC.md](MINIDOC.md) |
| `make clean` | 🟠 removes only the files it builds |
>>>>>>> 394d6b2 (Heavy AI optimization!)

To use it in your own project, include `src/mmcode.hpp` (it includes `mmcode_defs.hpp`).

## Cheatsheet

### Operands

| Syntax | Meaning | Allowed in |
|---|---|---|
| `600` | the cell `memory[600]` | destination, source |
| `$5` | the value 5 (immediate) | source only |
<<<<<<< HEAD
| `*600` | the cell whose address is in `memory[600]` | destination only |
| `[x]` | the address given to `x` with `res` | anywhere a number goes |
| `$[x]` | the address of `x` as a value (address-of) | source |
| `*[x]` | the cell `x` points to | destination |
=======
| `*600` | the cell whose address is in `memory[600]` | 🟠 destination **and source** |
| `[x]` | the address given to `x` with `res` | anywhere a number goes |
| `$[x]` | the address of `x` as a value (address-of) | source |
| `*[x]` | the cell `x` points to | 🟠 destination **and source** |

🟠 Numbers can be decimal (`-12`), hex (`0xFF`), binary (`0b1010`) or a character
(`'A'`, `'\n'`, `'\t'`, `'\0'`, `'\\'`, `'\''`). Addresses must be `< N`
(checked when compiling).
>>>>>>> 394d6b2 (Heavy AI optimization!)

### Instructions

`dst` is always the first operand: `add dst src` means `dst = dst + src`.

| Instruction | Does |
|---|---|
| `mov dst src` | `dst = src` |
<<<<<<< HEAD
| `add dst src` | `dst += src` |
| `sub dst src` | `dst -= src` |
| `mul dst src` | `dst *= src` |
| `div dst src` | `dst /= src` (integer division; error if `src` is 0) |
| `shl dst src` | `dst <<= src` |
| `shr dst src` | `dst >>= src` |
| `and dst src` | `dst &= src` |
| `aor dst src` | `dst \|= src` |
| `cmp a b` | compares `a` with `b` (signed) and sets the flags for the jumps |
=======
| `add dst src` | `dst += src` 🟠 (wraps around on overflow) |
| `sub dst src` | `dst -= src` 🟠 (wraps around on overflow) |
| `mul dst src` | `dst *= src` 🟠 (wraps around on overflow) |
| `div dst src` | `dst /= src` (integer division; error if `src` is 0) |
| 🟠 `mod dst src` | `dst %= src` (remainder; error if `src` is 0) |
| `shl dst src` | `dst <<= src` 🟠 (amount taken modulo the bits of the cell) |
| `shr dst src` | `dst >>= src` 🟠 (arithmetic; amount modulo the bits) |
| `and dst src` | `dst &= src` |
| `aor dst src` | `dst \|= src` |
| 🟠 `xor dst src` | `dst ^= src` |
| `cmp a b` | compares `a` with `b` (signed) 🟠 and remembers both for the jumps |
>>>>>>> 394d6b2 (Heavy AI optimization!)
| `jmp tag` | jumps to `tag` |
| `je` / `jne` `tag` | jumps if `a == b` / `a != b` |
| `jl` / `jle` `tag` | jumps if `a < b` / `a <= b` |
| `jg` / `jge` `tag` | jumps if `a > b` / `a >= b` |
<<<<<<< HEAD
=======
| 🟠 `jsr tag` | calls the subroutine at `tag` (saves the return point) |
| 🟠 `ret` | returns from the last `jsr` |
| 🟠 `hlt` | stops the program |
>>>>>>> 394d6b2 (Heavy AI optimization!)
| `cll name` | calls the C++ function registered as `name` |

### Directives

| Directive | Does |
|---|---|
| `res name 600` | gives the name `name` to cell 600 (use it as `[name]`) |
| `tag name` | marks a jump target (takes no memory) |
| `# text` | comment, from `#` to the end of the line |

### Rules

<<<<<<< HEAD
- The program is compiled into memory starting at cell 0 and runs from there.
  Keep your data in cells **after** the code; `res` warns if a name points inside it.
- `[arg0]` .. `[arg7]` are predefined names for the argument cells used by `cll`
  (the last 8 cells of memory). A native function reads its arguments there
  and writes its result in `[arg0]`.
- The program ends when it runs past its last instruction, when a native
  function calls `halt()`, or on a runtime error.
- Values and addresses are of the cell type (`int` in `main.cpp`).
=======
- 🟠 The program is stored **apart** from the data: every cell of `memory`
  (0 to N-1) is free for your data, and the program can't overwrite itself.
- `[arg0]` .. `[arg7]` are predefined names for the argument cells used by `cll`
  (the last 8 cells of memory, 🟠 or the template parameter `A`). A native
  function reads its arguments there and writes its result in `[arg0]`.
- The program ends when it runs past its last instruction, 🟠 at `hlt`, when a
  native function calls `halt()`, or on a runtime error (🟠 reported with its line).
- Values and addresses are of the cell type (🟠 `int32_t` in `main.cpp`).
>>>>>>> 394d6b2 (Heavy AI optimization!)

### Native functions in `main.cpp`

| Call | Does |
|---|---|
| `cll print` | prints `[arg0]` and a newline |
| `cll putc` | prints `[arg0]` as a character |
| `cll read` | reads an integer from stdin into `[arg0]` |
<<<<<<< HEAD
| `cll load` | `[arg0] = memory[[arg0]]` (reads through a pointer) |
=======
| `cll load` | `[arg0] = memory[[arg0]]` 🟠 (kept for old programs; `mov x *p` does it now) |
>>>>>>> 394d6b2 (Heavy AI optimization!)
| `cll dump` | prints `[arg1]` cells starting at address `[arg0]` |
| `cll halt` | stops the program |

### Example

```
# Euclid: gcd(1071, 462) = 21
res a 500
res b 501
res q 502

mov [a] $1071
mov [b] $462
tag loop
cmp [b] $0
je done
mov [q] [a]         # q = a mod b = a - (a / b) * b
div [q] [b]
mul [q] [b]
sub [a] [q]
mov [q] [a]         # swap a and b
mov [a] [b]
mov [b] [q]
jmp loop
tag done

mov [arg0] [a]
cll print
```

## Examples

<<<<<<< HEAD
The `examples/` folder has 13 programs. Run any of them with:
=======
The `examples/` folder has 🟠 14 programs. Run any of them with:
>>>>>>> 394d6b2 (Heavy AI optimization!)

```bash
./build/mmcode_test examples/02_factorial.mm
```

| File | What it does | Output |
|---|---|---|
<<<<<<< HEAD
| `01_hello.mm` | prints text with `cll putc` | `Hola!` |
=======
| `01_hello.mm` | prints text with `cll putc` 🟠 and char literals | `Hola!` |
>>>>>>> 394d6b2 (Heavy AI optimization!)
| `02_factorial.mm` | 10! | 3628800 |
| `03_fibonacci.mm` | first 20 Fibonacci numbers | 0 1 1 2 … 4181 |
| `04_gcd.mm` | Euclid, gcd(1071, 462) | 21 |
| `05_first_primes.mm` | first 10 primes, then stops with `cll halt` | 2 3 5 … 29 |
| `06_collatz.mm` | Collatz steps for 27 | 111 |
| `07_isqrt.mm` | integer square root of 123456789 (Newton) | 11111 |
| `08_popcount.mm` | number of 1 bits in 1000000 | 7 |
| `09_power.mm` | fast exponentiation, 3^13 | 1594323 |
| `10_squares_array.mm` | fills an array through a pointer, then `cll dump` | 0 1 4 … 81 |
<<<<<<< HEAD
| `11_bubble_sort.mm` | sorts 8 numbers, reading them with `cll load` | -8 0 3 14 15 29 42 71 |
| `12_read_sum.mm` | reads numbers from stdin until 0 and prints the sum | the sum |
| `13_fibonacci_n.mm` | `fibonacci(n)`: the n-th Fibonacci number (n = 30) | 832040 |

They use the native functions registered in `main.cpp`.

## Comparison with Python and Lua

The same algorithm (count the primes below 200,000 by trial division,
with the same operations and loops) in all three. Best of 5 runs on
Linux x86-64 with GCC 13.3. All three print 17984.

| | Time | Memory (max RSS) |
|---|---|---|
| mmcode, `make` (no optimization) | 0.75 s | 3.9 MB |
| mmcode, `-O2` | **0.24 s** | 3.8 MB |
| Python 3.13 | 0.74 s | 10.5 MB |
| Lua 5.4 | 0.12 s | 2.6 MB |

- mmcode built with `-O2` is about **3× faster than Python** and uses about a third of its memory.
- Lua 5.4 is still about **2× faster**: it has `%` and a fused compare-and-jump,
  so it runs fewer instructions for the same work (mmcode needs 4 to compute a modulo).
- Most of the memory is the C++ runtime. The mmcode VM itself is
  `N × sizeof(T)` bytes, which is 4 KB in `main.cpp`.
=======
| `11_bubble_sort.mm` | sorts 8 numbers, 🟠 reading them through pointers (`*[p]`) | -8 0 3 14 15 29 42 71 |
| `12_read_sum.mm` | reads numbers from stdin until 0 and prints the sum | the sum |
| `13_fibonacci_n.mm` | `fibonacci(n)`: the n-th Fibonacci number (n = 30) | 832040 |
| 🟠 `14_subroutines.mm` | `jsr`/`ret` subroutines and `mod`: three gcds | 21 12 1 |

They use the native functions registered in `main.cpp`.

## 🟠 Microcontrollers (ESP32)

Compile on the PC, run on the board. The firmware only needs the runtime:

```bash
./build/mmcode_test prog.mm -o program.h
```

```cpp
#define MMCODE_NO_COMPILER           // runtime only: no heap, no exceptions
#include "mmcode.hpp"
using MMCODE_VM = mmcode<int32_t, 1024>;
#include "program.h"                 // const array: stays in flash
static MMCODE_VM vm;                 // static: never on the task stack

// in app_main(): register the same functions in the same order, then
vm.load(mm_program, sizeof mm_program / sizeof mm_program[0]);
while (vm.run(10000) == mm::status::suspended)   // run in slices
  vTaskDelay(1);                                  // let other tasks run
```

RAM = `N × sizeof(T)` + about 150 bytes (4.2 KB for 1024 `int32_t` cells).
Each instruction takes 8 bytes of flash. See `embedded/runtime_only.cpp` and
the ESP32 guide in [AI_OPTIM.md](AI_OPTIM.md#11-esp32-guide).

## Comparison with Python and Lua

🟠 Re-measured with this version (`make bench`). The same algorithm (count the
primes below 200,000 by trial division) in all three, best of 7 runs on
Linux x86-64 with GCC 13.3. All three print 17984.

| | `primes` | `primes_mod` | Memory (max RSS) |
|---|---|---|---|
| 🟠 mmcode (`make`) | **0.060 s** | **0.050 s** | **1.9 MB** |
| Lua 5.4 | 0.109 s | 0.081 s | 2.6 MB |
| Python 3.13 | 0.656 s | 0.554 s | 10.7 MB |

- `primes` computes the modulo as `n - (n / d) * d` in all three languages;
  `primes_mod` uses 🟠 `mod` in mmcode and `%` in Lua and Python.
- 🟠 mmcode is **1.6–1.8× faster than Lua** and **11× faster than Python**,
  and uses the least memory of the three.
- 🟠 The previous version took 0.216 s with `-O2` (0.790 s with the old makefile):
  this one is 4× faster.
- 🟠 On a microcontroller the difference is bigger: the mmcode runtime is about
  8 KB of code and needs no heap; Lua needs about 250 KB of code and 21 KB of heap
  for an empty state.
>>>>>>> 394d6b2 (Heavy AI optimization!)

## Syntax compared with other assembly languages

mmcode works on memory; x86 and ARM work on registers (`eax`, `r0`, ...).

| Operation | mmcode | x86 (Intel) | x86 (AT&T) | ARM | Thumb |
|---|---|---|---|---|---|
| `a = 5` | `mov [a] $5` | `mov eax, 5` | `movl $5, %eax` | `mov r0, #5` | `movs r0, #5` |
| `a += b` | `add [a] [b]` | `add eax, ebx` | `addl %ebx, %eax` | `add r0, r0, r1` | `adds r0, r1` |
| `*p = a` | `mov *[p] [a]` | `mov [ebx], eax` | `movl %eax, (%ebx)` | `str r0, [r1]` | `str r0, [r1]` |
<<<<<<< HEAD
| `if (a < 10) goto loop` | `cmp [a] $10`<br>`jl loop` | `cmp eax, 10`<br>`jl loop` | `cmpl $10, %eax`<br>`jl loop` | `cmp r0, #10`<br>`blt loop` | `cmp r0, #10`<br>`blt loop` |
=======
| 🟠 `a = *p` | `mov [a] *[p]` | `mov eax, [ebx]` | `movl (%ebx), %eax` | `ldr r0, [r1]` | `ldr r0, [r1]` |
| `if (a < 10) goto loop` | `cmp [a] $10`<br>`jl loop` | `cmp eax, 10`<br>`jl loop` | `cmpl $10, %eax`<br>`jl loop` | `cmp r0, #10`<br>`blt loop` | `cmp r0, #10`<br>`blt loop` |
| 🟠 call / return | `jsr f`<br>`ret` | `call f`<br>`ret` | `call f`<br>`ret` | `bl f`<br>`bx lr` | `bl f`<br>`bx lr` |
>>>>>>> 394d6b2 (Heavy AI optimization!)
| label | `tag loop` | `loop:` | `loop:` | `loop:` | `loop:` |
| call the host | `cll print` | `syscall` | `syscall` | `svc #0` | `svc #0` |
| comment | `# text` | `; text` | `# text` | `@ text` | `@ text` |

- Operand order is `dst src`, like Intel x86 (AT&T is `src, dst`).
- Both mmcode operands can be memory. x86 allows only one memory operand, and
  ARM/Thumb can only touch memory with `ldr`/`str`.
<<<<<<< HEAD
- mmcode has no stack (`push`/`pop`/`call`/`ret`), no registers, and can't read
  through a pointer (only write, with `*`).
=======
- 🟠 mmcode has no registers and no data stack (`push`/`pop`), but it can read and
  write through pointers (`*`) and call subroutines (`jsr`/`ret`).
>>>>>>> 394d6b2 (Heavy AI optimization!)

## License

GPL-3.0. See [LICENSE](LICENSE).
