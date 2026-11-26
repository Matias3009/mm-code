// Unit tests for the mmcode API. Build: make test
// Works with -fno-exceptions -fno-rtti and in 32-bit builds.

#include <cstdint>
#include <cstdio>
#include "../src/mmcode.hpp"

static int fails = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++fails; \
  std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

using vm = mmcode<std::int32_t, 256, 128>;

static vm& fresh()
{
  static vm m;
  m = vm{};
  return m;
}

static void fn_inc(vm& m)  { m.arg(0) += 1; }
static void fn_bad(vm& m)  { (void)m.at(100000); }      // out of range -> trap
static void fn_stop(vm& m) { m.halt(); }

int main()
{
  // --- arithmetic, wrapping, shifts, div/mod edge cases ---
  {
    vm& m = fresh();
    CHECK(m.compile(
      "mov 10 $2147483647\nadd 10 $1\n"          // wraps to INT_MIN
      "mov 11 $-2147483648\ndiv 11 $-1\n"        // INT_MIN / -1 -> INT_MIN (no trap)
      "mov 12 $7\nmod 12 $3\n"                   // 1
      "mov 13 $-7\nmod 13 $-1\n"                 // 0
      "mov 14 $1\nshl 14 $33\n"                  // shift masked: 1 << 1 = 2
      "mov 15 $0xF0\nxor 15 $0b11111111\n"       // 0x0F
      "mov 16 $'A'\nadd 16 $'\\n'\n"             // 65 + 10
      "mov 17 $-16\nshr 17 $2\n"));              // arithmetic: -4
    CHECK(m.run_code());
    CHECK(m.memory[10] == INT32_MIN);
    CHECK(m.memory[11] == INT32_MIN);
    CHECK(m.memory[12] == 1);
    CHECK(m.memory[13] == 0);
    CHECK(m.memory[14] == 2);
    CHECK(m.memory[15] == 0x0F);
    CHECK(m.memory[16] == 75);
    CHECK(m.memory[17] == -4);
  }

  // --- indirect source and destination ---
  {
    vm& m = fresh();
    CHECK(m.compile(
      "res p 0\nres q 1\n"
      "mov 50 $123\n"
      "mov [p] $50\n"
      "mov [q] $60\n"
      "mov *[q] *[p]\n"          // memory[60] = memory[50]
      "add 70 *[p]\n"));         // memory[70] += memory[50]
    CHECK(m.run_code());
    CHECK(m.memory[60] == 123);
    CHECK(m.memory[70] == 123);
  }

  // --- fused cmp+jump keeps the operands for a later jump ---
  {
    vm& m = fresh();
    CHECK(m.compile(
      "mov 0 $5\n"
      "cmp 0 $5\n"
      "jl less\n"                // fused, not taken
      "je equal\n"               // unfused, uses the saved operands
      "mov 1 $99\nhlt\n"
      "tag less\nmov 1 $1\nhlt\n"
      "tag equal\nmov 1 $2\n"));
    CHECK(m.run_code());
    CHECK(m.memory[1] == 2);
  }

  // --- a tag between cmp and jump blocks the fusion (still correct) ---
  {
    vm& m = fresh();
    CHECK(m.compile(
      "mov 0 $3\ncmp 0 $3\ntag again\nje done\nmov 1 $9\ntag done\nadd 2 $1\n"));
    CHECK(m.run_code());
    CHECK(m.memory[1] == 0 && m.memory[2] == 1);
  }

  // --- jsr / ret, stack errors ---
  {
    vm& m = fresh();
    CHECK(m.compile(
      "mov 0 $3\njsr square\njsr square\nhlt\n"
      "tag square\nmul 0 0\nret\n"));
    CHECK(m.run_code());
    CHECK(m.memory[0] == 81);

    CHECK(m.compile("ret\n"));
    CHECK(m.run() == mm::status::stack_underflow);

    CHECK(m.compile("tag f\njsr f\n"));
    CHECK(m.run() == mm::status::stack_overflow);
  }

  // --- runtime errors ---
  {
    vm& m = fresh();
    CHECK(m.compile("mov 0 $1\ndiv 0 1\n"));
    CHECK(m.run() == mm::status::div_zero);
    CHECK(m.error_pc() == 1);

    CHECK(m.compile("mov 0 $5000\nmov *0 $1\n"));
    CHECK(m.run() == mm::status::bounds);
    CHECK(m.compile("mov 0 $-1\nmov 1 *0\n"));
    CHECK(m.run() == mm::status::bounds);
  }

  // --- compile errors ---
  {
    vm& m = fresh();
    CHECK(!m.compile("mov 600 $1\n"));        // direct address >= N
    CHECK(!m.compile("mov $1 2\n"));          // $ in destination
    CHECK(!m.compile("foo 1\n"));             // unknown command
    CHECK(!m.compile("jmp nowhere\n"));       // unknown tag
    CHECK(!m.compile("mov 1 [x]\n"));         // unknown name
    CHECK(!m.compile("res x\n"));             // wrong operand count
    CHECK(!m.compile("mov 1 $99999999999\n"));// too big for int32
    CHECK(!m.compile("cll nothing\n"));       // unknown function
    CHECK(m.code() == nullptr);
    CHECK(m.run() == mm::status::no_code);
  }

  // --- native functions: arg, halt, trap via at() ---
  {
    vm& m = fresh();
    CHECK(m.register_fun("inc", fn_inc));
    CHECK(m.register_fun("bad", fn_bad));
    CHECK(m.register_fun("stop", fn_stop));
    CHECK(!m.register_fun("inc", fn_inc));    // repeated name
    CHECK(m.compile("mov [arg0] $41\ncll inc\nmov 0 [arg0]\ncll stop\nmov 0 $0\n"));
    CHECK(m.run() == mm::status::halted);
    CHECK(m.memory[0] == 42);

    CHECK(m.compile("cll bad\n"));
    CHECK(m.run() == mm::status::bounds);
  }

  // --- run budget: suspend and resume give the same result ---
  {
    vm& m = fresh();
    CHECK(m.compile(
      "mov 0 $0\nmov 1 $0\ntag loop\nadd 1 0\nadd 0 $1\ncmp 0 $1000\njl loop\n"));
    int slices = 0;
    mm::status s;
    while ((s = m.run(10)) == mm::status::suspended)
      ++slices;
    CHECK(s == mm::status::ok);
    CHECK(slices == 99);                      // 999 taken jumps / 10
    CHECK(m.memory[1] == 499500);
  }

  // --- load(): external bytecode is validated ---
  {
    vm& m = fresh();
    CHECK(m.compile("mov 0 $7\nadd 0 $1\n"));
    vm::instr copy[8];
    for (std::size_t i = 0; i < m.code_size(); i++)
      copy[i] = m.code()[i];
    const std::size_t n = m.code_size();

    vm& r = fresh();
    CHECK(r.load(copy, n));
    CHECK(r.run_code() && r.memory[0] == 8);

    copy[0].a = 9999;                         // bad direct address
    CHECK(!r.load(copy, n));
    copy[0].a = 0;
    copy[n - 1].op = 0;                       // no final hlt: would run off the end
    CHECK(!r.load(copy, n));
    copy[n - 1].op = static_cast<std::uint8_t>(mm::OP_COUNT);   // bad opcode
    CHECK(!r.load(copy, n));
  }

  // --- other cell types compile and run ---
  {
    static mmcode<std::int16_t, 128, 64> s16;
    CHECK(s16.compile("mov 0 $32767\nadd 0 $1\nmov 1 $300\nmul 1 $300\n"));
    CHECK(s16.run_code());
    CHECK(s16.memory[0] == INT16_MIN);
    CHECK(s16.memory[1] == static_cast<std::int16_t>(90000));

    static mmcode<std::int64_t, 64, 64> s64;
    CHECK(s64.compile("mov 0 $1\nshl 0 $40\n"));
    CHECK(s64.run_code() && s64.memory[0] == (std::int64_t{1} << 40));

    static mmcode<std::uint32_t, 64, 64> u32;
    CHECK(u32.compile("mov 0 $0xFFFFFFFF\nadd 0 $2\ndiv 0 $0xFFFFFFFF\n"));
    CHECK(u32.run_code() && u32.memory[0] == 0);
  }

  std::printf("%d/%d checks passed\n", checks - fails, checks);
  return fails ? 1 : 0;
}
