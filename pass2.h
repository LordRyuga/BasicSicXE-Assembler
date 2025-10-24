#ifndef PASS2_H
#define PASS2_H

#include "types.h"
#include "optab.h"
#include <string>
#include <map>
#include <vector>
#include <fstream>

class Pass2 {
private:
    OpTab optab;
    std::map<std::string, Symbol> symbolTable;
    std::map<std::string, Literal> literalTable;
    std::map<std::string, ProgramBlock> blockTable;
    std::vector<SourceLine> sourceLines;
    std::vector<ObjectCode> objectCodes;
    std::vector<AssemblyError> errors;
    
    std::string programName;
    int startAddress;
    int programLength;
    int baseRegister;
    bool baseSet;
    
    bool errorFlag;
    
    void loadIntermediateFile(const std::string& inputFile);
    void loadSymbolTable(const std::string& inputFile);
    void loadLiteralTable(const std::string& inputFile);
    void loadBlockTable(const std::string& inputFile);
    
    std::string generateObjectCode(const SourceLine& srcLine);
    std::string processFormat1(const std::string& opcode);
    std::string processFormat2(const std::string& opcode, const std::string& operand, int lineNumber);
    std::string processFormat3(const SourceLine& srcLine);
    std::string processFormat4(const SourceLine& srcLine);
    std::string processDirective(const SourceLine& srcLine);
    
    int getRegisterNumber(const std::string& reg);
    bool isImmediate(const std::string& operand);
    bool isIndirect(const std::string& operand);
    bool isIndexed(const std::string& operand);
    std::string getBaseOperand(const std::string& operand);
    
    void writeObjectFile(const std::string& outputFile);
    void writeListingFile(const std::string& outputFile);
    void addError(int lineNumber, const std::string& line, const std::string& type, const std::string& message);
    
    public:
    void writeErrorReport(const std::string& outputFile);
    Pass2();
    bool processFiles(const std::string& intermediateFile,
                     const std::string& symbolFile,
                     const std::string& literalFile,
                     const std::string& blockFile);
    void generateOutput(const std::string& objectFile, const std::string& listingFile);
    bool hasErrors() { return errorFlag; }
    std::vector<AssemblyError> getErrors() { return errors; }
};

#endif