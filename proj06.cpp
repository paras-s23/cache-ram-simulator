#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip> // for formatting
#include <cstdint> // for fixed width integer types

using namespace std;

// the cache line structure and it's attributes
struct CacheLine
{
  bool v = false;
  bool m = false;
  uint16_t tag = 0;
  vector<uint8_t> block = vector<uint8_t>(8,0);
};

// current state of the system
struct State
{
  vector<uint16_t> registers;
  vector<uint8_t> ram;
  vector<CacheLine> cache;

  // constructor
  State()
   {
        registers.assign(16, 0);
        ram.assign(65536, 0);
        cache.resize(8); 
    }
};

// function for loading the ram file 
void LoadMemory(const string &filename, State& cur)
{
  ifstream file(filename);
  if (!file.is_open())
  {
    cerr << "RAM file could not be opened" << endl;
    return;
  }

  uint16_t loc; // location
  while( file >> hex >> loc ) 
  {
    for (int i = 0; i < 16; ++i)
    {
      uint16_t byteVal;
      file >> hex >> byteVal;
      cur.ram[loc + i] = static_cast<uint8_t>(byteVal);
    }
  }
  file.close();
  return;
}

// function for printing the registers in the output
void printRegisters(const State& sys)
{
  for (int i = 0; i < 4; ++i) {
        cout << "R" << hex << i << ": " << setfill('0') 
        << setw(4) << sys.registers[i] << "\t"
        << "R" << hex << (i + 4) << ": " << setfill('0')
         << setw(4) << sys.registers[i + 4] << "\t"
        << "R" << hex << (i + 8) << ": " << setfill('0') 
        << setw(4) << sys.registers[i + 8] << "\t"
        << "R" << hex << (i + 12) << ": " << setfill('0')
         << setw(4) << sys.registers[i + 12] << endl;
    }
    cout << endl;
}

/// function for printing the cache in the output
void printCache(const State& sys)
{
  cout << "     V M Tag  0  1  2  3  4  5  6  7" << endl;
  cout << "------------------------------------" << endl;
  for (int i = 0; i < 8; ++i) {
        const CacheLine& c = sys.cache[i];
        cout << "[" << dec << i << "]: " 
             << c.v << " " << c.m << " " 
             << hex << setfill('0') << setw(3) 
             << c.tag << " ";
        for (int j = 0; j < 8; ++j) {
            cout << setw(2) << static_cast<int>(c.block[j]) 
            << (j == 7 ? "" : " ");
        }
        cout << endl;
    }
  cout << endl;
}

/// function for printing RAM information in the otuput 
void printRAM(const State& sys)
{
  for (int i = 0; i < 128; i += 16) {
        cout << hex << setfill('0') << setw(4) << i << ": ";
        for (int j = 0; j < 16; ++j) {
            cout << setw(2) << static_cast<int>(sys.ram[i + j]) 
            << (j == 15 ? "" : " ");
        }
        cout << endl;
    }
}

// function for processing a single instruction
void InstructionProcessing(const string& op, uint16_t reg, uint16_t addrs, State& sys, bool debugF)
{
  uint16_t offset = addrs & 0x0007; // offset in memory block
  uint16_t index = (addrs >> 3) & 0x0007; // the index for cache line
  uint16_t tag = (addrs >> 6) & 0x03FF; // the tag to identify the block

  bool hit = true;
  CacheLine& line = sys.cache[index];

  // cache hit 
  if (!(line.v && line.tag == tag))
  {
    hit = false;

    // if valid and modified
    if (line.v && line.m)
    {
      uint16_t oldBaseAddrs = (line.tag << 6) | (index << 3);
      for (int i = 0; i<8; ++i)
      {
        sys.ram[oldBaseAddrs + i] = line.block[i]; // write back the bytes
      }
    }

    uint16_t newBaseAddrs = addrs & 0xFFF8;
    for (int i = 0; i < 8; ++i)
    {
      line.block[i] = sys.ram[newBaseAddrs + i]; // get bytes from RAM to cache
    }

    line.tag = tag; // set the cache line tag
    line.v = true; // set valid to true
    line.m = false; // set modified to false
  }

  uint16_t dataVal = 0;

  // if it is a load instruction
  if (op == "LDR")
  {
    uint8_t msb = line.block[offset];
    uint8_t lsb = line.block[offset + 1];

    dataVal = (msb << 8) | lsb; 
    sys.registers[reg] = dataVal; // store in the targeted register
  }
  // if it is a store instruction
  else if (op == "STR")
  {
    dataVal = sys.registers[reg];
    
    uint8_t msb = (dataVal >> 8) & 0xFF;
    uint8_t lsb = dataVal & 0xFF;

    line.block[offset] = msb; // store msb inside cache block
    line.block[offset + 1] = lsb; // store lsb inside cache block
    line.m = true;
  }

  // print the details out
  cout << op << " " << hex << reg << " "
  << setfill('0') << setw(4) << addrs << " " << setw(3) << tag << " "
  << index << " " << offset << " " << (hit ? 'H' : 'M') << " "
  << setw(4) << dataVal << dec << endl;

  //if debug mode is on, print the contents of the cache
  if (debugF)
  {
    printCache(sys);
  }
}

int main( int argc, char* argv[])
{
  string iFile = "";
  string rFile = "";
  bool debugF = false;

  // check the entered arguments
  for (int i= 1; i < argc; ++i)
  {
    string arg = argv[i];
    if (arg == "-input" && i + 1 < argc)
    {
      iFile = argv[++i];
    }
    else if (arg == "-ram" && i + 1 < argc)
    {
      rFile = argv[++i];
    }
    else if (arg == "-debug")
    {
      debugF = true;
    }
  }

  // if the input file is empty, throw an error
  if (iFile.empty())
  {
    cerr << "Input file is empty." << endl;
    return 1;
  }

  State sys;
  // if the ram file is not empty, load it 
  if (!rFile.empty())
  {
    LoadMemory(rFile, sys);
  }

  // if debug flag is true
  if (debugF)
  {
    printRegisters(sys);
    printCache(sys);
    printRAM(sys);
    cout << endl;
  }

  ifstream instructions(iFile); // input file with instructions

  // check if input file can be opened
  if (!instructions.is_open()) 
  {
        cerr << "Input file could not be opened " << endl;
        return 1;
  }

  string op;
  uint16_t reg;
  uint16_t address;


  // process instructions
  while (instructions >> op >> hex >> reg >> hex >> address) 
  {
        InstructionProcessing(op, reg, address, sys, debugF);
  }
    
  instructions.close();

  // print the outputs
  printRegisters(sys);
  printCache(sys);
  printRAM(sys);

  return 0;
}