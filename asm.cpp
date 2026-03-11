//Moonis Laskar 2401CS29
/*
    Declaration of ownership:
    This code is my orignal work. 
    I have not copied it from any other student

*/
#include <bits/stdc++.h>
using namespace std;

class Instruction {
public:
    string mnemonic;
    int opcode;
    // Expected Operand Types mapping:
    // 0 = NONE      (Instruction takes no operands)
    // 1 = VALUE     (Instruction takes a direct value)
    // 2 = OFFSET    (Instruction takes a memory offset)
    // 3 = DIRECTIVE (Pseudo-instructions like data, SET)
    int expectedOperand;
};

class ParsedLine {
public:
    int lineNumber;           
    string label;        
    string mnemonic;     
    string operandRaw;   
    int address;              
};

class AssemblerEnvironment {
public:
    unordered_map<string, int> symbolTable;
    unordered_map<string, Instruction> instructionTable;
    vector<ParsedLine> parsedProgram;
    vector<uint32_t> machineCode;

    AssemblerEnvironment() {
        // Initialize the instruction table
        // Expected operand mapping: 0=NONE, 1=VALUE, 2=OFFSET, 3=DIRECTIVE
        instructionTable["data"] =   {"data",   -1, 3}; 
        instructionTable["SET"] =    {"SET",    -2, 3}; 
        
        instructionTable["ldc"] =    {"ldc",    0,  1};     
        instructionTable["adc"] =    {"adc",    1,  1};     
        instructionTable["ldl"] =    {"ldl",    2,  2};    
        instructionTable["stl"] =    {"stl",    3,  2};    
        instructionTable["ldnl"] =   {"ldnl",   4,  2};    
        instructionTable["stnl"] =   {"stnl",   5,  2};    
        
        instructionTable["add"] =    {"add",    6,  0};      
        instructionTable["sub"] =    {"sub",    7,  0};      
        instructionTable["shl"] =    {"shl",    8,  0};      
        instructionTable["shr"] =    {"shr",    9,  0};      
        
        instructionTable["adj"] =    {"adj",    10, 1};     
        instructionTable["a2sp"] =   {"a2sp",   11, 0};      
        instructionTable["sp2a"] =   {"sp2a",   12, 0};      
        
        instructionTable["call"] =   {"call",   13, 2};    
        instructionTable["return"] = {"return", 14, 0};      
        
        instructionTable["brz"] =    {"brz",    15, 2};    
        instructionTable["brlz"] =   {"brlz",   16, 2};    
        instructionTable["br"] =     {"br",     17, 2};    
        instructionTable["HALT"] =   {"HALT",   18, 0};      
    }

    bool parseFile(string filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Error: Could not open file " << filename << "\n";
            return false;
        }

        string line;
        int lineNumber = 0;

        // Read the file line by line 
        while (getline(file, line)) {
            lineNumber++;
            
            // Strip comments 
            size_t commentPos = line.find(';');
            if (commentPos != string::npos) {
                line = line.substr(0, commentPos);
            }

            // Trim leading/trailing whitespace 
            line.erase(0, line.find_first_not_of(" \t\r\n"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);

            if (line.empty()) continue;

            ParsedLine pl;
            pl.lineNumber = lineNumber;
            pl.address = -1;

            // Check for label definition 
            size_t colonPos = line.find(':');
            if (colonPos != string::npos) {
                pl.label = line.substr(0, colonPos);
                pl.label.erase(pl.label.find_last_not_of(" \t") + 1); 
                line = line.substr(colonPos + 1); 
                line.erase(0, line.find_first_not_of(" \t")); 
            }

            if (line.empty()) {
                parsedProgram.push_back(pl);
                continue;
            }

            // Extract mnemonic and operand 
            stringstream ss(line);
            ss >> pl.mnemonic;
            
            string rest;
            if (getline(ss >> ws, rest)) {
                rest.erase(rest.find_last_not_of(" \t\r\n") + 1);
                pl.operandRaw = rest;
            }

            parsedProgram.push_back(pl);
        }
        
        file.close();
        return true;
    }
    
    bool passOne() {
        int addressCounter = 0; 

        for (auto& pl : parsedProgram) {
            if (!pl.label.empty()) {
                // Diagnose duplicate labels 
                if (symbolTable.find(pl.label) != symbolTable.end()) {
                    cout << "Error (Line " << pl.lineNumber << "): Duplicate label definition '" << pl.label << "'\n";
                    return false; 
                }

                if (pl.mnemonic == "SET") {
                    try {
                        int setValue = stoi(pl.operandRaw, nullptr, 0); 
                        symbolTable[pl.label] = setValue;
                    } catch (...) {
                        cout << "Error (Line " << pl.lineNumber << "): Invalid operand for SET directive.\n";
                        return false;
                    }
                    continue;
                } else {
                    symbolTable[pl.label] = addressCounter;
                }
            }

            pl.address = addressCounter;

            if (!pl.mnemonic.empty() && pl.mnemonic != "SET") {
                addressCounter++; 
            }
        }
        return true;
    }

