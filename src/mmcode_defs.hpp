
template <typename T, std::size_t N>
mmcode<T,N>::mmcode()
{
  is_loaded = false;
  memory.fill(0);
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

      line_count++;
      
      if (!convert_line(line, line_count))
	continue;         
    }

  handle_tags();

  return true;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::convert_line(char line[MAX_CHAR_LINE], int line_c)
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

  if (var_bind(vec))
    return false;

  return to_memory(vec, line_c);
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
inline bool mmcode<T,N>::error_print(std::string g, int line)
{
  std::cerr << "ERROR: " << g << " --in line: " << line << '\n';
  return false;
}

template <typename T, std::size_t N>
template <typename I>
T& mmcode<T,N>::at(I addr)
{
  if (addr < 0 || static_cast<std::size_t>(addr) >= N)
    throw std::out_of_range("Out of memory direction: "+std::to_string(addr));
  return memory[static_cast<std::size_t>(addr)];
}

template <typename T, std::size_t N>
bool mmcode<T,N>::var_bind(std::vector<std::string>& vec)
{
  if (vec.at(0) == "res")
    {
      if (vec.size() < 3)
	{
	  error_print("Not enough arguments in defined name.", -1);
	  return true;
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
bool mmcode<T,N>::handle_tags()
{
  bool is_ok = true;
  for (const auto& [key,value] : blind_tags)
    {
      auto it = tag_names.find(key);
      if (it == tag_names.end())
	{
	  is_ok = error_print("There is no tag: "+ key, -1);
	  continue;
	}
      for (std::size_t p : value)
	memory[p] = static_cast<T>(it->second);
    }
  end_ = now_;
  return is_ok;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::mem_w(T value, int line)
{
  if (now_ >= N) return error_print("Program doesnt fit in memory!", line);
  memory[now_++] = value;
  return true;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::mem_wdest(const std::string& tag, int line)
{
  blind_tags[tag].push_back(now_);
  return mem_w(0, line);
}

template <typename T, std::size_t N>
bool mmcode<T,N>::mem_wbinaries(op base, std::string_view dst, std::string_view src, int line)
{
  int modo = 0;
  if (!dst.empty() && dst.front() == '$')
    return error_print("Dont use $ in the destination", line);
  if (!src.empty() && src.front() == '*')
    return error_print("Dont use * in the destination", line);

  if (!dst.empty() && dst.front() == '*')
    {
      modo |= MODE_L;
      dst.remove_prefix(1);
    }
  if (!src.empty() && src.front() == '$')
    {
      modo |= MODE_R;
      src.remove_prefix(1);
    }

  T a,b;

  if (!parse_n(dst,a,line) || !parse_n(src,b,line))
    return false;

  return mem_w(static_cast<int>(base)*4+modo, line) && mem_w(a, line) && mem_w(b, line);
}

template <typename T, std::size_t N>
bool mmcode<T,N>::to_memory(std::vector<std::string>& vec, int line)
{
  static const std::unordered_map<std::string_view, op> binaries = {
    {"mov", op::MOV}, {"add", op::ADD}, {"sub", op::SUB},
    {"mul", op::MUL}, {"div", op::DIV}, {"shl", op::SHL},
    {"shr", op::SHR}, {"and", op::AND}, {"aor", op::AOR},
    {"cmp", op::CMP}
  };
  static const std::unordered_map<std::string_view, cond> jumps = {
    {"je", EQ}, {"jne", NE}, {"jl", LT}, {"jg", GT}, {"jle", LE}, {"jge", GE}
  };

  const std::string& com = vec.at(0);

  if (auto it = binaries.find(com); it != binaries.end())
    {
      if (vec.size() != 3)
	return error_print(com+" necesita 2 argumentos!", line);
      return mem_wbinaries(it->second, vec[1], vec[2], line);
    }

  if (vec.size() != 2)
    return error_print(com+" necesita 1 argumento!", line);

  if (com == "tag")
    {
      if (tag_names.contains(vec[1]))
	return error_print("tag redefinido: "+vec[1], line);
      tag_names[vec[1]] = now_;
      return true;
    }
  

  if (com == "jmp")
    return mem_w(GOTO_TAG, line) && mem_wdest(vec[1], line);
  
  if (auto it = jumps.find(com); it != jumps.end())
    return mem_w(JUMP_CMP, line) && mem_w(it->second, line) && mem_wdest(vec[1], line);

  return error_print("Unknown command: "+com, line);
}

template <typename T, std::size_t N>
bool mmcode<T,N>::is_number(std::string g){
  if (g.size()==0)
    return false;
  int start_s = 0;
  if (g[0] == '-')
    {
      start_s = 1;
    }
  for (auto& c : g.substr(start_s))
    if (c < '0' || c > '9')
      return false;
  return true;
}

template<typename T, std::size_t N>
bool mmcode<T,N>::parse_n(std::string_view s, T& out, int line)
{
  auto [p, ec] = std::from_chars(s.data(), s.data()+s.size(), out);
  if (s.empty() || ec != std::errc{} || p != s.data() +s.size())
    return error_print("Numero no valido: " + std::string(s), line);
  return true;
}

template<typename T, std::size_t N>
bool mmcode<T,N>::run_code()
{
  std::size_t pc = 0;
  flag_zero = false;
  flag_zero = false;
  try
    {
      while (pc < end_)
	{
	  T word = memory[pc];

	  if (word >= 0 && word < BINARY_END)
	    {
	      const int base = word / 4;
	      const int modo = word % 4;
	      const T a = at(pc +1);
	      const T b = at(pc +2);

	      T& dst = (modo & MODE_L)? at(at(a)) : at(a);
	      const T src = (modo & MODE_R)? b : at(b);

	      arith(static_cast<op>(base), dst, src);
	      pc += 3;
	      continue;	  
	    }

	  switch(word)
	    {
	    case GOTO_TAG:
	      pc = static_cast<std::size_t>(at(pc+1));
	      break;
	  
	    case JUMP_CMP:
	      pc = cmp_res(static_cast<cond>(at(pc+1)))
		? static_cast<std::size_t>(at(pc+2))
		: pc +3;
	      break;

	    default:
	      throw std::runtime_error("invalid opcode encountered: "+std::to_string(pc));
	    }
	}
    }
  catch (const std::exception& e)
    {
      error_print(e.what(), -1);
      return false;
    }
  return true;
}

template <typename T, std::size_t N>
inline void mmcode<T,N>::arith(op o, T& dst, const T& src)
{
  switch (o)
    {
    case op::MOV:
      dst = src;
      break;
    case op::ADD:
      dst += src;
      break;
    case op::SUB:
      dst -= src;
      break;
    case op::MUL:
      dst *= src;
      break;
    case op::DIV:
      if (src==0)
	throw std::runtime_error("zero division!");
      dst /= src;
      break;
    case op::SHL:
      dst <<= src;
      break;
    case op::SHR:
      dst >>= src;
      break;
    case op::AND:
      dst &= src;
      break;
    case op::AOR:
      dst |= src;
      break;
    case op::CMP:
      flag_zero = (dst == src);
      flag_borr = (dst < src);      
      break;
    case op::COUNT:
      break;
    }
}

template <typename T, std::size_t N>
bool mmcode<T,N>::cmp_res(cond c) const
{
  switch(c)
    {
    case EQ:
      return flag_zero;
    case NE:
      return !flag_zero;
    case LT:
      return flag_borr;
    case GT:
      return !flag_borr && !flag_zero;
    case LE:
      return flag_borr || flag_zero;
    case GE:
      return !flag_borr;
    }
  return false;
}
