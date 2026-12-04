#pragma once
// mmcode: a tiny memory-to-memory assembly language and interpreter.
// Designed to run on microcontrollers (ESP32 class): no heap at runtime,
// no exceptions, no RTTI, fixed-size storage. See AI_OPTIM.md.

#include <array>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

#ifndef MMCODE_NO_COMPILER
#include <charconv>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#endif

// ---- Configuration flags (define them before including this header) -----
//  MMCODE_NO_COMPILER       remove the text compiler (runtime only, for MCUs)
//  MMCODE_NO_LOG            remove all error messages (no stdio use)
//  MMCODE_NO_COMPUTED_GOTO  use a portable switch instead of computed goto
//  MMCODE_HOT               attribute for run(), e.g. IRAM_ATTR on the ESP32

#ifndef MMCODE_HOT
#  if defined(__GNUC__)
#    define MMCODE_HOT __attribute__((hot))
#  else
#    define MMCODE_HOT
#  endif
#endif

#ifdef MMCODE_NO_LOG
#  define MMCODE_LOG(...) ((void)0)
#else
#  define MMCODE_LOG(...) std::fprintf(stderr, __VA_ARGS__)
#endif

#if defined(__GNUC__) && !defined(MMCODE_NO_COMPUTED_GOTO)
#  define MMCODE_COMPUTED_GOTO 1
#else
#  define MMCODE_COMPUTED_GOTO 0
#endif

constexpr char        MMCODE_COMMENT_CHAR = '#';
constexpr std::size_t MMCODE_ARGS = 8;   // [arg0]..[arg7]

namespace mm
{
  // Binary operations. Opcode = op * MODES + addressing mode.
  enum class op : std::uint8_t
    {MOV, ADD, SUB, MUL, DIV, MOD, SHL, SHR, AND, AOR, XOR, CMP, COUNT};

  // Addressing modes: destination {Direct, Indirect} x source {Direct, Raw, Indirect}.
  enum mode : std::uint8_t {DD, DR, DI, ID, IR, II, MODES};

  // Jump conditions (signed comparison of the last cmp).
  enum class cond : std::uint8_t {EQ, NE, LT, GT, LE, GE, COUNT};

  // Opcode map (one byte).
  constexpr int OP_CMPJ  = static_cast<int>(op::COUNT) * MODES;              // fused cmp+jump
  constexpr int OP_JMP   = OP_CMPJ + static_cast<int>(cond::COUNT) * MODES;
  constexpr int OP_JCC   = OP_JMP + 1;                                       // + cond
  constexpr int OP_CALL  = OP_JCC + static_cast<int>(cond::COUNT);
  constexpr int OP_JSR   = OP_CALL + 1;
  constexpr int OP_RET   = OP_JSR + 1;
  constexpr int OP_HLT   = OP_RET + 1;
  constexpr int OP_COUNT = OP_HLT + 1;
  static_assert(OP_COUNT <= 256, "opcodes must fit in one byte");

  // Result of run().
  enum class status : std::uint8_t
    {no_code,                       // 0: an all-zero VM is a valid empty VM
     ok, halted, suspended, running,
     bounds, div_zero, stack_overflow, stack_underflow, bad_code, native_error};

  // (status)
  // Returns a short English name of the status (for messages).
  constexpr const char* status_str(status s)
  {
    switch (s)
      {
      case status::ok:              return "ok";
      case status::halted:          return "halted";
      case status::suspended:       return "suspended";
      case status::running:         return "running";
      case status::bounds:          return "address out of memory";
      case status::div_zero:        return "division by zero";
      case status::stack_overflow:  return "call stack overflow (jsr)";
      case status::stack_underflow: return "ret without jsr";
      case status::bad_code:        return "invalid bytecode";
      case status::no_code:         return "no program loaded";
      case status::native_error:    return "native function error";
      }
    return "?";
  }
}


// T = cell type, N = data cells, C = max instructions,
// F = max native functions, S = jsr/ret stack depth,
// A = first cell of [arg0]..[arg7] (default: the last 8 cells).
template <typename T, std::size_t N, std::size_t C = 256,
          std::size_t F = 16, std::size_t S = 16,
          std::size_t A = N - MMCODE_ARGS>
class mmcode
{
  static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>,
                "T must be an integral type!");
  static_assert(N > MMCODE_ARGS, "N is too small!");
  static_assert(C >= 2, "C is too small!");
  static_assert(C <= static_cast<std::size_t>(std::numeric_limits<T>::max()),
                "T can't hold a jump target: lower C or use a bigger T");
  static_assert(N - 1 <= static_cast<std::size_t>(std::numeric_limits<T>::max()),
                "T can't hold every address: lower N or use a bigger T");
  static_assert(F >= 1 && F <= 255, "F must be between 1 and 255");
  static_assert(A + MMCODE_ARGS <= N, "A leaves no room for [arg0]..[arg7]");