    bool passTwo() {
        for (const auto& pl : parsedProgram) {
            if (pl.mnemonic.empty() || pl.mnemonic == "SET") {
                continue; 
            }

            if (instructionTable.find(pl.mnemonic) == instructionTable.end()) {
                cout << "Error (Line " << pl.lineNumber << "): Unknown instruction '" << pl.mnemonic << "'\n";
                return false;
            }

            Instruction inst = instructionTable[pl.mnemonic];
            int32_t operandValue = 0;

            // 0 means NONE (no operand expected)
            if (inst.expectedOperand != 0) {
                if (pl.operandRaw.empty()) {
                    cout << "Error (Line " << pl.lineNumber << "): Missing operand for '" << pl.mnemonic << "'\n";
                    return false; 
                }

                if (symbolTable.find(pl.operandRaw) != symbolTable.end()) {
                    operandValue = symbolTable[pl.operandRaw];

                    if (inst.mnemonic == "br" || inst.mnemonic == "brz" || 
                        inst.mnemonic == "brlz" || inst.mnemonic == "call") {
                        operandValue = operandValue - (pl.address + 1);
                    }
                } 
                else {
                    try {
                        operandValue = stoi(pl.operandRaw, nullptr, 0); 
                    } catch (...) {
                        cout << "Error (Line " << pl.lineNumber << "): No such label or invalid number '" << pl.operandRaw << "'\n";
                        return false; 
                    }
                }
            } else if (!pl.operandRaw.empty()) {
                cout << "Error (Line " << pl.lineNumber << "): Unexpected operand for '" << pl.mnemonic << "'\n";
                return false; 
            }

            uint32_t finalMachineCode = 0;

            if (inst.mnemonic == "data") {
                finalMachineCode = static_cast<uint32_t>(operandValue);
            } else {
                finalMachineCode = ((operandValue & 0xFFFFFF) << 8) | (inst.opcode & 0xFF);
            }

            machineCode.push_back(finalMachineCode);
        }
        return true;
    }
    
    bool generateOutputFiles(string baseFilename) {
        string binFilename = baseFilename + ".bin";
        ofstream binFile(binFilename, ios::binary);
        
        if (!binFile.is_open()) {
            cout << "Error: Could not create binary output file '" << binFilename << "'\n";
            return false;
        }

        // writing out 4 bits
        for (uint32_t code : machineCode) {
            binFile.put(code & 0xFF);
            binFile.put((code >> 8) & 0xFF);
            binFile.put((code >> 16) & 0xFF);
            binFile.put((code >> 24) & 0xFF);
        }
        binFile.close();
        cout << "Successfully generated binary object file: " << binFilename << "\n";

        string lstFilename = baseFilename + ".lst";
        ofstream lstFile(lstFilename);
        
        if (!lstFile.is_open()) {
            cout << "Error: Could not create listing file '" << lstFilename << "'\n";
            return false;
        }

        int pc = 0; 
        for (const auto& pl : parsedProgram) {
            if (!pl.label.empty()) {
                lstFile << hex << uppercase << setw(8) << setfill('0') << pl.address 
                        << "         " << pl.label << ":" << endl;
            }

            if (pl.mnemonic.empty() || pl.mnemonic == "SET") {
                continue;
            }

            lstFile << hex << uppercase << setw(8) << setfill('0') << pl.address << " "
                    << setw(8) << setfill('0') << machineCode[pc] << " "
                    << pl.mnemonic;

            if (!pl.operandRaw.empty()) {
                lstFile << " " << pl.operandRaw;
            }
            
            lstFile << endl;
            pc++; 
        }

        lstFile.close();
        cout << "Successfully generated listing file: " << lstFilename << "\n";
        
        return true;
    }
};
int main() {
    string inputFile;
    
    // 1. Prompt the user BEFORE we redirect output
    cout << "Enter source file (.asm): ";
    cin >> inputFile;
    
    string baseName = inputFile;
    size_t dotPos = baseName.find_last_of('.');
    if (dotPos != string::npos) {
        baseName = baseName.substr(0, dotPos);
    }

    // 2. Open the log file 
    string logFilename = baseName + ".log";
    ofstream logFile(logFilename);
    
    // 3. Save the original terminal output buffer, then redirect cout to the log file
    streambuf* originalCoutBuffer = cout.rdbuf(); 
    cout.rdbuf(logFile.rdbuf()); 

    AssemblerEnvironment assembler;

    // Everything printed from here down goes into the .log file automatically
    cout << "--- Assembling " << inputFile << " ---\n";
    
    bool success = true;
    if (!assembler.parseFile(inputFile)) success = false;
    else if (!assembler.passOne()) success = false;
    else if (!assembler.passTwo()) success = false;
    else if (!assembler.generateOutputFiles(baseName)) success = false;

    if (success) {
        cout << "Assembly completed successfully.\n";
    }

    // 4. Restore the original terminal output so we can tell the user we finished
    cout.rdbuf(originalCoutBuffer);
    logFile.close();
    
    cout << "Done! Check " << logFilename << " for your generated log.\n";
    
    return success ? 0 : 1;
}