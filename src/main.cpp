#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "mmcode.hpp"

using vm = mmcode<int, 1024>;

// ---- Native functions callable from mmcode with "cll name" -------------
// Convention: arguments in [arg0]..[arg7], result (if any) in [arg0].

static void fn_print(vm& m)  { std::cout << m.arg(0) << '\n'; }          // cll print
static void fn_putc(vm& m)   { std::cout << static_cast<char>(m.arg(0)); } // cll putc
static void fn_read(vm& m)   { if (!(std::cin >> m.arg(0))) m.arg(0) = 0; } // cll read
static void fn_halt(vm& m)   { m.halt(); }                                // cll halt

// cll load : arg0 = memory[arg0]  (mmcode has no indirect *source* mode)
static void fn_load(vm& m)   { m.arg(0) = m.at(m.arg(0)); }

// cll dump : prints memory[arg0 .. arg0+arg1-1] on one line
static void fn_dump(vm& m)
{
  for (int i = 0; i < m.arg(1); i++)
    std::cout << m.at(m.arg(0) + i) << (i + 1 < m.arg(1) ? ' ' : '\n');
}

int main(int argc, char* argv[])
{
  if (argc < 2)
    {
      std::cerr << "usage: " << argv[0] << " <file.mm> [-t] [cell ...]\n"
                << "  -t      print compile and run times\n"
                << "  cell    memory cells to print after running\n";
      return EXIT_FAILURE;
    }

  bool timing = false;
  std::vector<int> cells;
  for (int i = 2; i < argc; i++)
    {
      std::string a = argv[i];
      if (a == "-t") timing = true;
      else           cells.push_back(std::stoi(a));
    }

  vm coded;

  // Must be registered BEFORE initialize(): "cll name" is resolved while compiling.
  coded.register_fun("print", fn_print);
  coded.register_fun("putc",  fn_putc);
  coded.register_fun("read",  fn_read);
  coded.register_fun("halt",  fn_halt);
  coded.register_fun("dump",  fn_dump);
  coded.register_fun("load",  fn_load);

  // A capturing lambda also works (std::function):
  long calls = 0;
  coded.register_fun("count", [&calls](vm&) { ++calls; });

  using clock = std::chrono::steady_clock;
  auto t0 = clock::now();
  if (!coded.initialize(argv[1]))
    {
      std::cerr << "Compilation failed.\n";
      return EXIT_FAILURE;
    }
  auto t1 = clock::now();
  bool ok = coded.run_code();
  auto t2 = clock::now();

  for (int c : cells)
    std::cout << "memory[" << c << "] = " << coded.at(c) << '\n';

  if (calls > 0)
    std::cout << "cll count was called " << calls << " times\n";

  if (timing)
    {
      using ms = std::chrono::duration<double, std::milli>;
      std::cerr << "compile: " << ms(t1 - t0).count() << " ms, "
                << "run: "     << ms(t2 - t1).count() << " ms\n";
    }

  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
