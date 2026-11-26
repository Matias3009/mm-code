# MINIDOC: mmcode API

Generated from the minidoc comments of `src/mmcode.hpp` with `make minidoc` (tools/minidoc.py).
Each entry shows the declaration, what it takes and what it does.

## Free functions and types

### `constexpr const char* status_str(status s)`

- **Takes:** `(status)`
- **Does:** Returns a short English name of the status (for messages).

## Public methods

### `mmcode() = default`

- **Takes:** `()`
- **Does:** Creates an empty VM: memory at 0, no program, no functions.

### `bool initialize(const std::string& filename)`

- **Takes:** `(file_name)`
- **Does:** Reads the file and compiles it. Returns false on any error.

### `bool compile(std::string_view source)`

- **Takes:** `(source_text)`
- **Does:** Compiles mmcode source text into the internal code buffer. Returns false (and logs every error with its line) on failure.

### `bool export_c(std::FILE* out, const char* name) const`

- **Takes:** `(FILE*, array_name)`
- **Does:** Writes the compiled bytecode as a C array, to embed it in firmware and run it with load(). Returns false if there is no program.

### `bool load(const instr* code, std::size_t count)`

- **Takes:** `(code, count)`
- **Does:** Uses an external, already compiled program (it can live in flash). It is validated once; returns false if it is not safe to run.

### `mm::status run(std::uint32_t max_jumps = 0)`

- **Takes:** `(max_jumps)`
- **Does:** Runs (or resumes) the program. With max_jumps > 0 it returns status::suspended after that many taken jumps; call it again to resume.

### `bool run_code()`

- **Takes:** `()`
- **Does:** Runs the program to the end. Returns true if it finished without errors, otherwise logs the error and returns false.

### `void reset()`

- **Takes:** `()`
- **Does:** Restarts execution from the first instruction (memory is kept).

### `bool register_fun(const char* name, native_fn fn)`

- **Takes:** `(name, function)`
- **Does:** Registers a native function for "cll name". Register before compile() or load(); the name must outlive the VM (use a string literal). Returns false if the table is full or the name is repeated.

### `T& arg(std::size_t i)`

- **Takes:** `(i)`
- **Does:** Reference to argument i (memory[args_base + i]), for native functions.

### `template <typename I> T& at(I addr)`

- **Takes:** `(address)`
- **Does:** Bounds-checked access for native functions. Out of range: stops the program with status::bounds and returns a scratch cell.

### `void halt()`

- **Takes:** `()`
- **Does:** Stops the program after the current native function (status::halted).

### `void trap(mm::status s = mm::status::native_error)`

- **Takes:** `(status)`
- **Does:** Stops the program with an error status from a native function.

### `mm::status status() const`

- **Takes:** `()`
- **Does:** Status of the last run().

### `std::size_t error_pc() const`

- **Takes:** `()`
- **Does:** Index of the instruction that caused the last error.

### `const instr* code() const`

- **Takes:** `()`
- **Does:** Pointer to the loaded program (nullptr if there is none).

### `std::size_t code_size() const`

- **Takes:** `()`
- **Does:** Number of instructions of the loaded program (with the final hlt).

## Private methods

### `static constexpr bool in_mem(T v)`

- **Takes:** `(value)`
- **Does:** True if value is a valid data address (0 <= value < N).

### `bool validate(const instr* code, std::size_t count, std::size_t& bad) const`

- **Takes:** `(code, count, bad_index)`
- **Does:** Checks that a program can run without runtime checks on its direct addresses and jump targets. Sets bad_index on failure.

### `bool c_error(cctx& c, const char* fmt, ...)`

- **Takes:** `(ctx, format, ...)`
- **Does:** Logs "ERROR: ... --in line: n" and marks the compilation as failed. Always returns false.

### `bool c_line(cctx& c, std::string_view line)`

- **Takes:** `(ctx, line_text)`
- **Does:** Tokenizes and compiles one source line. Returns false on error.

### `bool c_operand(cctx& c, std::string_view tok, char& kind, T& value)`

- **Takes:** `(ctx, token, kind, value)`
- **Does:** Parses an operand: kind = 'D' (address), 'R' ($ value) or 'I' (*pointer). Checks addresses against N. Returns false on error.

### `bool c_number(cctx& c, std::string_view tok, T& value)`

- **Takes:** `(ctx, token, value)`
- **Does:** Parses a number: decimal, 0x hex or 'c' char literal, into T.

### `bool c_emit(cctx& c, int opc, std::size_t a, T b)`

- **Takes:** `(ctx, opcode, a, b)`
- **Does:** Appends one instruction (keeps one slot for the final hlt).

### `bool c_emit_jump(cctx& c, int opc, std::string_view tag)`

- **Takes:** `(ctx, opcode, tag)`
- **Does:** Appends a jump whose target is resolved at the end of compile().
