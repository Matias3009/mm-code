#pragma once

#include <charconv>
#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
#include <iostream>
#include <unordered_map>
#include <array>
#include <functional>

#define CHAR_SPACE " \t\n\r\f\v"

constexpr char  MMCODE_COMMENT_CHAR = '#';
constexpr std::size_t MMCODE_ARGS = 8;

enum class op : int {MOV, ADD, SUB, MUL, DIV, SHL, SHR, AND, AOR, CMP, COUNT};
constexpr int MODE_R = 1;
constexpr int MODE_L = 2;
constexpr int BINARY_END = static_cast<int>(op::COUNT)*4;

enum special_op : int {GOTO_TAG = BINARY_END, JUMP_CMP, CALL_FUN};
enum cond : int {EQ, NE, LT, GT, LE, GE};


template <typename T, std::size_t N>
class mmcode
{
  static_assert(std::is_integral_v<T>, "T must be an integral type!");
  static_assert(N > MMCODE_ARGS +2, "N is too small!");

public:
  // Signature of a C++ function callable from mmcode with "cll name".
  using native_fn = std::function<void(mmcode<T,N>&)>;

  // ()
  // Creates an mmcode object with all the memory set to 0.
  mmcode();

  // Array that represents the memory that
  // the code can access (program + data).
  std::array<T, N> memory;

  // First cell of the [arg0]..[arg7] area used by "cll".
  // Change it before initialize(). Default: the last 8 cells.
  std::size_t args_base = N - MMCODE_ARGS;

  // (file_name)
  // Opens the file and compiles it into memory.
  // Returns false if the file can't be opened or the code has errors.
  bool initialize(std::string filename);

  // ()
  // Runs the compiled program from cell 0 until it ends or halts.
  // Returns false on a runtime error (bad address, zero division...).
  bool run_code();

  // (name, function)
  // Registers a C++ function callable with "cll name". Call it before
  // initialize(). Returns false if the name is already registered.
  bool register_fun(const std::string& name, native_fn fn);

  // (i)
  // Returns a reference to argument i (memory[args_base + i]).
  // Meant for native functions. Throws if out of memory.
  T& arg(std::size_t i);

  // ()
  // Stops run_code() when the current native function returns.
  void halt();

  // (address)
  // Bounds-checked access to memory[address].
  // Throws std::out_of_range if address < 0 or >= N.
  template <typename I>
  T& at(I addr);

private:
  bool is_loaded;          // true after compile() (not read anywhere yet)

  bool flag_zero = false;  // set by cmp: dst == src
  bool flag_borr = false;  // set by cmp: dst <  src (signed)
  bool halted_ = false;    // set by halt()

  std::size_t now_ = 0;    // next free cell while compiling
  std::size_t end_ = 0;    // first cell after the compiled program

  std::vector<native_fn> funs_;                            // registered functions
  std::unordered_map<std::string, std::size_t> fun_names;  // name -> index in funs_

  std::unordered_map<std::string, std::string> var_names;  // res name -> address
  std::unordered_map<std::string, std::size_t> tag_names;  // tag -> code address
  std::unordered_map<std::string, std::vector<std::size_t>> blind_tags; // pending jumps

  // (stream)
  // Compiles every line of the stream, resolves the tags and frees
  // the compile-time tables. Returns false if any line had an error.
  bool compile(std::istream& stream);

  // (string&)
  // Removes whitespaces in front and back of the string (in place).
  void trim(std::string& str);

  // (string, vector-string&)
  // Splits the string by spaces/tabs into vec. Text between "" is
  // kept as one token (the quotes are removed).
  void separator(const std::string& str, std::vector<std::string>& vec);

  // (line, line_number)
  // Removes the comment, tokenizes and compiles one line.
  // Returns false only on error (empty lines and comments return true).
  bool convert_line(std::string line, int line_c);

  // (message, line_number)
  // Prints "ERROR: message --in line: n" to stderr. Always returns false.
  inline bool error_print(std::string, int line);

  // (tokens, line_number)
  // Replaces [name] by its address in every operand ($[x] and *[x] too).
  // Returns false if a name is not defined.
  bool var_bind(std::vector<std::string>& vec, int line);

  // (tokens, line_number)
  // Handles "res name address": validates it and saves the name.
  // Returns false on error.
  bool res_name(const std::vector<std::string>& vec, int line);

  // ()
  // Writes the address of each tag into the pending jumps, sets end_ and
  // warns about overlaps. Returns false if a tag doesn't exist.
  bool handle_tags();

  // (string)
  // Returns true if the string is an integer (optional leading '-').
  bool is_number(std::string g);

  // (text, out, line_number)
  // Converts text to a T with std::from_chars into out.
  // Returns false (and prints an error) if it isn't a valid number.
  bool parse_n(std::string_view s, T& out, int line);

  // (value, line_number)
  // Writes value at memory[now_] and advances now_. Keeps 2 free cells
  // at the end. Returns false if the program doesn't fit.
  bool mem_w(T value, int line);

  // (tag, line_number)
  // Writes a 0 placeholder for a jump target and records it in
  // blind_tags, to be filled by handle_tags(). Returns false if full.
  bool mem_wdest(const std::string& tag, int line);

  // (operation, destination, source, line_number)
  // Compiles a 2-operand instruction: reads the $ and * prefixes,
  // writes opcode (op*4 + mode), dst and src. Returns false on error.
  bool mem_wbinaries(op base, std::string_view dst, std::string_view src, int line);

  // (tokens, line_number)
  // Compiles one instruction (mov..cmp, tag, jmp, j*, cll) into memory.
  // Returns false on error.
  bool to_memory(std::vector<std::string>& vec, int line);

  // (operation, dst, src)
  // UNUSED: declared but never defined, run_code() does this with the
  // MM_OP macros. Can be removed.
  inline void arith(op o, T& dst, const T& src);

  // (condition)
  // Returns true if the condition (EQ, NE, LT, GT, LE, GE) holds for
  // the flags set by the last cmp.
  bool cmp_res(cond c) const;
};


#include "mmcode_defs.hpp"
