//Moonis Laskar 2401CS29
/*
    Declaration of ownership:
    This code is my orignal work. 
    I have not copied it from any other student

*/
#include <bits/stdc++.h>
using namespace std;

class Emulator {
private:
    // The four 32-bit registers of the SIMPLEX machine 
    int32_t A = 0;
    int32_t B = 0;
    int32_t PC = 0;
    int32_t SP = 0;
    
    // Memory array: SIMPLEX instructions are 32 bits, so memory is an array of 32-bit ints
    vector<int32_t> memory;
    bool isHalted = false;

public:
    // Initialize memory with a suitably large size (e.g., 100,000 words) to handle code and stack space
    Emulator(size_t memSize = 100000) {
        memory.resize(memSize, 0);
    }

    // Load the binary object file produced by your assembler 
    bool loadBinary(string filename) {
        ifstream file(filename, ios::binary); 
        if (!file.is_open()) {
            cout << "Error: Could not open binary file '" << filename << "'\n";
            return false;
        }

        int idx = 0;
        
        // 4 bytes at a time
        while (file.good() && idx < (int)memory.size()) {
            int b1 = file.get();
            if (b1 == EOF) break; // End of file reached
            
            int b2 = file.get();
            int b3 = file.get();
            int b4 = file.get();
            
            // Reconstruct the 32-bit integer (Little Endian format used by the assembler)
            uint32_t instruction = (b1 & 0xFF) | ((b2 & 0xFF) << 8) | ((b3 & 0xFF) << 16) | ((b4 & 0xFF) << 24);
            memory[idx] = static_cast<int32_t>(instruction);
            idx++;
        }
        
        file.close();
        
        cout << "Loaded " << idx << " instructions into memory.\n";
        return true;
    }

    // Produce a memory dump 
    void dumpMemory(int limit = 50) {
        cout << "\n--- Emulator Memory Dump (First " << limit << " words) ---\n";
        for(int i = 0; i < limit; i++) {
            cout << hex << uppercase << setw(8) << setfill('0') << i << ": " 
                 << setw(8) << setfill('0') << memory[i] << "\n";
        }
        cout << dec << "\nFinal Registers -> A: " << A << " | B: " << B 
             << " | PC: " << PC << " | SP: " << SP << "\n";
    }

    // The main execution loop 
    void execute() {
        // We use an execution count limit to detect infinite loops / errant programs 
        int executionCount = 0; 
        
        cout << "Starting execution...\n";

        while (!isHalted && executionCount < 1000000) {
            // Detect errant programs: PC out of bounds 
            if (PC < 0 || PC >= (int32_t)memory.size()) {
                cout << "Fatal Error: PC out of bounds (" << PC << "). Halting.\n";
                break;
            }

            // Fetch instruction
            int32_t instruction = memory[PC];
            
            // The instruction semantics implicitly perform PC increment BEFORE the actions 
            PC++; 

            // Decode: Opcode is bottom 8 bits, Operand is upper 24 bits 
            int opcode = instruction & 0xFF; 
            int32_t operand = instruction >> 8; 
            
            // C++ right-shift on signed integers is usually arithmetic (preserves sign),
            // but to be absolutely safe across all compilers, manually sign-extend the 24-bit operand 
            if (operand & 0x00800000) { // If the 24th bit (sign bit) is 1
                operand |= 0xFF000000;  // Pad the top 8 bits with 1s
            }

            // Helper lambda to catch errant memory accesses 
            auto checkMem = [&](int addr) {
                if (addr < 0 || addr >= (int32_t)memory.size()) {
                    cout << "Segmentation fault: Invalid memory access at " << addr << ". Halting. \n";
                    isHalted = true;
                    return false;
                }
                return true;
            };

            // Execute based on Formal Specification 
            switch (opcode) {
                case 0:  /* ldc */  B = A; A = operand; break;
                case 1:  /* adc */  A = A + operand; break;
                case 2:  /* ldl */  if (checkMem(SP + operand)) { B = A; A = memory[SP + operand]; } break;
                case 3:  /* stl */  if (checkMem(SP + operand)) { memory[SP + operand] = A; A = B; } break;
                case 4:  /* ldnl */ if (checkMem(A + operand))  { A = memory[A + operand]; } break;
                case 5:  /* stnl */ if (checkMem(A + operand))  { memory[A + operand] = B; } break;
                case 6:  /* add */  A = B + A; break;
                case 7:  /* sub */  A = B - A; break;
                case 8:  /* shl */  A = B << A; break;
                case 9:  /* shr */  A = B >> A; break;
                case 10: /* adj */  SP = SP + operand; break;
                case 11: /* a2sp */ SP = A; A = B; break;
                case 12: /* sp2a */ B = A; A = SP; break;
                case 13: /* call */ B = A; A = PC; PC = PC + operand; break;
                case 14: /* return*/PC = A; A = B; break;
                case 15: /* brz */  if (A == 0) PC = PC + operand; break;
                case 16: /* brlz */ if (A < 0) PC = PC + operand; break;
                case 17: /* br */   PC = PC + operand; break;
                case 18: /* HALT */ isHalted = true; break; // Stop the emulator 
                default: 
                    cout << "Error: Unknown instruction opcode " << opcode << " at address " << PC - 1 << " \n";
                    isHalted = true;
            }
            executionCount++;
        }

        if (!isHalted) {
            cout << "Warning: Emulation terminated early (instruction limit reached). Possible infinite loop.\n";
        } else {
            cout << "Emulation halted cleanly.\n";
        }
    }
};

// Main function uses cin instead of argv
int main() {
    string binaryFile;
    
    cout << "Enter object file (.bin): ";
    cin >> binaryFile;
    
    string baseName = binaryFile;
    size_t dotPos = baseName.find_last_of('.');
    if (dotPos != string::npos) {
        baseName = baseName.substr(0, dotPos);
    }

    // Open the emulator log file
    string logFilename = baseName + "_emu.log";
    ofstream logFile(logFilename);
    
    // Redirect cout to the log file
    streambuf* originalCoutBuffer = cout.rdbuf();
    cout.rdbuf(logFile.rdbuf());

    Emulator emu;

    if (emu.loadBinary(binaryFile)) {
        emu.execute();
        emu.dumpMemory(20); 
    }

    // Restore cout to the terminal
    cout.rdbuf(originalCoutBuffer);
    logFile.close();
    
    cout << "Done! Check " << logFilename << " for your generated log.\n";

    return 0;
}