public:
  // Smallest unsigned type that can index the data memory.
  using addr_t = std::conditional_t<(N <= 0x10000), std::uint16_t, std::uint32_t>;

  // One instruction: 8 bytes for T = int32_t (6 for int16_t).
  //  op  : opcode (see mm::OP_*)
  //  aux : padding, always 0
  //  a   : destination address / pointer cell / function index
  //  b   : source address, immediate value or jump target
  struct instr
  {
    std::uint8_t op;
    std::uint8_t aux;
    addr_t       a;
    T            b;
  };

  // Signature of a C++ function callable with "cll name".
  // Use the "user" pointer to pass context (no captures, no heap).
  using native_fn = void (*)(mmcode&);

  // Data memory (zero-initialized). Code is stored apart, so every
  // address from 0 to N-1 is free for the program's data.
  std::array<T, N> memory{};

  // First cell of the [arg0]..[arg7] area (template parameter A).
  static constexpr std::size_t args_base = A;

  // Free pointer for native functions (context, counters, devices...).
  void* user = nullptr;

  // ()
  // Creates an empty VM: memory at 0, no program, no functions.
  mmcode() = default;

#ifndef MMCODE_NO_COMPILER
  // (file_name)
  // Reads the file and compiles it. Returns false on any error.
  bool initialize(const std::string& filename);

  // (source_text)
  // Compiles mmcode source text into the internal code buffer.
  // Returns false (and logs every error with its line) on failure.
  bool compile(std::string_view source);

  // (FILE*, array_name)
  // Writes the compiled bytecode as a C array, to embed it in firmware
  // and run it with load(). Returns false if there is no program.
  bool export_c(std::FILE* out, const char* name) const;
#endif

  // (code, count)
  // Uses an external, already compiled program (it can live in flash).
  // It is validated once; returns false if it is not safe to run.
  bool load(const instr* code, std::size_t count);

  // (max_jumps)
  // Runs (or resumes) the program. With max_jumps > 0 it returns
  // status::suspended after that many taken jumps; call it again to resume.
  mm::status run(std::uint32_t max_jumps = 0);

  // ()
  // Runs the program to the end. Returns true if it finished without
  // errors, otherwise logs the error and returns false.
  bool run_code();

  // ()
  // Restarts execution from the first instruction (memory is kept).
  void reset();

  // (name, function)
  // Registers a native function for "cll name". Register before compile()
  // or load(); the name must outlive the VM (use a string literal).
  // Returns false if the table is full or the name is repeated.
  bool register_fun(const char* name, native_fn fn);

  // (i)
  // Reference to argument i (memory[args_base + i]), for native functions.
  T& arg(std::size_t i) { return memory[args_base + (i % MMCODE_ARGS)]; }

  // (address)
  // Bounds-checked access for native functions. Out of range: stops the
  // program with status::bounds and returns a scratch cell.
  template <typename I>
  T& at(I addr);

  // ()
  // Stops the program after the current native function (status::halted).
  void halt() { status_ = mm::status::halted; }

  // (status)
  // Stops the program with an error status from a native function.
  void trap(mm::status s = mm::status::native_error) { status_ = s; }

  // ()
  // Status of the last run().
  mm::status status() const { return status_; }

  // ()
  // Index of the instruction that caused the last error.
  std::size_t error_pc() const { return error_pc_; }

  // ()
  // Pointer to the loaded program (nullptr if there is none).
  const instr* code() const { return code_; }

  // ()
  // Number of instructions of the loaded program (with the final hlt).
  std::size_t code_size() const { return code_len_; }

private:
  using UT = std::make_unsigned_t<T>;
  // Unsigned type used for wrapping arithmetic (avoids int promotion UB).
  using UW = std::conditional_t<(sizeof(T) < sizeof(unsigned)), unsigned, UT>;
  // Smallest unsigned type that can hold an instruction index.
  using pc_t = std::conditional_t<(C <= 0xFFFF), std::uint16_t, std::uint32_t>;

  static constexpr UW SHIFT_MASK = sizeof(T) * 8 - 1;

  const instr*  code_ = nullptr;       // program being run (buffer or external)
  std::size_t   code_len_ = 0;
  std::size_t   pc_ = 0;               // saved state for suspend/resume
  std::size_t   sp_ = 0;
  std::size_t   error_pc_ = 0;
  T             ca_ = 0, cb_ = 0;      // operands of the last cmp
  T             scratch_ = 0;          // returned by at() when out of range
  mm::status    status_ = mm::status::no_code;  // = 0
  std::uint8_t  nfuns_ = 0;

  std::array<native_fn, F> funs_{};    // native functions
  std::array<pc_t, S>      stack_{};   // jsr return addresses

  // (value)
  // True if value is a valid data address (0 <= value < N).
  static constexpr bool in_mem(T v);

  // (code, count, bad_index)
  // Checks that a program can run without runtime checks on its direct
  // addresses and jump targets. Sets bad_index on failure.
  bool validate(const instr* code, std::size_t count, std::size_t& bad) const;

