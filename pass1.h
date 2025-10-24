#ifndef PASS1_H
#define PASS1_H

#include "types.h"
#include "optab.h"
#include <string>
#include <map>
#include <vector>
#include <fstream>

class Pass1 {
private:
    OpTab optab;
    std::map<std::string, Symbol> symbolTable;
    std::map<std::string, ProgramBlock> blockTable;
    std::vector<Literal> literalTable;
    std::vector<SourceLine> sourceLines;
    std::vector<AssemblyError> errors;
    
    std::string programName;
    int startAddress;
    int programLength;
    std::string currentBlock;
    std::map<std::string, int> blockCounters;
    int blockNumber;
    
    bool errorFlag;
    bool hasStart;
    bool hasEnd;
    
    void parseLine(const std::string& line, SourceLine& srcLine);
    void processDirective(SourceLine& srcLine);
    void processInstruction(SourceLine& srcLine);
    void addLiteral(const std::string& literal, int lineNumber);
    void assignLiteralAddresses();
    void calculateBlockAddresses();
    int getInstructionLength(const SourceLine& srcLine);
    void addError(int lineNumber, const std::string& line, const std::string& type, const std::string& message);
    bool validateOperand(const SourceLine& srcLine);
    int evaluateExpression(const std::string& expr, int lineNumber, const std::string& originalLine);
    
public:
    Pass1();
    bool processFile(const std::string& inputFile);
    void writeIntermediateFile(const std::string& outputFile);
    void writeSymbolTable(const std::string& outputFile);
    void writeLiteralTable(const std::string& outputFile);
    void writeBlockTable(const std::string& outputFile);
    void writeErrorReport(const std::string& outputFile);
    bool hasErrors() { return errorFlag; }
    std::vector<AssemblyError> getErrors() { return errors; }
};

#endif