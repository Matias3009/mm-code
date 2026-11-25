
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

  return compile(code_file);
}

template <typename T, std::size_t N>
bool mmcode<T,N>::register_fun(const std::string& name, native_fn fn)
{
  if (fun_names.contains(name))
    return false;
  fun_names[name] = funs_.size();
  funs_.push_back(std::move(fn));
  return true;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::compile(std::istream& stream)
{
  for (std::size_t i = 0; i < MMCODE_ARGS; i++)
    var_names["arg"+std::to_string(i)] = std::to_string(args_base + i);

  std::string line;
  int line_count = 0;
  bool is_ok = true;
  
  while (std::getline(stream, line))
    {
      line_count++;
      
      is_ok &= convert_line(line, line_count);
    }

  is_ok &= handle_tags();

  var_names.clear();
  tag_names.clear();
  blind_tags.clear();
  
  is_loaded = true;
  
  return is_ok;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::convert_line(std::string line, int line_c)
{
  if (auto p = line.find(MMCODE_COMMENT_CHAR); p != std::string::npos)
    line.erase(p);
  
  trim(line);
  
  if (line.empty())
    return true;

  std::vector<std::string> vec;
  vec.reserve(3);
  
  separator(line, vec);

  if (vec.empty())
    return true;

  if (vec[0] == "res")
    return res_name(vec, line_c);
  
  return var_bind(vec, line_c) && to_memory(vec, line_c);
}

template <typename T, std::size_t N>
void mmcode<T,N>::trim(std::string& str)
{
  size_t end = str.find_last_not_of(CHAR_SPACE);
  if (end == std::string::npos)
    {
      str.clear();
      return;
    }

  str.erase(end+1);

  str.erase(0, str.find_first_not_of(CHAR_SPACE));
  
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
bool mmcode<T,N>::res_name(const std::vector<std::string>& vec, int line)
{
  if (vec.size()!=3)
    return error_print("res need 2 arguments: res name address!", line);
  if (vec[1][0] == '$' || vec[1][0] == '*')
    return error_print("Do not use symbols ($ or *) in name definitions", line);
  if (is_number(vec[1]))
    return error_print("Name cannot be a number!", line);
  if (!is_number(vec[2]) || vec[2][0]=='-')
    return error_print("Not a valid address: "+vec[2], line);
  if (var_names.contains(vec[1]))
    return error_print("Name already defined: "+vec[1], line);

  var_names[vec[1]] = vec[2];
  return true;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::var_bind(std::vector<std::string>& vec, int line)
{

  for (std::size_t i = 1; i < vec.size(); i++)
    {
      std::string& s = vec[i];
      const std::size_t p = (!s.empty() && (s[0] == '$' || s[0] == '*'))
	? 1 : 0;
      if (s.size() < p +2 || s[p] != '[' || s.back() != ']')
	continue;

      const std::string name = s.substr(p+1, s.size() -p -2);
      auto it = var_names.find(name);
      if (it == var_names.end())
	{
	  return error_print("Name not defined: "+name, line);
	}
      s = s.substr(0, p) + it->second;
    }
  
  return true;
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

  if (args_base > N - MMCODE_ARGS)
    is_ok = error_print("args_base leaves no space for the arguments cells!", -1);
  else if (!funs_.empty() && args_base < end_)
    error_print("WARNING: the program overlaps the arg area!", -1);

  for (const auto& [name, addr] : var_names)
    {
      std::size_t a = 0;
      std::from_chars(addr.data(), addr.data()+addr.size(), a);
      if (a < end_)
	error_print("WARNING: the var "+name+" points inside the program code", -1);
    }
  
  return is_ok;
}

template <typename T, std::size_t N>
bool mmcode<T,N>::mem_w(T value, int line)
{
  if (now_ >= N-2)
    return error_print("Program doesnt fit in memory!", line);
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
    return error_print("Dont use * in the source", line);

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
	return error_print(com+" it need 2 args!", line);
      return mem_wbinaries(it->second, vec[1], vec[2], line);
    }

  if (vec.size() != 2)
    return error_print(com+" it need 1 arg!", line);

  if (com == "tag")
    {
      if (tag_names.contains(vec[1]))
	return error_print("tag redefined: "+vec[1], line);
      tag_names[vec[1]] = now_;
      return true;
    }
  

  if (com == "jmp")
    return mem_w(GOTO_TAG, line) && mem_wdest(vec[1], line);
  
  if (auto it = jumps.find(com); it != jumps.end())
    return mem_w(JUMP_CMP, line) && mem_w(it->second, line) && mem_wdest(vec[1], line);

  if (com == "cll")
    {
      auto it = fun_names.find(vec[1]);
      if (it == fun_names.end())
	return error_print("Unknown function: "+vec[1]
			   +" register it before initialize()", line);
      return mem_w(CALL_FUN, line)
	&& mem_w(static_cast<T>(it->second), line);
    }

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
    return error_print("Number not valid: " + std::string(s), line);
  return true;
}

#define MM_CASE(OPC, MODE, DST, SRC, ...) \
  case static_cast<int>(OPC)*4 + (MODE):  \
  {					  \
    T& dst = DST;			  \
    const T src = SRC;			  \
    __VA_ARGS__;			  \
    pc+=3;				  \
    break;				  \
  }

#define MM_OP(OPC, ...)							\
  MM_CASE(OPC,0,memory[memory[pc+1]], memory[memory[pc+2]], __VA_ARGS__)		\
  MM_CASE(OPC,MODE_R,at(memory[pc+1]), memory[pc+2], __VA_ARGS__)	\
  MM_CASE(OPC,MODE_L,at(at(memory[pc+1])), at(memory[pc+2]), __VA_ARGS__) \
  MM_CASE(OPC,MODE_L|MODE_R,at(at(memory[pc+1])), memory[pc+2], __VA_ARGS__)

template<typename T, std::size_t N>
bool mmcode<T,N>::run_code()
{
  std::size_t pc = 0;
  flag_zero = false;
  flag_borr = false;
  halted_ = false;
  try
    {
      while (pc < end_)
	{
	  switch (memory[pc])
	    {
	        MM_OP(op::MOV, dst=src)
		MM_OP(op::ADD, dst+=src)
		MM_OP(op::SUB, dst-=src)
		MM_OP(op::MUL, dst*=src)
		MM_OP(op::DIV, if(src==0) throw std::runtime_error("zero_division!"); dst/=src)
		MM_OP(op::SHL, dst<<=src)
		MM_OP(op::SHR, dst>>=src)
		MM_OP(op::AND, dst&=src)
		MM_OP(op::AOR, dst|=src)
	        MM_OP(op::CMP, flag_zero = (dst==src); flag_borr = (dst<src))

	    case GOTO_TAG:
		  pc = static_cast<std::size_t>(memory[pc+1]);
		break;
	  
	    case JUMP_CMP:
	      pc = cmp_res(static_cast<cond>(memory[pc+1]))
		? static_cast<std::size_t>(memory[pc+2])
		: pc +3;
	      break;

	    case CALL_FUN:
	      {
		const auto idx = static_cast<std::size_t>(memory[pc+1]);
		if (idx >= funs_.size())
		  throw std::runtime_error("Invalid function index!: "+std::to_string(idx));

		pc += 2;
		funs_[idx](*this);
		if (halted_)
		  return true;
		break;
	      }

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

#undef MM_OP
#undef MM_CASE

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

template <typename T, std::size_t N>
T& mmcode<T,N>::arg(std::size_t i)
{
  return at(args_base + i);
}

template <typename T, std::size_t N>
void mmcode<T,N>::halt()
{
  halted_ = true;
}
