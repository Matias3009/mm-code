#pragma once

#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include <unordered_map>
#include <utility>

#define MAX_CHAR_LINE 256
#define CHAR_DELIM '\n'
#define CHAR_SPACE " \t\n\r\f\v"
#define MMCODE_COMMENT_CHAR '#'
#define MMCODE_MAX_FUN 20

enum class command
  {
    COPY_MEM,
    COPY_RMEM,
    COPY_LMEM,
    COPY_LRMEM,
    
    GOTO_TAG,
    NAME_TAG,
    
    CALL_FUN,
    
    ADDT_MEM,
    ADDT_RMEM,
    ADDT_LMEM,
    ADDT_LRMEM,
    
    SUBT_MEM,
    SUBT_RMEM,
    SUBT_LMEM,
    SUBT_LRMEM,
    
    MULT_MEM,
    MULT_RMEM,
    MULT_LMEM,
    MULT_LRMEM,
    
    DIVT_MEM,
    DIVT_RMEM,
    DIVT_LMEM,
    DIVT_LRMEM,
    
    SHRT_MEM,
    SHRT_RMEM,
    SHRT_LMEM,
    SHRT_LRMEM,
    
    SHLT_MEM,
    SHLT_RMEM,
    SHLT_LMEM,
    SHLT_LRMEM,
    
    ANDT_MEM,
    ANDT_RMEM,
    ANDT_LMEM,
    ANDT_LRMEM,
    
    AORT_MEM,
    AORT_RMEM,
    AORT_LMEM,
    AORT_LRMEM,

    CMPT_MEM,
    CMPT_RMEM,
    CMPT_LMEM,
    CMPT_LRMEM,

    JUMP_CMP,
    
    ERROR
  };
  
template<typename T>
struct memory_bind //to_delete
{
  long address;
  T* real_addr;    
};

struct code_line
{
  command com_;
  std::size_t arg1;
  std::size_t arg2;
};

template <typename T, std::size_t N>
class mmcode
{
public:
    
  // ()
  // Create an mmcode object.
  mmcode();

  // Array that represents the memory that
  // the code can access
  std::array<T, N> memory;

  // (file_name)
  // Initialize the object with a filename and
  // "compiles" it.
  bool initialize(std::string filename);

  void run_code();

private:
  bool is_loaded;
  bool is_initialized;

  std::size_t start_ = 0;
  std::size_t now_ = 0;
  std::size_t run_now_ = 0;
  std::size_t end_ = 0;
  std::size_t start_call_args_ = 100;

  std::array<void (*)(mmcode<T,N>&), MMCODE_MAX_FUN> funs_;
  
  std::unordered_map<std::string, std::string> var_names;
  std::unordered_map<std::string, std::size_t> tag_names;
  std::unordered_map<std::string, std::vector<std::size_t>> blind_tags; 
  // (stream_file)
  // Converts the text to objects.
  bool compile(std::ifstream* stream);

  // (char_line, code_line*)
  // Convert the line to a code_line struct.
  bool convert_line(char line[MAX_CHAR_LINE], code_line& code);

  // (string*)
  // Removes whitespaces in front and back of the string.
  void trim(std::string* str);

  // (string&, vector-string&)
  // Separates by spaces.
  void separator(const std::string& str, std::vector<std::string>& vec);

  // (string&)
  // returns true if the command is a valid one.
  bool type_command(const std::string& str);

  // (string, line)
  // Display error in the specific line
  void error_print(std::string, int line);

  // (string)
  // Changes the variable names with the address
  bool var_bind(std::vector<std::string>& vec);

  void handle_tags();
  
  bool is_number(std::string g);
  
  void to_memory(std::vector<std::string>& vec);

  std::array<const char*, 20> defined_coms =
    {"mov",
     "add",
     "sub",
     "mul",
     "div",
     "shl",
     "shr",
     "and",
     "aor",
     "cmp",
     "cll",
     "tag",
     "jmp",
     "je",
     "jne",
     "jg",
     "jge",
     "jl",
     "jle",
     "res"};
};
  

#include "mmcode_defs.hpp"
