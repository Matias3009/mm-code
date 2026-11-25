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
  using native_fn = std::function<void(mmcode<T,N>&)>;
  // ()
  // Create an mmcode object.
  mmcode();

  // Array that represents the memory that
  // the code can access
  std::array<T, N> memory;

  std::size_t args_base = N - MMCODE_ARGS;

  // (file_name)
  // Initialize the object with a filename and
  // "compiles" it.
  bool initialize(std::string filename);

  bool run_code();

  bool register_fun(const std::string& name, native_fn fn);
  T& arg(std::size_t i);
  void halt();

  template <typename I>
  T& at(I addr);
  
private:
  bool is_loaded;

  bool flag_zero = false;
  bool flag_borr = false;
  bool halted_ = false;

  std::size_t now_ = 0;
  std::size_t end_ = 0;
  
  std::vector<native_fn> funs_;
  std::unordered_map<std::string, std::size_t> fun_names;
  
  std::unordered_map<std::string, std::string> var_names;
  std::unordered_map<std::string, std::size_t> tag_names;
  std::unordered_map<std::string, std::vector<std::size_t>> blind_tags;
  
  // (stream_file)
  // Converts the text to objects.
  bool compile(std::istream& stream);
  
  // (string*)
  // Removes whitespaces in front and back of the string.
  void trim(std::string& str);

  // (string&, vector-string&)
  // Separates by spaces.
  void separator(const std::string& str, std::vector<std::string>& vec);

  bool convert_line(std::string line, int line_c);

  // (string, line)
  // Display error in the specific line
  inline bool error_print(std::string, int line);

  // (string)
  // Changes the variable names with the address
  bool var_bind(std::vector<std::string>& vec, int line);

  bool res_name(const std::vector<std::string>& vec, int line);
  
  bool handle_tags();
  
  bool is_number(std::string g);
  
  bool parse_n(std::string_view s, T& out, int line);

  bool mem_w(T value, int line);

  bool mem_wdest(const std::string& tag, int line);
  
  bool mem_wbinaries(op base, std::string_view dst, std::string_view src, int line);
  
  bool to_memory(std::vector<std::string>& vec, int line);

  inline void arith(op o, T& dst, const T& src);

  bool cmp_res(cond c) const;
};
  

#include "mmcode_defs.hpp"
