#ifndef TYPES_H
#define TYPES_H

#include <string>
#include <vector>
#include <map>

struct Symbol {
    std::string name;
    int address;
    bool relative;
    std::string block;
};

struct Literal {
    std::string name;
    std::string value;
    int address;
    int length;
    std::string block;
};

struct ProgramBlock {
    std::string name;
    int startAddress;
    int length;
    int number;
};

struct SourceLine {
    int lineNumber;
    std::string label;
    std::string opcode;
    std::string operand;
    std::string comment;
    std::string block;
    int address;
    bool isComment;
    std::string originalLine;
};

struct ObjectCode {
    int address;
    std::string code;
    std::string block;
};

struct AssemblyError {
    int lineNumber;
    std::string line;
    std::string errorType;
    std::string message;
};

#endif