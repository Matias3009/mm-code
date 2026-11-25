
template <typename T, std::size_t N>
mmcode<T,N>::mmcode()
{
  is_loaded = false;
  is_initialized = false;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::initialize(std::string filename)
{
  std::ifstream code_file;
  code_file.open(filename, std::ifstream::in);

  if (!code_file.is_open())
    return false;

  return compile(&code_file);
}

template <typename T, std::size_t N>
bool mmcode<T,N>::compile(std::ifstream* stream)
{
  char line[MAX_CHAR_LINE];
  int line_count = 0;
  
  while (stream->good())
    {
      stream->getline(line, MAX_CHAR_LINE);
      code_line code;

      line_count++;
      
      if (!convert_line(line, code))
	continue;    
     
    }

  handle_tags();

  return true;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::convert_line(char line[MAX_CHAR_LINE], code_line& code)
{
  std::string str_line(line);
  trim(&str_line);
  
  if (str_line.size() == 0)
    return false;

  std::vector<std::string> vec;
  separator(str_line, vec);

  // If comment
  if (vec.at(0)[0] == MMCODE_COMMENT_CHAR)
    return false;

  for (auto& l : vec) //sacar luego
    std::cout << l;
  std::cout << '\n';

  if (!type_command(vec.at(0)))
    {
      error_print("Not existing command: " + vec.at(0), -1);
    }
  
  if (vec.size() == 1)
    return false;

  if (var_bind(vec))
    return false;

  to_memory(vec);
  
  return true;
}

template <typename T, std::size_t N>
void mmcode<T,N>::trim(std::string* str)
{
  size_t end = str->find_last_not_of(CHAR_SPACE);
  if (end == std::string::npos)
    {
      str->clear();
      return;
    }

  str->erase(end+1);

  end = str->find_first_not_of(CHAR_SPACE);
  str->erase(0, end);
  
  return;
}

template <typename T, std::size_t N>
void mmcode<T,N>::separator(const std::string& str, std::vector<std::string>& vec)
{
  bool is_space = false;
  bool is_quote = false;

  std::string now_line;
  
  for (auto& now_char : str)
    {
      if (now_char == '\t' || now_char == ' ')
	{
	  if (is_quote)
	    {
	      now_line += now_char;
	      continue;
	    }
	  
	  if (!is_space && now_line.size() > 0)
	    {
	      vec.push_back(now_line);
	      now_line.clear();
	    }
	    
	  is_space = true;
	  continue;
	}

      if (now_char == '"')
	{
	  is_quote = !is_quote;
	  continue;
	}

      now_line += now_char;
      is_space = false;
    }
  
  if (now_line.size() > 0)
    {
      vec.push_back(now_line);
    }
  
}

template <typename T, std::size_t N>
bool mmcode<T,N>::type_command(const std::string& str)
{
  bool rst = false;
  for (std::size_t i = 0; i < defined_coms.size(); i++)
    {
      if (str == defined_coms[i])
	rst = true;
    }
  return rst;
}

template <typename T, std::size_t N>
void mmcode<T,N>::error_print(std::string g, int line)
{
  std::cerr << "ERROR: " << g << " --in line: " << line << '\n';
}

template <typename T, std::size_t N>
bool mmcode<T,N>::var_bind(std::vector<std::string>& vec)
{
  if (vec.at(0) == "res")
    {
      if (vec.size() < 3)
	{
	  error_print("Not enough arguments in defined name.", -1);
	}
      if (vec.at(1)[0] == '$' || vec.at(1)[0] == '*')
	{
	  error_print("Do not use symbols ($ *) to defined names.", -1);
	  return true;
	}
      if (vec.at(2)[0] == '$' || vec.at(2)[0] == '*')
	{
	  error_print("The argument in a name definition must be an address.",-1);
	  return true;
	}
      if (!is_number(vec.at(2)))
	{
	  error_print("Not a valid address as argument.", -1);
	  return true;
	}
      if (is_number(vec.at(1)))
	{
	  error_print("Name cannot be a number.", -1);
	  return true;
	}
      var_names[vec.at(1)] = vec.at(2);
      return true;
    }

  if (vec.size() < 3)
    {
      return false;
    }
  
  std::string substr1;
  std::string substr2;
  bool L = false;
  bool R = false;
  bool fineL = true;
  bool fineR = true;
  
  if (vec.at(1)[0] == '$' || vec.at(1)[0] == '*')
    {
      substr1 = vec.at(1).substr(1);
      L = true;
    }
  else
    {
      substr1 = vec.at(1);
    }
  if (vec.at(2)[0] == '$' || vec.at(2)[0] == '*')
    {
      substr2 = vec.at(2).substr(1);
      R = true;
    }
  else
    {
      substr2 = vec.at(2);
    }

  if (substr1.front() == '[' && substr1.back() == ']')
    {
      substr1.erase(substr1.begin());
      substr1.erase(substr1.end()-1);
    }
  else
    fineL = false;

  if (substr2.front() == '[' && substr2.back() == ']')
    {
      substr2.erase(substr2.begin());
      substr2.erase(substr2.end()-1);
    }
  else
    fineR = false;
  
  if (fineL)
    {  
      if (var_names.contains(substr1))
	{
	  if (L)
	    vec.at(1) = vec.at(1).front()+var_names[substr1];
	  else
	    vec.at(1) = var_names[substr1];
	}
      else
	{
	  error_print("Name: "+substr1+" not defined (yet?).", -1);
	}
    }
  
  if (fineR)
    {
      if (var_names.contains(substr2))
	{
	  if (R)
	    vec.at(2) = vec.at(2).front()+var_names[substr2];
	  else
	    vec.at(2) = var_names[substr2];
	}
      else
	{
	  error_print("Name: "+substr2+" not defined (yet?).", -1);
	}
    }
  
  return false;
}

template <typename T, std::size_t N>
void mmcode<T,N>::handle_tags()
{
  for (const auto& [key,value] : blind_tags)
    {
      if (!tag_names.contains(key))
	{
	  error_print("there is no tag with the name " +key, -1);
	  continue;
	}

      std::size_t pos = tag_names[key];
      for (const auto& d : value)
	{
	  memory[d] = pos;
	}
    }
}

template <typename T, std::size_t N>
void mmcode<T,N>::to_memory(std::vector<std::string>& vec)
{
  
  std::string com = vec.at(0);
  
  if (vec.size() < 3)
    goto tparams;
  if (com == "mov")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::COPY_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::COPY_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::COPY_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::COPY_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
    }
  else if (com == "add")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::ADDT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::ADDT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::ADDT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::ADDT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
    }
  else if (com == "sub")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::SUBT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::SUBT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::SUBT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::SUBT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}      
    }
  else if (com == "mul")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::MULT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::MULT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::MULT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::MULT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
    }
  else if (com == "div")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::DIVT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::DIVT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::DIVT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::DIVT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}      
    }
  else if (com == "shl")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::SHLT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::SHLT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::SHLT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::SHLT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
    }
  else if (com == "shr")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::SHRT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::SHRT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::SHRT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::SHRT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
    }
  else if (com == "and")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::ANDT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::ANDT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::ANDT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::ANDT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}      
    }
  else if (com == "aor")
    {
      bool L = false;
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::AORT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::AORT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::AORT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::AORT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}      
    }
  else if (com == "cmp")
    {
      bool L = false;
      
      if (vec.at(1)[0] == '$')
	{
	  error_print("do not use $ in destination", -1);
	  return;
	}
      if (vec.at(2)[0] == '*')
	{
	  error_print("do not use * in source", -1);
	  return;
	}
      if (vec.at(1)[0] == '*')
	{
	  vec.at(1).erase(0,1);
	  L = true;
	}
      if (!is_number(vec.at(1)))
	{
	  error_print("not a valid memory address", -1);
	}
      if (vec.at(2)[0] == '$')
	{
	  vec.at(2).erase(0,1);
	  if (L)
	    memory[now_] = static_cast<T>(command::CMPT_LRMEM);
	  else
	    memory[now_] = static_cast<T>(command::CMPT_RMEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
      else
	{
	  if (L)
	    memory[now_] = static_cast<T>(command::CMPT_LMEM);
	  else
	    memory[now_] = static_cast<T>(command::CMPT_MEM);
	  now_++;
	  memory[now_] = std::stoi(vec.at(1));
	  now_++;
	  memory[now_] = std::stoi(vec.at(2));
	}
    }
  else if (com == "cll")
    {
      
    }

  now_++;
  return;
 tparams:
  if (com == "tag")
    {
      if (tag_names.contains(vec.at(1)))
	{
	  error_print("Re-definition of the tag "+vec.at(1),-1);
	  return;
	}
      tag_names[vec.at(1)] = now_;
      memory[now_] = static_cast<T>(command::NAME_TAG);
    }
  else if(com == "jmp")
    {
      memory[now_] = static_cast<T>(command::GOTO_TAG);
      now_++;
      memory[now_] = 0;
      blind_tags[vec.at(1)].push_back(now_);
    }
  else if (com == "je")
    {
      memory[now_] = static_cast<T>(command::JUMP_CMP);
      now_++;
      memory[now_] = 0; // equal
      now_++;
      memory[now_] = 0;
      blind_tags[vec.at(1)].push_back(now_);
    }
  else if (com == "jne")
    {
      memory[now_] = static_cast<T>(command::JUMP_CMP);
      now_++;
      memory[now_] = 1; // not equal
      now_++;
      memory[now_] = 0;
      blind_tags[vec.at(1)].push_back(now_);
    }
  else if (com == "jg")
    {
      memory[now_] = static_cast<T>(command::JUMP_CMP);
      now_++;
      memory[now_] = 3; // greater
      now_++;
      memory[now_] = 0;
      blind_tags[vec.at(1)].push_back(now_);
    }
  else if (com == "jge")
    {
      memory[now_] = static_cast<T>(command::JUMP_CMP);
      now_++;
      memory[now_] = 5; // greater equal
      now_++;
      memory[now_] = 0;
      blind_tags[vec.at(1)].push_back(now_);
    }
  else if (com == "jl")
    {
      memory[now_] = static_cast<T>(command::JUMP_CMP);
      now_++;
      memory[now_] = 2; // lower
      now_++;
      memory[now_] = 0;
      blind_tags[vec.at(1)].push_back(now_);
    }
  else if (com == "jle")
    {
      memory[now_] = static_cast<T>(command::JUMP_CMP);
      now_++;
      memory[now_] = 4; // lower equal
      now_++;
      memory[now_] = 0;
      blind_tags[vec.at(1)].push_back(now_);
    }
  now_++;
  end_ = now_-1;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::is_number(std::string g){
  for (auto& c : g)
    if (c < '0' || c > '9')
      return false;
  return true;
}

template<typename T, std::size_t N>
void mmcode<T,N>::run_code()
{
  static bool flag_zero = true;
  static bool flag_borr = false;
  static bool jumping = false;
  static bool jumped = false;
  run_now_ = start_;


  
  while(run_now_ < memory.size() && run_now_ < end_)
    {
      command com = static_cast<command>(memory[run_now_]);
      
      switch(com)
	{
	case command::COPY_MEM:
	  run_now_++;
	  memory[memory[run_now_]] = memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::COPY_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] = memory[run_now_+1];
	  run_now_++;
	  break;
	case command::COPY_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] = memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::COPY_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] = memory[run_now_+1];
	  break;
	  
	case command::CALL_FUN:
	  run_now_++;
	  if (memory[run_now_] < MMCODE_MAX_FUN)
	    {
	      funs_[memory[run_now_]](*this);
	    }
	  break;
	case command::GOTO_TAG:
	  run_now_++;
	  run_now_ = memory[run_now_];
	  jumping = true;
	  break;
	case command::NAME_TAG:
	  // ignore
	  break;
	  
	case command::ADDT_MEM:
	  run_now_++;
	  memory[memory[run_now_]] += memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::ADDT_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] += memory[run_now_+1];
	  run_now_++;
	  break;
	case command::ADDT_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] += memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::ADDT_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] += memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::SUBT_MEM:
	  run_now_++;
	  memory[memory[run_now_]] -= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::SUBT_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] -= memory[run_now_+1];
	  run_now_++;
	  break;
	case command::SUBT_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] -= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::SUBT_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] -= memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::MULT_MEM:
	  run_now_++;
	  memory[memory[run_now_]] *= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::MULT_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] *= memory[run_now_+1];
	  run_now_++;
	  break;
	case command::MULT_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] *= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::MULT_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] *= memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::DIVT_MEM:
	  run_now_++;
	  if (memory[memory[run_now_+1]] == 0)
	    {
	      error_print("Division by zero!", -1);
	    }
	  memory[memory[run_now_]] /= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::DIVT_RMEM:
	  run_now_++;
	  if (memory[run_now_+1] == 0)
	    {
	      error_print("Division by zero!", -1);
	    }
	  memory[memory[run_now_]] /= memory[run_now_+1];
	  run_now_++;
	  break;
	case command::DIVT_LMEM:
	  run_now_++;
	  if (memory[memory[run_now_+1]] == 0)
	    {
	      error_print("Division by zero!", -1);
	    }
	  memory[memory[memory[run_now_]]] /= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::DIVT_LRMEM:
	  run_now_++;
	  if (memory[run_now_+1] == 0)
	    {
	      error_print("Division by zero!", -1);
	    }
	  memory[memory[memory[run_now_]]] /= memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::SHRT_MEM:
	  run_now_++;
	  memory[memory[run_now_]] >>= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::SHRT_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] >>= memory[run_now_+1];
	  run_now_++;
	  break;
	case command::SHRT_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] >>= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::SHRT_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] >>= memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::SHLT_MEM:
	  run_now_++;
	  memory[memory[run_now_]] <<= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::SHLT_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] <<= memory[run_now_+1];
	  run_now_++;
	  break;
	case command::SHLT_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] <<= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::SHLT_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] <<= memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::ANDT_MEM:
	  run_now_++;
	  memory[memory[run_now_]] &= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::ANDT_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] &= memory[run_now_+1];
	  run_now_++;
	  break;
	case command::ANDT_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] &= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::ANDT_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] &= memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::AORT_MEM:
	  run_now_++;
	  memory[memory[run_now_]] |= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::AORT_RMEM:
	  run_now_++;
	  memory[memory[run_now_]] |= memory[run_now_+1];
	  run_now_++;
	  break;
	case command::AORT_LMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] |= memory[memory[run_now_+1]];
	  run_now_++;
	  break;
	case command::AORT_LRMEM:
	  run_now_++;
	  memory[memory[memory[run_now_]]] |= memory[run_now_+1];
	  run_now_++;
	  break;
	  
	case command::CMPT_MEM:
	  run_now_++;
	  if (memory[memory[run_now_]] == memory[memory[run_now_+1]])
	    flag_zero = true;
	  else
	    flag_zero = false;
	  if (memory[memory[run_now_]] < memory[memory[run_now_+1]])
	    flag_borr = true;
	  else
	    flag_borr = false;
	  run_now_++;
	  break;
	case command::CMPT_RMEM:
	  run_now_++;
	  if (memory[memory[run_now_]] == memory[run_now_+1])
	    flag_zero = true;
	  else
	    flag_zero = false;
	  if (memory[memory[run_now_]] < memory[run_now_+1])
	    flag_borr = true;
	  else
	    flag_borr = false;
	  run_now_++;
	  break;
	case command::CMPT_LMEM:
	  run_now_++;
	  if (memory[memory[memory[run_now_]]] == memory[memory[run_now_+1]])
	    flag_zero = true;
	  else
	    flag_zero = false;
	  if (memory[memory[memory[run_now_]]] < memory[memory[run_now_+1]])
	    flag_borr = true;
	  else
	    flag_borr = false;
	  run_now_++;
	  break;
	case command::CMPT_LRMEM:
	  run_now_++;
	  if (memory[memory[memory[run_now_]]] == memory[run_now_+1])
	    flag_zero = true;
	  else
	    flag_zero = false;
	  if (memory[memory[memory[run_now_]]] < memory[run_now_+1])
	    flag_borr = true;
	  else
	    flag_borr = false;
	  run_now_++;
	  break;
	  
	case command::JUMP_CMP:
	  run_now_++;
	  
	  switch (memory[run_now_])
	    {
	    case 0:
	      if (flag_zero)
		{
		  run_now_ = memory[run_now_+1];
		  jumped = true;
		}
	      break;
	    case 1:
	      if (!flag_zero)
		{
		  run_now_ = memory[run_now_+1];
		  jumped = true;
		}
	      break;
	    case 2:
	      if (flag_borr)
		{
		  run_now_ = memory[run_now_+1];
		  jumped = true;
		}
	      break;
	    case 3:
	      if (!flag_borr)
		{
		  run_now_ = memory[run_now_+1];
		  jumped = true;
		}
	      break;
	    case 4:
	      if (flag_borr || flag_zero)
		{
		  run_now_ = memory[run_now_+1];
		  jumped = true;
		}
	      break;
	    case 5:
	      if (!flag_borr || flag_zero)
		{
		  run_now_ = memory[run_now_+1];
		  jumped = true;
		}
	      break;
	    }
	  if (jumped)
	    {
	      jumping = true;
	      jumped = false;
	    }
	  break;
	default:
	  break;
	}
      if (!jumping)  
	run_now_++;
      else
	jumping = false;
    }
}
