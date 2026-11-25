#include <iostream>
#include "mmcode.hpp"

int main(int argc, char* argv[])
{
  if (argc != 2)
    {
      std::cout << "Not sufficient arguments:\n";
      std::cout << "mmcode_test <file_name>\n";
      return 0;
    }
  mmcode<int, 256> coded;

  coded.memory[101] = 255;
  
  std::cout << "Reading " << argv[1] << std::endl;
  //coded.memory = {1,100,5,3,6,100,1,22,100,20,23,1,3,3};

  coded.initialize(argv[1]);

  /*for (int i = 0; i < 14; i++)
    {
      std::cout << coded.memory[i] << '\n';
      }*/
  
  std::cout << "Compiled" << std::endl;
  coded.run_code();

  std::cout << coded.memory[200] << '\n';
}
