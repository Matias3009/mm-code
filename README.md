# mmcode

A tiny assembly-like language and interpreter in a single C++ header.
Every instruction works **memory to memory** (there are no registers), and
programs can call C++ functions with `cll`.

```cpp
mmcode<int, 1024> vm;          // cell type, number of cells
vm.register_fun("print", [](auto& m) { std::cout << m.arg(0) << '\n'; });
vm.initialize("program.mm");   // compile
vm.run_code();                 // run
```

## Build

Needs `make` and a C++23 compiler (GCC 11 or newer; tested with GCC 13).

```bash
make
```

```bash
./build/mmcode_test program.mm [-t] [cell ...]
```

- `-t` prints the compile and run times.
- `cell` prints `memory[cell]` after running, e.g. `./build/mmcode_test fib.mm 205`.

The makefile builds without optimizations. For a build about 3× faster:

```bash
rm -rf build objects && make CC="g++ -std=c++23 -Wall -O2"
```

To use it in your own project, include `src/mmcode.hpp` (it includes `mmcode_defs.hpp`).

## Cheatsheet

### Operands

| Syntax | Meaning | Allowed in |
|---|---|---|
| `600` | the cell `memory[600]` | destination, source |
| `$5` | the value 5 (immediate) | source only |
| `*600` | the cell whose address is in `memory[600]` | destination only |
| `[x]` | the address given to `x` with `res` | anywhere a number goes |
| `$[x]` | the address of `x` as a value (address-of) | source |
| `*[x]` | the cell `x` points to | destination |

### Instructions

`dst` is always the first operand: `add dst src` means `dst = dst + src`.

| Instruction | Does |
|---|---|
| `mov dst src` | `dst = src` |
| `add dst src` | `dst += src` |
| `sub dst src` | `dst -= src` |
| `mul dst src` | `dst *= src` |
| `div dst src` | `dst /= src` (integer division; error if `src` is 0) |
| `shl dst src` | `dst <<= src` |
| `shr dst src` | `dst >>= src` |
| `and dst src` | `dst &= src` |
| `aor dst src` | `dst \|= src` |
| `cmp a b` | compares `a` with `b` (signed) and sets the flags for the jumps |
| `jmp tag` | jumps to `tag` |
| `je` / `jne` `tag` | jumps if `a == b` / `a != b` |
| `jl` / `jle` `tag` | jumps if `a < b` / `a <= b` |
| `jg` / `jge` `tag` | jumps if `a > b` / `a >= b` |
| `cll name` | calls the C++ function registered as `name` |

### Directives

| Directive | Does |
|---|---|
| `res name 600` | gives the name `name` to cell 600 (use it as `[name]`) |
| `tag name` | marks a jump target (takes no memory) |
| `# text` | comment, from `#` to the end of the line |

### Rules

- The program is compiled into memory starting at cell 0 and runs from there.
  Keep your data in cells **after** the code; `res` warns if a name points inside it.
- `[arg0]` .. `[arg7]` are predefined names for the argument cells used by `cll`
  (the last 8 cells of memory). A native function reads its arguments there
  and writes its result in `[arg0]`.
- The program ends when it runs past its last instruction, when a native
  function calls `halt()`, or on a runtime error.
- Values and addresses are of the cell type (`int` in `main.cpp`).

### Native functions in `main.cpp`

| Call | Does |
|---|---|
| `cll print` | prints `[arg0]` and a newline |
| `cll putc` | prints `[arg0]` as a character |
| `cll read` | reads an integer from stdin into `[arg0]` |
| `cll load` | `[arg0] = memory[[arg0]]` (reads through a pointer) |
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

The `examples/` folder has 13 programs. Run any of them with:

```bash
./build/mmcode_test examples/02_factorial.mm
```

| File | What it does | Output |
|---|---|---|
| `01_hello.mm` | prints text with `cll putc` | `Hola!` |
| `02_factorial.mm` | 10! | 3628800 |
| `03_fibonacci.mm` | first 20 Fibonacci numbers | 0 1 1 2 … 4181 |
| `04_gcd.mm` | Euclid, gcd(1071, 462) | 21 |
| `05_first_primes.mm` | first 10 primes, then stops with `cll halt` | 2 3 5 … 29 |
| `06_collatz.mm` | Collatz steps for 27 | 111 |
| `07_isqrt.mm` | integer square root of 123456789 (Newton) | 11111 |
| `08_popcount.mm` | number of 1 bits in 1000000 | 7 |
| `09_power.mm` | fast exponentiation, 3^13 | 1594323 |
| `10_squares_array.mm` | fills an array through a pointer, then `cll dump` | 0 1 4 … 81 |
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

## Syntax compared with other assembly languages

mmcode works on memory; x86 and ARM work on registers (`eax`, `r0`, ...).

| Operation | mmcode | x86 (Intel) | x86 (AT&T) | ARM | Thumb |
|---|---|---|---|---|---|
| `a = 5` | `mov [a] $5` | `mov eax, 5` | `movl $5, %eax` | `mov r0, #5` | `movs r0, #5` |
| `a += b` | `add [a] [b]` | `add eax, ebx` | `addl %ebx, %eax` | `add r0, r0, r1` | `adds r0, r1` |
| `*p = a` | `mov *[p] [a]` | `mov [ebx], eax` | `movl %eax, (%ebx)` | `str r0, [r1]` | `str r0, [r1]` |
| `if (a < 10) goto loop` | `cmp [a] $10`<br>`jl loop` | `cmp eax, 10`<br>`jl loop` | `cmpl $10, %eax`<br>`jl loop` | `cmp r0, #10`<br>`blt loop` | `cmp r0, #10`<br>`blt loop` |
| label | `tag loop` | `loop:` | `loop:` | `loop:` | `loop:` |
| call the host | `cll print` | `syscall` | `syscall` | `svc #0` | `svc #0` |
| comment | `# text` | `; text` | `# text` | `@ text` | `@ text` |

- Operand order is `dst src`, like Intel x86 (AT&T is `src, dst`).
- Both mmcode operands can be memory. x86 allows only one memory operand, and
  ARM/Thumb can only touch memory with `ldr`/`str`.
- mmcode has no stack (`push`/`pop`/`call`/`ret`), no registers, and can't read
  through a pointer (only write, with `*`).

## License

GPL-3.0. See [LICENSE](LICENSE).