#ifndef MMCODE_NO_COMPILER
  std::array<instr, C>       code_buf_{};   // compiled program (not in runtime-only builds)
  std::array<const char*, F> fun_names_{};  // names for "cll"
  std::vector<std::uint32_t> lines_;        // source line of each instruction

  // Compiler state, only alive while compile() runs.
  struct cctx
  {
    struct fixup { std::size_t at; std::string tag; int line; };
    std::unordered_map<std::string, std::size_t> names;  // res name -> address
    std::unordered_map<std::string, std::size_t> tags;   // tag -> instruction
    std::vector<fixup> fixups;                           // jumps to resolve
    std::size_t n = 0;                                   // instructions emitted
    std::size_t last_cmp = SIZE_MAX;                     // index of a fusable cmp
    std::size_t last_tag = SIZE_MAX;                     // index of the last tag
    int  line = 0;
    bool ok = true;
  };

  // (ctx, format, ...)
  // Logs "ERROR: ... --in line: n" and marks the compilation as failed.
  // Always returns false.
  bool c_error(cctx& c, const char* fmt, ...);

  // (ctx, line_text)
  // Tokenizes and compiles one source line. Returns false on error.
  bool c_line(cctx& c, std::string_view line);

  // (ctx, token, kind, value)
  // Parses an operand: kind = 'D' (address), 'R' ($ value) or 'I' (*pointer).
  // Checks addresses against N. Returns false on error.
  bool c_operand(cctx& c, std::string_view tok, char& kind, T& value);

  // (ctx, token, value)
  // Parses a number: decimal, 0x hex or 'c' char literal, into T.
  bool c_number(cctx& c, std::string_view tok, T& value);

  // (ctx, opcode, a, b)
  // Appends one instruction (keeps one slot for the final hlt).
  bool c_emit(cctx& c, int opc, std::size_t a, T b);

  // (ctx, opcode, tag)
  // Appends a jump whose target is resolved at the end of compile().
  bool c_emit_jump(cctx& c, int opc, std::string_view tag);
#endif
};



// EX mmcode_defs.hpp now is fckin integrated (all bc clangd ):

#define MM_TPL template <typename T, std::size_t N, std::size_t C, std::size_t F, std::size_t S, std::size_t A>
#define MM_CLS mmcode<T, N, C, F, S, A>


MM_TPL
constexpr bool MM_CLS::in_mem(T v)
{
  if constexpr (std::is_signed_v<T>)
    return v >= 0 && static_cast<UT>(v) < N;
  else
    return static_cast<std::size_t>(v) < N;
}

MM_TPL
template <typename I>
T& MM_CLS::at(I addr)
{
  bool ok;
  if constexpr (std::is_signed_v<I>)
    ok = addr >= 0 && static_cast<std::make_unsigned_t<I>>(addr) < N;
  else
    ok = static_cast<std::size_t>(addr) < N;

  if (!ok) [[unlikely]]
    {
      status_ = mm::status::bounds;
      scratch_ = 0;
      return scratch_;
    }
  return memory[static_cast<std::size_t>(addr)];
}

MM_TPL
bool MM_CLS::register_fun(const char* name, native_fn fn)
{
  if (nfuns_ >= F || fn == nullptr)
    return false;
#ifndef MMCODE_NO_COMPILER
  if (name == nullptr)
    return false;
  for (std::size_t i = 0; i < nfuns_; i++)
    if (std::string_view(fun_names_[i]) == name)
      return false;
  fun_names_[nfuns_] = name;
#else
  (void)name;
#endif
  funs_[nfuns_++] = fn;
  return true;
}

MM_TPL
bool MM_CLS::validate(const instr* code, std::size_t n, std::size_t& bad) const
{
  using namespace mm;
  bad = 0;
  if (code == nullptr || n == 0 || n - 1 > std::numeric_limits<pc_t>::max())
    return false;

  for (std::size_t i = 0; i < n; i++)
    {
      const instr& x = code[i];
      const int o = x.op;
      bad = i;

      if (o >= OP_COUNT)
        return false;

      if (o < OP_JMP)                     // binary op or fused cmp+jump
        {
          const int m = (o < OP_CMPJ ? o : o - OP_CMPJ) % MODES;
          if (x.a >= N)                   // destination / pointer cell
            return false;
          if (m % 3 != 1 && !in_mem(x.b)) // source address (not $value)
            return false;
          if (o >= OP_CMPJ && (i + 1 >= n || code[i + 1].op != OP_JMP))
            return false;
        }
      else if (o == OP_JMP || o == OP_JSR || (o >= OP_JCC && o < OP_CALL))
        {
          if constexpr (std::is_signed_v<T>)
            if (x.b < 0)
              return false;
          if (static_cast<std::size_t>(x.b) >= n)
            return false;
        }
      else if (o == OP_CALL)
        {
          if (x.a >= nfuns_ || funs_[x.a] == nullptr)
            return false;
        }
    }

  // The last instruction must not fall through past the end.
  const int last = code[n - 1].op;
  bad = n - 1;
  return last == OP_HLT || last == OP_JMP || last == OP_RET;
}

MM_TPL
bool MM_CLS::load(const instr* code, std::size_t n)
{
  std::size_t bad = 0;
  code_ = nullptr;
  code_len_ = 0;
#ifndef MMCODE_NO_COMPILER
  lines_.clear();
#endif
  if (!validate(code, n, bad))
    {
      MMCODE_LOG("ERROR: invalid bytecode at instruction %zu\n", bad);
      status_ = mm::status::no_code;
      return false;
    }
  code_ = code;
  code_len_ = n;
  reset();
  return true;
}

MM_TPL
void MM_CLS::reset()
{
  pc_ = 0;
  sp_ = 0;
  ca_ = 0;
  cb_ = 0;
  status_ = code_ ? mm::status::ok : mm::status::no_code;
}

