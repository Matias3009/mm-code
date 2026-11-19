#include <fstream>
#include <string>

namespace cl
{
  template<typename T> T
  struct memory_bind
  {
    long address;
    T* real_addr;    
  };
  
  class mmcode
  {
  public:
    mmcode();
  
  };
  
}
