// mmcode command line runner (host side).
//   mmcode_test <file.mm> [-t] [-s] [-o out.h] [cell ...]

#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// The needed header to make all works >.<!
#include "mmcode.hpp"

// cell type, data cells, max instructions
using vm = mmcode<std::int32_t, 1024, 512>;

// ---- Native functions callable from mmcode with "cll name" -------------
// Convention: arguments in [arg0]..[arg7], result (if any) in [arg0].
 
// cll print
static void fn_print(vm &m)
{
    std::printf("%" PRId32 "\n", m.arg(0));
}

// cll putc
static void fn_putc(vm &m)
{
    std::putchar(static_cast<char>(m.arg(0)));
}

// cll halt
static void fn_halt(vm &m)
{
    m.halt();
}

// cll read
static void fn_read(vm& m)
{
  long v = 0;
  m.arg(0) =
    std::scanf("%ld", &v) == 1 ? static_cast<std::int32_t>(v) : 0;
}

// cll load : arg0 = memory[arg0]
// (kept for old programs; "mov x *p" does it now)
static void fn_load(vm &m)
{
    m.arg(0) = m.at(m.arg(0));
}

// cll dump : prints memory[arg0 .. arg0+arg1-1] on one line
static void fn_dump(vm& m)
{
  const std::int32_t base = m.arg(0), n = m.arg(1);
  for (std::int32_t i = 0; i < n; i++)
    std::printf("%" PRId32 "%c", m.at(base + i), i + 1 < n ? ' ' : '\n');
}

// cll count : counts calls in the counter passed through m.user
static void fn_count(vm &m)
{
    ++*static_cast<long *>(m.user);
}

// Static storage: keeps the VM out of the stack (important on MCUs).
static vm coded;

int main(int argc, char* argv[])
{
  
  if (argc < 2)
    {
      std::fprintf(stderr,
        "usage: %s <file.mm> [-t] [-s] [-o out.h] [cell ...]\n"
        "  -t        print compile and run times\n"
        "  -s        print program and memory sizes\n"
        "  -o out.h  export the compiled bytecode as a C array\n"
        "  cell      memory cells to print after running\n", argv[0]);
      return EXIT_FAILURE;
    }

  bool timing = false, stats = false;
  const char* out_h = nullptr;
  int cells[64];
  int ncells = 0;

  for (int i = 2; i < argc; i++)
    {
        if (!std::strcmp(argv[i], "-t"))
	  timing = true;
        else if (!std::strcmp(argv[i], "-s"))
	  stats = true;
        else if (!std::strcmp(argv[i], "-o") && i + 1 < argc)
	  out_h = argv[++i];
        else if (ncells < 64)
	  cells[ncells++] = std::atoi(argv[i]);
    }

  long calls = 0;
  coded.user = &calls;

  // Must be registered BEFORE initialize():
  // "cll name" is resolved while compiling.
  coded.register_fun("print", fn_print);
  coded.register_fun("putc",  fn_putc);
  coded.register_fun("read",  fn_read);
  coded.register_fun("halt",  fn_halt);
  coded.register_fun("dump",  fn_dump);
  coded.register_fun("load",  fn_load);
  coded.register_fun("count", fn_count);

  using clock = std::chrono::steady_clock;
  const auto t0 = clock::now();
  
  if (!coded.initialize(argv[1]))
    {
      std::fprintf(stderr, "Compilation failed.\n");
      return EXIT_FAILURE;
    }
  
  const auto t1 = clock::now();

  if (out_h)
    {
      std::FILE *f = std::fopen(out_h, "w");
	
      if (!f || !coded.export_c(f, "mm_program"))
        {
          std::fprintf(stderr, "Cannot write %s\n", out_h);
          return EXIT_FAILURE;
        }
      
      std::fclose(f);
    }

  const bool ok = coded.run_code();
  const auto t2 = clock::now();
  std::fflush(stdout);

  for (int i = 0; i < ncells; i++)
    {
      if (cells[i] >= 0
            && static_cast<std::size_t>(cells[i]) < coded.memory.size())
            std::printf("memory[%d] = %" PRId32 "\n", cells[i],
                        coded.memory[cells[i]]);
      else
	  std::printf("memory[%d] = (out of memory)\n", cells[i]);
    }

  if (calls > 0)
    std::printf("cll count was called %ld times\n", calls);

  if (stats)
    std::fprintf(stderr, "program: %zu instructions (%zu bytes), VM object: %zu bytes\n",
                 coded.code_size(), coded.code_size() * sizeof(vm::instr), sizeof(vm));

  if (timing)
    {
      using ms = std::chrono::duration<double, std::milli>;
      std::fprintf(stderr, "compile: %.3f ms, run: %.3f ms\n",
                   ms(t1 - t0).count(), ms(t2 - t1).count());
    }

  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