MM_TPL
bool MM_CLS::run_code()
{
  mm::status s;
  do
    s = run();
  while (s == mm::status::suspended);

  if (s == mm::status::ok || s == mm::status::halted)
    return true;

#ifndef MMCODE_NO_COMPILER
  if (error_pc_ < lines_.size())
    {
      MMCODE_LOG("ERROR: %s --in line: %u\n", mm::status_str(s),
                 static_cast<unsigned>(lines_[error_pc_]));
      return false;
    }
#endif
  MMCODE_LOG("ERROR: %s --at instruction: %zu\n", mm::status_str(s), error_pc_);
  return false;
}

// ---- The interpreter loop -------------------------------------------------
//
// Every direct address and jump target was checked by validate(), so the
// handlers only check what can change at runtime: pointers (*), division by
// zero and the jsr stack. The program always ends in hlt, so there is no
// "end of program" test per instruction.

#if MMCODE_COMPUTED_GOTO
#  define MM_L(name, idx) name:
#  define MM_NEXT goto *tbl[ip->op]
#else
#  define MM_L(name, idx) case (idx):
#  define MM_NEXT continue
#endif

#define MM_BUDGET if (--budget == 0) [[unlikely]] goto e_suspend

// Operand loaders: dp = destination pointer, s = source value.
#define MM_DST_D T* const dp = mem + ip->a;
#define MM_DST_I const T dv = mem[ip->a];                       \
                 if (!in_mem(dv)) [[unlikely]] goto e_bounds;   \
                 T* const dp = mem + static_cast<UT>(dv);
#define MM_SRC_D const T s = mem[static_cast<UT>(ip->b)];
#define MM_SRC_R const T s = ip->b;
#define MM_SRC_I const T sv = mem[static_cast<UT>(ip->b)];      \
                 if (!in_mem(sv)) [[unlikely]] goto e_bounds;   \
                 const T s = mem[static_cast<UT>(sv)];

// One handler, and the 6 addressing modes of one operation.
#define MM_H(NAME, IDX, LDD, LDS, ...) \
  MM_L(NAME, IDX) { LDD LDS T& d = *dp; __VA_ARGS__; ++ip; MM_NEXT; }

