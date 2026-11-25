// Runtime-only mmcode: what goes into the microcontroller firmware.
//
// No compiler, no exceptions, no RTTI, no heap: the program is compiled on
// the PC (mmcode_test prog.mm -o program.h) and embedded as a const array,
// which the ESP32 keeps in flash. Build on the PC with: make embedded
//
// On ESP-IDF, rename main() to app_main(), and call vTaskDelay(1) (or feed
// the watchdog) where marked, so other tasks keep running.

#define MMCODE_NO_COMPILER
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include "../src/mmcode.hpp"

// Must match the VM type used by the PC that exported program.h
// (cell type and data size; C only limits the accepted program size).
using MMCODE_VM = mmcode<std::int32_t, 1024, 512>;
#include "program.h"

// Same functions, same order as in src/main.cpp (see program.h header).
static void fn_print(MMCODE_VM& m) { std::printf("%" PRId32 "\n", m.arg(0)); }
static void fn_putc(MMCODE_VM& m)  { std::putchar(static_cast<char>(m.arg(0))); }
static void fn_read(MMCODE_VM& m)  { m.arg(0) = 0; }      // no stdin on a MCU
static void fn_halt(MMCODE_VM& m)  { m.halt(); }
static void fn_dump(MMCODE_VM& m)
{
  for (std::int32_t i = 0; i < m.arg(1); i++)
    std::printf("%" PRId32 "%c", m.at(m.arg(0) + i), i + 1 < m.arg(1) ? ' ' : '\n');
}
static void fn_load(MMCODE_VM& m)  { m.arg(0) = m.at(m.arg(0)); }
static void fn_count(MMCODE_VM&)   {}

static MMCODE_VM vm;   // static: never on the (small) task stack

int main()
{
  vm.register_fun("print", fn_print);
  vm.register_fun("putc",  fn_putc);
  vm.register_fun("read",  fn_read);
  vm.register_fun("halt",  fn_halt);
  vm.register_fun("dump",  fn_dump);
  vm.register_fun("load",  fn_load);
  vm.register_fun("count", fn_count);

  if (!vm.load(mm_program, sizeof(mm_program) / sizeof(mm_program[0])))
    return 1;

  // Cooperative execution: run 10000 jumps at a time.
  mm::status s;
  while ((s = vm.run(10000)) == mm::status::suspended)
    {
      // ESP-IDF: vTaskDelay(1);  // let other tasks and the watchdog run
    }

  if (s != mm::status::ok && s != mm::status::halted)
    {
      std::printf("error: %s at instruction %zu\n", mm::status_str(s), vm.error_pc());
      return 1;
    }
  std::printf("VM object: %zu bytes, program: %zu bytes (in flash)\n",
              sizeof(vm), sizeof(mm_program));
  return 0;
}