#define MM_H6(P, BASE, ...)                                       \
  MM_H(P##_DD, (BASE) + 0, MM_DST_D, MM_SRC_D, __VA_ARGS__)       \
  MM_H(P##_DR, (BASE) + 1, MM_DST_D, MM_SRC_R, __VA_ARGS__)       \
  MM_H(P##_DI, (BASE) + 2, MM_DST_D, MM_SRC_I, __VA_ARGS__)       \
  MM_H(P##_ID, (BASE) + 3, MM_DST_I, MM_SRC_D, __VA_ARGS__)       \
  MM_H(P##_IR, (BASE) + 4, MM_DST_I, MM_SRC_R, __VA_ARGS__)       \
  MM_H(P##_II, (BASE) + 5, MM_DST_I, MM_SRC_I, __VA_ARGS__)

// Fused cmp + conditional jump: the target is in the next slot (a jmp).
#define MM_HJ6(P, BASE, COND)                                           \
  MM_H6(P, BASE, ca = d; cb = s;                                        \
        if (COND) { ip = code + static_cast<UT>(ip[1].b);               \
                    MM_BUDGET; MM_NEXT; }                               \
        ++ip)

// Conditional jump that uses the operands of the last cmp.
#define MM_JCC(NAME, IDX, COND)                                         \
  MM_L(NAME, IDX) { if (COND) { ip = code + static_cast<UT>(ip->b);    \
                                MM_BUDGET; MM_NEXT; }                   \
                    ++ip; MM_NEXT; }

#define MM_WRAP(EXPR) static_cast<T>(EXPR)
#define MM_U(x)       static_cast<UW>(x)

MM_TPL
MMCODE_HOT mm::status MM_CLS::run(std::uint32_t max_jumps)
{
  using namespace mm;

  if (code_ == nullptr)
    return status_ = status::no_code;
  if (status_ != status::suspended)
    {
      pc_ = 0;
      sp_ = 0;
      ca_ = 0;
      cb_ = 0;
    }
  status_ = status::running;

  // Hot state lives in locals (registers), not in members.
  T* const           mem  = memory.data();
  const instr* const code = code_;
  const instr*       ip   = code + pc_;
  T                  ca   = ca_;
  T                  cb   = cb_;
  std::size_t        sp   = sp_;
  std::uint32_t      budget = max_jumps ? max_jumps : 0xFFFFFFFFu;
  mm::status         st;

#if MMCODE_COMPUTED_GOTO
#  define MM_T6(P) &&P##_DD, &&P##_DR, &&P##_DI, &&P##_ID, &&P##_IR, &&P##_II
  static const void* const tbl[] = {
    MM_T6(L_MOV), MM_T6(L_ADD), MM_T6(L_SUB), MM_T6(L_MUL),
    MM_T6(L_DIV), MM_T6(L_MOD), MM_T6(L_SHL), MM_T6(L_SHR),
    MM_T6(L_AND), MM_T6(L_AOR), MM_T6(L_XOR), MM_T6(L_CMP),
    MM_T6(L_CJEQ), MM_T6(L_CJNE), MM_T6(L_CJLT),
    MM_T6(L_CJGT), MM_T6(L_CJLE), MM_T6(L_CJGE),
    &&L_JMP,
    &&L_JEQ, &&L_JNE, &&L_JLT, &&L_JGT, &&L_JLE, &&L_JGE,
    &&L_CALL, &&L_JSR, &&L_RET, &&L_HLT
  };
#  undef MM_T6
  static_assert(sizeof(tbl) / sizeof(tbl[0]) == OP_COUNT, "dispatch table out of sync");
  MM_NEXT;
#else
  for (;;)
    switch (ip->op)
      {
#endif

  // ---- Binary operations (opcode = op * 6 + mode) ----
  MM_H6(L_MOV, 0 * MODES, d = s)
  MM_H6(L_ADD, 1 * MODES, d = MM_WRAP(MM_U(d) + MM_U(s)))
  MM_H6(L_SUB, 2 * MODES, d = MM_WRAP(MM_U(d) - MM_U(s)))
  MM_H6(L_MUL, 3 * MODES, d = MM_WRAP(MM_U(d) * MM_U(s)))
  MM_H6(L_DIV, 4 * MODES,
        if (s == 0) [[unlikely]] goto e_div0;
        d = (std::is_signed_v<T> && s == static_cast<T>(-1))
              ? MM_WRAP(MM_U(0) - MM_U(d)) : MM_WRAP(d / s))
  MM_H6(L_MOD, 5 * MODES,
        if (s == 0) [[unlikely]] goto e_div0;
        d = (std::is_signed_v<T> && s == static_cast<T>(-1))
              ? T(0) : MM_WRAP(d % s))
  MM_H6(L_SHL, 6 * MODES, d = MM_WRAP(MM_U(d) << (MM_U(s) & SHIFT_MASK)))
  MM_H6(L_SHR, 7 * MODES, d = MM_WRAP(d >> (MM_U(s) & SHIFT_MASK)))
  MM_H6(L_AND, 8 * MODES, d = MM_WRAP(d & s))
  MM_H6(L_AOR, 9 * MODES, d = MM_WRAP(d | s))
  MM_H6(L_XOR, 10 * MODES, d = MM_WRAP(d ^ s))
  MM_H6(L_CMP, 11 * MODES, ca = d; cb = s)

  // ---- Fused cmp + jump (opcode = OP_CMPJ + cond * 6 + mode) ----
  MM_HJ6(L_CJEQ, OP_CMPJ + 0 * MODES, d == s)
  MM_HJ6(L_CJNE, OP_CMPJ + 1 * MODES, d != s)
  MM_HJ6(L_CJLT, OP_CMPJ + 2 * MODES, d <  s)
  MM_HJ6(L_CJGT, OP_CMPJ + 3 * MODES, d >  s)
  MM_HJ6(L_CJLE, OP_CMPJ + 4 * MODES, d <= s)
  MM_HJ6(L_CJGE, OP_CMPJ + 5 * MODES, d >= s)

  // ---- Jumps ----
  MM_L(L_JMP, OP_JMP)
    {
      ip = code + static_cast<UT>(ip->b);
      MM_BUDGET;
      MM_NEXT;
    }
  MM_JCC(L_JEQ, OP_JCC + 0, ca == cb)
  MM_JCC(L_JNE, OP_JCC + 1, ca != cb)
  MM_JCC(L_JLT, OP_JCC + 2, ca <  cb)
  MM_JCC(L_JGT, OP_JCC + 3, ca >  cb)
  MM_JCC(L_JLE, OP_JCC + 4, ca <= cb)
  MM_JCC(L_JGE, OP_JCC + 5, ca >= cb)

  // ---- Native call: state is saved so the function can halt or trap ----
  MM_L(L_CALL, OP_CALL)
    {
      pc_ = static_cast<std::size_t>(ip - code) + 1;
      sp_ = sp;
      ca_ = ca;
      cb_ = cb;
      funs_[ip->a](*this);
      if (status_ != status::running) [[unlikely]]
        {
          if (status_ != status::halted)
            error_pc_ = static_cast<std::size_t>(ip - code);
          return status_;
        }
      ++ip;
      MM_NEXT;
    }

  // ---- Subroutines ----
  MM_L(L_JSR, OP_JSR)
    {
      if (sp >= S) [[unlikely]]
        goto e_stack_over;
      stack_[sp++] = static_cast<pc_t>((ip - code) + 1);
      ip = code + static_cast<UT>(ip->b);
      MM_BUDGET;
      MM_NEXT;
    }
  MM_L(L_RET, OP_RET)
    {
      if (sp == 0) [[unlikely]]
        goto e_stack_under;
      ip = code + stack_[--sp];
      MM_NEXT;
    }

  MM_L(L_HLT, OP_HLT)
    {
      pc_ = 0;
      sp_ = 0;
      return status_ = status::ok;
    }

#if !MMCODE_COMPUTED_GOTO
      default:
        goto e_bad;
      }
 e_bad:
  st = status::bad_code;
  goto fail;
#endif

 e_bounds:
  st = status::bounds;
  goto fail;
 e_div0:
  st = status::div_zero;
  goto fail;
 e_stack_over:
  st = status::stack_overflow;
  goto fail;
 e_stack_under:
  st = status::stack_underflow;
  goto fail;

 fail:
  error_pc_ = static_cast<std::size_t>(ip - code);
  pc_ = 0;
  return status_ = st;

 e_suspend:
  pc_ = static_cast<std::size_t>(ip - code);
  sp_ = sp;
  ca_ = ca;
  cb_ = cb;
  return status_ = status::suspended;
}

#undef MM_L
#undef MM_NEXT
#undef MM_BUDGET
#undef MM_DST_D
#undef MM_DST_I
#undef MM_SRC_D
#undef MM_SRC_R
#undef MM_SRC_I
#undef MM_H
#undef MM_H6
#undef MM_HJ6
#undef MM_JCC
#undef MM_WRAP
#undef MM_U


// ==========================================================================
//  Compiler (host side; remove it with MMCODE_NO_COMPILER)
// ==========================================================================
#ifndef MMCODE_NO_COMPILER

MM_TPL
bool MM_CLS::initialize(const std::string& filename)
{
  std::FILE* f = std::fopen(filename.c_str(), "rb");
  if (f == nullptr)
    {
      MMCODE_LOG("ERROR: cannot open file: %s\n", filename.c_str());
      return false;
    }
  std::string src;
  char buf[4096];
  std::size_t k;
  while ((k = std::fread(buf, 1, sizeof buf, f)) > 0)
    src.append(buf, k);
  std::fclose(f);
  return compile(src);
}

MM_TPL
bool MM_CLS::c_error(cctx& c, const char* fmt, ...)
{
  c.ok = false;
#ifndef MMCODE_NO_LOG
  std::fputs("ERROR: ", stderr);
  va_list ap;
  va_start(ap, fmt);
  std::vfprintf(stderr, fmt, ap);
  va_end(ap);
  std::fprintf(stderr, " --in line: %d\n", c.line);
#else
  (void)fmt;
#endif
  return false;
}

MM_TPL
bool MM_CLS::compile(std::string_view src)
{
  using namespace mm;
  cctx c;

  code_ = nullptr;
  code_len_ = 0;
  status_ = status::no_code;
  lines_.clear();

  for (std::size_t i = 0; i < MMCODE_ARGS; i++)
    c.names["arg" + std::to_string(i)] = args_base + i;

  std::size_t pos = 0;
  while (pos <= src.size())
    {
      std::size_t e = src.find('\n', pos);
      if (e == std::string_view::npos)
        e = src.size();
      c.line++;
      c_line(c, src.substr(pos, e - pos));
      pos = e + 1;
    }

  // Final hlt (c_emit always keeps this slot free).
  code_buf_[c.n++] = instr{static_cast<std::uint8_t>(OP_HLT), 0, 0, 0};
  lines_.push_back(static_cast<std::uint32_t>(c.line));

  for (const auto& f : c.fixups)
    {
      auto it = c.tags.find(f.tag);
      if (it == c.tags.end())
        {
          c.line = f.line;
          c_error(c, "There is no tag: %s", f.tag.c_str());
          continue;
        }
      code_buf_[f.at].b = static_cast<T>(it->second);
    }

  if (!c.ok)
    return false;

  std::size_t bad = 0;
  if (!validate(code_buf_.data(), c.n, bad))
    {
      MMCODE_LOG("ERROR: internal: invalid bytecode generated --in line: %u\n",
                 static_cast<unsigned>(lines_[bad]));
      return false;
    }

  code_ = code_buf_.data();
  code_len_ = c.n;
  reset();
  return true;
}

MM_TPL
bool MM_CLS::c_line(cctx& c, std::string_view line)
{
  using namespace mm;
  auto is_space = [](char ch)
    { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\v' || ch == '\f'; };

  // Tokenize: up to 4 tokens, '#' starts a comment, '...' keeps spaces.
  std::string_view tok[4];
  std::size_t nt = 0;
  std::size_t i = 0;
  const std::size_t len = line.size();
  for (;;)
    {
      while (i < len && is_space(line[i]))
        i++;
      if (i >= len || line[i] == MMCODE_COMMENT_CHAR)
        break;
      const std::size_t s = i;
      bool inq = false;
      while (i < len)
        {
          const char ch = line[i];
          if (inq && ch == '\\') { i += 2; continue; }
          if (ch == '\'')        { inq = !inq; i++; continue; }
          if (!inq && (is_space(ch) || ch == MMCODE_COMMENT_CHAR))
            break;
          i++;
        }
      if (i > len)
        i = len;
      if (nt == 4)
        return c_error(c, "too many operands");
      tok[nt++] = line.substr(s, i - s);
    }
  if (nt == 0)
    return true;

  struct entry { std::string_view name; char kind; std::uint8_t v; };
  static constexpr entry table[] = {
    {"mov", 'b', static_cast<std::uint8_t>(op::MOV)},
    {"add", 'b', static_cast<std::uint8_t>(op::ADD)},
    {"sub", 'b', static_cast<std::uint8_t>(op::SUB)},
    {"mul", 'b', static_cast<std::uint8_t>(op::MUL)},
    {"div", 'b', static_cast<std::uint8_t>(op::DIV)},
    {"mod", 'b', static_cast<std::uint8_t>(op::MOD)},
    {"shl", 'b', static_cast<std::uint8_t>(op::SHL)},
    {"shr", 'b', static_cast<std::uint8_t>(op::SHR)},
    {"and", 'b', static_cast<std::uint8_t>(op::AND)},
    {"aor", 'b', static_cast<std::uint8_t>(op::AOR)},
    {"xor", 'b', static_cast<std::uint8_t>(op::XOR)},
    {"cmp", 'b', static_cast<std::uint8_t>(op::CMP)},
    {"je",  'j', static_cast<std::uint8_t>(cond::EQ)},
    {"jne", 'j', static_cast<std::uint8_t>(cond::NE)},
    {"jl",  'j', static_cast<std::uint8_t>(cond::LT)},
    {"jg",  'j', static_cast<std::uint8_t>(cond::GT)},
    {"jle", 'j', static_cast<std::uint8_t>(cond::LE)},
    {"jge", 'j', static_cast<std::uint8_t>(cond::GE)},
    {"jmp", 'g', 0}, {"jsr", 's', 0}, {"ret", 'r', 0}, {"hlt", 'h', 0},
    {"cll", 'c', 0}, {"tag", 't', 0}, {"res", 'v', 0}
  };

  const std::string_view m = tok[0];
  const entry* e = nullptr;
  for (const auto& x : table)
    if (x.name == m)
      {
        e = &x;
        break;
      }
  if (e == nullptr)
    return c_error(c, "Unknown command: %.*s", static_cast<int>(m.size()), m.data());

  const std::size_t nargs = nt - 1;
  const std::size_t want = (e->kind == 'b' || e->kind == 'v') ? 2
                         : (e->kind == 'r' || e->kind == 'h') ? 0 : 1;
  if (nargs != want)
    return c_error(c, "%.*s needs %zu operand(s)", static_cast<int>(m.size()), m.data(), want);

  switch (e->kind)
    {
    case 'b':
      {
        char kd, ks;
        T dv, sv;
        if (!c_operand(c, tok[1], kd, dv) || !c_operand(c, tok[2], ks, sv))
          return false;
        if (kd == 'R')
          return c_error(c, "Dont use $ in the destination");
        const int md = (kd == 'I' ? 3 : 0) + (ks == 'D' ? 0 : ks == 'R' ? 1 : 2);
        if (!c_emit(c, e->v * MODES + md, static_cast<std::size_t>(dv), sv))
          return false;
        if (e->v == static_cast<std::uint8_t>(op::CMP))
          c.last_cmp = c.n - 1;
        return true;
      }

    case 'j':
      // Fuse "cmp a b" + "jXX tag" when no tag points between them.
      if (c.last_cmp != SIZE_MAX && c.last_cmp == c.n - 1 && c.last_tag != c.n)
        {
          instr& x = code_buf_[c.n - 1];
          const int md = x.op - static_cast<int>(op::CMP) * MODES;
          x.op = static_cast<std::uint8_t>(OP_CMPJ + e->v * MODES + md);
          return c_emit_jump(c, OP_JMP, tok[1]);
        }
      return c_emit_jump(c, OP_JCC + e->v, tok[1]);

    case 'g': return c_emit_jump(c, OP_JMP, tok[1]);
    case 's': return c_emit_jump(c, OP_JSR, tok[1]);
    case 'r': return c_emit(c, OP_RET, 0, 0);
    case 'h': return c_emit(c, OP_HLT, 0, 0);

    case 'c':
      for (std::size_t k = 0; k < nfuns_; k++)
        if (tok[1] == fun_names_[k])
          return c_emit(c, OP_CALL, k, 0);
      return c_error(c, "Unknown function: %.*s (register it before compile())",
                     static_cast<int>(tok[1].size()), tok[1].data());

    case 't':
      {
        std::string name(tok[1]);
        if (c.tags.count(name))
          return c_error(c, "Tag redefined: %s", name.c_str());
        c.tags.emplace(std::move(name), c.n);
        c.last_tag = c.n;
        return true;
      }

    case 'v':
      {
        const std::string_view nm = tok[1];
        const char f0 = nm.front();
        if (f0 == '$' || f0 == '*' || f0 == '[' || f0 == '\'')
          return c_error(c, "Do not use symbols ($ * [ ') in name definitions");
        if (f0 == '-' || (f0 >= '0' && f0 <= '9'))
          return c_error(c, "Name cannot be a number!");
        T addr;
        if (!c_number(c, tok[2], addr))
          return false;
        if (!in_mem(addr))
          return c_error(c, "Not a valid address: %.*s (N = %zu)",
                         static_cast<int>(tok[2].size()), tok[2].data(), N);
        std::string name(nm);
        if (c.names.count(name))
          return c_error(c, "Name already defined: %s", name.c_str());
        c.names.emplace(std::move(name), static_cast<std::size_t>(addr));
        return true;
      }
    }
  return false;
}

MM_TPL
bool MM_CLS::c_operand(cctx& c, std::string_view t, char& kind, T& value)
{
  kind = 'D';
  if (!t.empty() && t[0] == '$')      { kind = 'R'; t.remove_prefix(1); }
  else if (!t.empty() && t[0] == '*') { kind = 'I'; t.remove_prefix(1); }
  if (t.empty())
    return c_error(c, "missing value after $ or *");

  if (t.front() == '[')
    {
      if (t.size() < 3 || t.back() != ']')
        return c_error(c, "bad name: %.*s", static_cast<int>(t.size()), t.data());
      const std::string name(t.substr(1, t.size() - 2));
      auto it = c.names.find(name);
      if (it == c.names.end())
        return c_error(c, "Name not defined: %s", name.c_str());
      value = static_cast<T>(it->second);
      return true;
    }

  if (!c_number(c, t, value))
    return false;
  if (kind != 'R' && !in_mem(value))
    return c_error(c, "address out of memory: %.*s (N = %zu)",
                   static_cast<int>(t.size()), t.data(), N);
  return true;
}

MM_TPL
bool MM_CLS::c_number(cctx& c, std::string_view t, T& value)
{
  // 'c' character literal (also '\n' '\t' '\r' '\0' '\\' '\'')
  if (t.size() >= 3 && t.front() == '\'' && t.back() == '\'')
    {
      const std::string_view in = t.substr(1, t.size() - 2);
      char ch = 0;
      if (in.size() == 1 && in[0] != '\\')
        ch = in[0];
      else if (in.size() == 2 && in[0] == '\\')
        switch (in[1])
          {
          case 'n':  ch = '\n'; break;
          case 't':  ch = '\t'; break;
          case 'r':  ch = '\r'; break;
          case '0':  ch = '\0'; break;
          case '\\': ch = '\\'; break;
          case '\'': ch = '\''; break;
          default:
            return c_error(c, "bad char literal: %.*s", static_cast<int>(t.size()), t.data());
          }
      else
        return c_error(c, "bad char literal: %.*s", static_cast<int>(t.size()), t.data());
      value = static_cast<T>(static_cast<unsigned char>(ch));
      return true;
    }

  std::string_view d = t;
  bool neg = false;
  if (!d.empty() && (d[0] == '-' || d[0] == '+'))
    {
      neg = d[0] == '-';
      d.remove_prefix(1);
    }
  int base = 10;
  if (d.size() > 2 && d[0] == '0' && (d[1] == 'x' || d[1] == 'X'))      base = 16;
  else if (d.size() > 2 && d[0] == '0' && (d[1] == 'b' || d[1] == 'B')) base = 2;
  if (base != 10)
    d.remove_prefix(2);

  unsigned long long u = 0;
  auto [p, ec] = std::from_chars(d.data(), d.data() + d.size(), u, base);
  if (d.empty() || ec != std::errc{} || p != d.data() + d.size())
    return c_error(c, "Not a valid number: %.*s", static_cast<int>(t.size()), t.data());

  using L = std::numeric_limits<T>;
  if (base != 10 && !neg)            // hex/binary: any bit pattern of T
    {
      if (u > std::numeric_limits<UT>::max())
        return c_error(c, "number too big for the cell type: %.*s",
                       static_cast<int>(t.size()), t.data());
      value = static_cast<T>(static_cast<UT>(u));
      return true;
    }
  if (neg)
    {
      const unsigned long long lim = std::is_signed_v<T>
        ? static_cast<unsigned long long>(L::max()) + 1 : 0;
      if (u > lim)
        return c_error(c, "number too small for the cell type: %.*s",
                       static_cast<int>(t.size()), t.data());
      value = static_cast<T>(static_cast<UT>(UT(0) - static_cast<UT>(u)));
      return true;
    }
  if (u > static_cast<unsigned long long>(L::max()))
    return c_error(c, "number too big for the cell type: %.*s",
                   static_cast<int>(t.size()), t.data());
  value = static_cast<T>(u);
  return true;
}

MM_TPL
bool MM_CLS::c_emit(cctx& c, int opc, std::size_t a, T b)
{
  if (c.n >= C - 1)
    return c_error(c, "program too large: more than %zu instructions (raise C)", C - 1);
  code_buf_[c.n++] = instr{static_cast<std::uint8_t>(opc), 0, static_cast<addr_t>(a), b};
  lines_.push_back(static_cast<std::uint32_t>(c.line));
  return true;
}

MM_TPL
bool MM_CLS::c_emit_jump(cctx& c, int opc, std::string_view tag)
{
  c.fixups.push_back({c.n, std::string(tag), c.line});
  return c_emit(c, opc, 0, 0);
}

MM_TPL
bool MM_CLS::export_c(std::FILE* out, const char* name) const
{
  if (code_ == nullptr || out == nullptr)
    return false;
  std::fprintf(out, "// mmcode bytecode: %zu instructions, %zu bytes.\n",
               code_len_, code_len_ * sizeof(instr));
  std::fprintf(out, "// Register these native functions in this order:");
  for (std::size_t i = 0; i < nfuns_; i++)
    std::fprintf(out, " %s", fun_names_[i]);
  std::fprintf(out, "\n// Define MMCODE_VM as the same mmcode<...> type before including.\n");
  std::fprintf(out, "static const MMCODE_VM::instr %s[] = {\n", name);
  for (std::size_t i = 0; i < code_len_; i++)
    std::fprintf(out, "  {%u, 0, %lu, %lld},\n",
                 static_cast<unsigned>(code_[i].op),
                 static_cast<unsigned long>(code_[i].a),
                 static_cast<long long>(code_[i].b));
  std::fprintf(out, "};\n");
  return true;
}

#endif // MMCODE_NO_COMPILER

#undef MM_TPL
#undef MM_CLS

