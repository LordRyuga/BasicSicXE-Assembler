#include "pass1.h"
#include "utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>

Pass1::Pass1() : startAddress(0), programLength(0), blockNumber(0), 
                 currentBlock("DEFAULT"), errorFlag(false), hasStart(false), hasEnd(false) {
    // Initialize default block
    ProgramBlock defaultBlock;
    defaultBlock.name = "DEFAULT";
    defaultBlock.startAddress = 0;
    defaultBlock.length = 0;
    defaultBlock.number = 0;
    blockTable[currentBlock] = defaultBlock;
    blockCounters[currentBlock] = 0;
}

void Pass1::addError(int lineNumber, const std::string& line, const std::string& type, const std::string& message) {
    AssemblyError error;
    error.lineNumber = lineNumber;
    error.line = line;
    error.errorType = type;
    error.message = message;
    errors.push_back(error);
    errorFlag = true;
}

void Pass1::parseLine(const std::string& line, SourceLine& srcLine) {
    srcLine.originalLine = line;
    srcLine.isComment = Utils::isComment(line);
    
    if (srcLine.isComment) {
        srcLine.comment = line;
        return;
    }
    
    // Parse format: [LABEL] OPCODE [OPERAND] [COMMENT]
    std::string remaining = line;
    
    // Check for comment at end
    size_t commentPos = remaining.find('.');
    if (commentPos != std::string::npos && commentPos > 0) {
        srcLine.comment = remaining.substr(commentPos);
        remaining = remaining.substr(0, commentPos);
    }
    
    std::istringstream iss(remaining);
    std::string first, second, third;
    iss >> first >> second >> third;
    
    if (first.empty()) return;
    
    // Check if first token is an opcode or directive
    std::string upperFirst = Utils::toUpper(first);
    
    // Check for extended format
    std::string checkOpcode = upperFirst;
    if (!checkOpcode.empty() && checkOpcode[0] == '+') {
        checkOpcode = checkOpcode.substr(1);
    }
    
    if (optab.isOpcode(checkOpcode) || 
        upperFirst == "WORD" || upperFirst == "BYTE" || upperFirst == "RESW" || 
        upperFirst == "RESB" || upperFirst == "START" || upperFirst == "END" ||
        upperFirst == "BASE" || upperFirst == "NOBASE" || upperFirst == "LTORG" ||
        upperFirst == "EQU" || upperFirst == "ORG" || upperFirst == "USE") {
        // No label
        srcLine.opcode = upperFirst;
        srcLine.operand = Utils::trim(second + " " + third);
    } else {
        // Has label
        srcLine.label = first;
        srcLine.opcode = Utils::toUpper(second);
        srcLine.operand = third;
        
        // Get rest of operand
        std::string rest;
        std::getline(iss, rest);
        srcLine.operand = Utils::trim(srcLine.operand + rest);
        
        // Validate label
        if (!Utils::isValidLabel(srcLine.label)) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_LABEL", 
                    "Invalid label '" + srcLine.label + "': Must start with letter, max 8 alphanumeric characters");
        }
    }
    
    srcLine.block = currentBlock;
}

bool Pass1::validateOperand(const SourceLine& srcLine) {
    if (srcLine.operand.empty()) {
        // Some instructions require operands
        std::string baseOpcode = srcLine.opcode;
        if (!baseOpcode.empty() && baseOpcode[0] == '+') {
            baseOpcode = baseOpcode.substr(1);
        }
        
        if (optab.isOpcode(baseOpcode)) {
            int format = optab.getFormat(baseOpcode);
            if (format == 2 || format == 3) {
                // RSUB is exception - doesn't need operand
                if (baseOpcode != "RSUB") {
                    addError(srcLine.lineNumber, srcLine.originalLine, "MISSING_OPERAND",
                            "Instruction '" + srcLine.opcode + "' requires an operand");
                    return false;
                }
            }
        }
    }
    
    // Validate literal format
    if (!srcLine.operand.empty() && srcLine.operand[0] == '=') {
        if (!Utils::isValidLiteral(srcLine.operand)) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_LITERAL",
                    "Invalid literal format '" + srcLine.operand + "'");
            return false;
        }
    }
    
    return true;
}

int Pass1::evaluateExpression(const std::string& expr, int lineNumber, const std::string& originalLine) {
    std::string expression = expr;
    
    // Remove spaces
    expression.erase(std::remove(expression.begin(), expression.end(), ' '), expression.end());
    
    // Handle simple cases first
    if (expression == "*") {
        return blockCounters[currentBlock];
    }
    
    if (Utils::isNumber(expression)) {
        return std::stoi(expression);
    }
    
    // Check if it's a single symbol
    if (symbolTable.find(expression) != symbolTable.end()) {
        return symbolTable[expression].address;
    }
    
    // Handle arithmetic expressions (symbol+number, symbol-number, symbol-symbol)
    // Find operators
    size_t plusPos = expression.find('+');
    size_t minusPos = expression.find('-');
    
    if (plusPos != std::string::npos) {
        // Addition: symbol + number
        std::string left = expression.substr(0, plusPos);
        std::string right = expression.substr(plusPos + 1);
        
        int leftValue = 0, rightValue = 0;
        
        if (symbolTable.find(left) != symbolTable.end()) {
            leftValue = symbolTable[left].address;
        } else if (Utils::isNumber(left)) {
            leftValue = std::stoi(left);
        } else {
            addError(lineNumber, originalLine, "UNDEFINED_SYMBOL",
                    "Symbol '" + left + "' in expression is not defined");
            return 0;
        }
        
        if (Utils::isNumber(right)) {
            rightValue = std::stoi(right);
        } else if (symbolTable.find(right) != symbolTable.end()) {
            rightValue = symbolTable[right].address;
        } else {
            addError(lineNumber, originalLine, "UNDEFINED_SYMBOL",
                    "Symbol '" + right + "' in expression is not defined");
            return 0;
        }
        
        return leftValue + rightValue;
    }
    else if (minusPos != std::string::npos && minusPos > 0) {
        // Subtraction: symbol - symbol or symbol - number
        std::string left = expression.substr(0, minusPos);
        std::string right = expression.substr(minusPos + 1);
        
        int leftValue = 0, rightValue = 0;
        
        if (symbolTable.find(left) != symbolTable.end()) {
            leftValue = symbolTable[left].address;
        } else if (Utils::isNumber(left)) {
            leftValue = std::stoi(left);
        } else {
            addError(lineNumber, originalLine, "UNDEFINED_SYMBOL",
                    "Symbol '" + left + "' in expression is not defined");
            return 0;
        }
        
        if (Utils::isNumber(right)) {
            rightValue = std::stoi(right);
        } else if (symbolTable.find(right) != symbolTable.end()) {
            rightValue = symbolTable[right].address;
        } else {
            addError(lineNumber, originalLine, "UNDEFINED_SYMBOL",
                    "Symbol '" + right + "' in expression is not defined");
            return 0;
        }
        
        return leftValue - rightValue;
    }
    
    // If we get here, expression format is not recognized
    addError(lineNumber, originalLine, "INVALID_EXPRESSION",
            "Cannot evaluate expression '" + expr + "'");
    return 0;
}

int Pass1::getInstructionLength(const SourceLine& srcLine) {
    std::string opcode = srcLine.opcode;
    
    // Format 4 instruction (extended format with + prefix)
    if (!opcode.empty() && opcode[0] == '+') {
        std::string baseOpcode = opcode.substr(1);
        if (optab.isOpcode(baseOpcode)) {
            if (!optab.canBeExtended(baseOpcode)) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_FORMAT",
                        "Instruction '" + baseOpcode + "' cannot be extended to format 4");
                return optab.getFormat(baseOpcode);
            }
            return 4;
        } else {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPCODE",
                    "Unknown opcode '" + baseOpcode + "'");
            return 0;
        }
    }
    
    // Directives
    if (opcode == "WORD") return 3;
    
    if (opcode == "RESW") {
        if (!Utils::isNumber(srcLine.operand)) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "RESW requires a numeric operand");
            return 0;
        }
        int words = std::stoi(srcLine.operand);
        if (words < 0) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "RESW operand must be non-negative");
            return 0;
        }
        return words * 3;
    }
    
    if (opcode == "RESB") {
        if (!Utils::isNumber(srcLine.operand)) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "RESB requires a numeric operand");
            return 0;
        }
        int bytes = std::stoi(srcLine.operand);
        if (bytes < 0) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "RESB operand must be non-negative");
            return 0;
        }
        return bytes;
    }
    
    if (opcode == "BYTE") {
        if (srcLine.operand.length() < 3) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "BYTE operand format error");
            return 0;
        }
        
        if (srcLine.operand[0] == 'C') {
            size_t start = srcLine.operand.find('\'');
            size_t end = srcLine.operand.rfind('\'');
            if (start == std::string::npos || end == std::string::npos || start >= end) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "BYTE operand: Invalid character constant format");
                return 0;
            }
            return end - start - 1;
        } else if (srcLine.operand[0] == 'X') {
            size_t start = srcLine.operand.find('\'');
            size_t end = srcLine.operand.rfind('\'');
            if (start == std::string::npos || end == std::string::npos || start >= end) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "BYTE operand: Invalid hex constant format");
                return 0;
            }
            std::string hexStr = srcLine.operand.substr(start + 1, end - start - 1);
            if (!Utils::isHexNumber(hexStr)) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "BYTE operand: Invalid hex digits");
                return 0;
            }
            if (hexStr.length() % 2 != 0) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "BYTE operand: Hex string must have even number of digits");
                return 0;
            }
            return (end - start - 1 + 1) / 2;
        } else {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "BYTE operand must start with C or X");
            return 0;
        }
    }
    
    // Regular instruction
    if (optab.isOpcode(opcode)) {
        return optab.getFormat(opcode);
    }
    
    return 0;
}

void Pass1::addLiteral(const std::string& literal, int lineNumber) {
    // Check if literal already exists
    for (const auto& lit : literalTable) {
        if (lit.name == literal) return;
    }
    
    if (!Utils::isValidLiteral(literal)) {
        addError(lineNumber, "", "INVALID_LITERAL",
                "Invalid literal format '" + literal + "'");
        return;
    }
    
    Literal newLit;
    newLit.name = literal;
    newLit.address = -1;
    newLit.block = "";  // Don't assign block yet - wait for LTORG
    
    // Calculate length
    if (literal[1] == 'C') {
        size_t start = literal.find('\'');
        size_t end = literal.rfind('\'');
        newLit.length = end - start - 1;
        newLit.value = literal.substr(start + 1, end - start - 1);
    } else if (literal[1] == 'X') {
        size_t start = literal.find('\'');
        size_t end = literal.rfind('\'');
        newLit.length = (end - start - 1 + 1) / 2;
        newLit.value = literal.substr(start + 1, end - start - 1);
    }
    
    literalTable.push_back(newLit);
}


void Pass1::assignLiteralAddresses() {
    std::cout << "assignLiteralAddresses called in block: " << currentBlock 
              << " at counter: " << blockCounters[currentBlock] << std::endl;
    
    for (auto& lit : literalTable) {
        if (lit.address == -1) {
            std::cout << "  Assigning " << lit.name << " address " 
                      << blockCounters[currentBlock] << " in block " << currentBlock << std::endl;
            
            // Assign to CURRENT block when LTORG/END is called
            lit.address = blockCounters[currentBlock];
            lit.block = currentBlock;
            blockCounters[currentBlock] += lit.length;
        } else {
            std::cout << "  Literal " << lit.name << " already has address " 
                      << lit.address << " in block " << lit.block << std::endl;
        }
    }
}

void Pass1::processDirective(SourceLine& srcLine) {
    if (srcLine.opcode == "START") {
        if (hasStart) {
            addError(srcLine.lineNumber, srcLine.originalLine, "DUPLICATE_START",
                    "Multiple START directives found");
            return;
        }
        hasStart = true;
        programName = srcLine.label;
        
        if (programName.empty()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "MISSING_LABEL",
                    "START directive requires a program name");
        }
        
        if (!srcLine.operand.empty()) {
            if (!Utils::isHexNumber(srcLine.operand)) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "START operand must be a hexadecimal number");
                startAddress = 0;
            } else {
                startAddress = Utils::hexToInt(srcLine.operand);
            }
        }
        blockCounters[currentBlock] = startAddress;
        srcLine.address = startAddress;
    }
    else if (srcLine.opcode == "END") {
        if (hasEnd) {
            addError(srcLine.lineNumber, srcLine.originalLine, "DUPLICATE_END",
                    "Multiple END directives found");
            return;
        }
        hasEnd = true;
        assignLiteralAddresses();
        srcLine.address = blockCounters[currentBlock];
        
        // Validate END operand if present
        if (!srcLine.operand.empty()) {
            if (symbolTable.find(srcLine.operand) == symbolTable.end()) {
                addError(srcLine.lineNumber, srcLine.originalLine, "UNDEFINED_SYMBOL",
                        "END operand '" + srcLine.operand + "' is not defined");
            }
        }
    }
    else if (srcLine.opcode == "USE") {
        if (srcLine.operand.empty()) {
            currentBlock = "DEFAULT";
        } else {
            currentBlock = srcLine.operand;
            if (blockTable.find(currentBlock) == blockTable.end()) {
                blockNumber++;
                ProgramBlock newBlock;
                newBlock.name = currentBlock;
                newBlock.startAddress = 0;
                newBlock.length = 0;
                newBlock.number = blockNumber;
                blockTable[currentBlock] = newBlock;
                blockCounters[currentBlock] = 0;
            }
        }
        srcLine.address = blockCounters[currentBlock];
    }
    else if (srcLine.opcode == "LTORG") {
        srcLine.address = blockCounters[currentBlock];
        assignLiteralAddresses();
    }
    else if (srcLine.opcode == "EQU") {
        srcLine.address = blockCounters[currentBlock];
        if (srcLine.label.empty()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "MISSING_LABEL",
                    "EQU directive requires a label");
            return;
        }
        
        if (srcLine.operand.empty()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "MISSING_OPERAND",
                    "EQU directive requires an operand");
            return;
        }
        
        Symbol sym;
        sym.name = srcLine.label;
        sym.block = currentBlock;
        sym.relative = true;
        
        // Evaluate the expression
        sym.address = evaluateExpression(srcLine.operand, srcLine.lineNumber, srcLine.originalLine);
        
        if (symbolTable.find(sym.name) != symbolTable.end()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "DUPLICATE_SYMBOL",
                    "Symbol '" + sym.name + "' already defined");
        } else {
            symbolTable[sym.name] = sym;
        }
    }
    else if (srcLine.opcode == "BASE" || srcLine.opcode == "NOBASE") {
        srcLine.address = blockCounters[currentBlock];
        if (srcLine.opcode == "BASE" && srcLine.operand.empty()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "MISSING_OPERAND",
                    "BASE directive requires an operand");
        }
    }
    else if (srcLine.opcode == "ORG") {
        srcLine.address = blockCounters[currentBlock];
        // ORG implementation would go here
    }
    else {
        // WORD, BYTE, RESW, RESB
        srcLine.address = blockCounters[currentBlock];
        
        if (!srcLine.label.empty()) {
            Symbol sym;
            sym.name = srcLine.label;
            sym.address = blockCounters[currentBlock];
            sym.relative = true;
            sym.block = currentBlock;
            
            if (symbolTable.find(sym.name) != symbolTable.end()) {
                addError(srcLine.lineNumber, srcLine.originalLine, "DUPLICATE_SYMBOL",
                        "Symbol '" + sym.name + "' already defined");
            } else {
                symbolTable[sym.name] = sym;
            }
        }
        
        if (srcLine.operand.empty()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "MISSING_OPERAND",
                    "Directive '" + srcLine.opcode + "' requires an operand");
            return;
        }
        
        int length = getInstructionLength(srcLine);
        blockCounters[currentBlock] += length;
    }
}

void Pass1::processInstruction(SourceLine& srcLine) {
    srcLine.address = blockCounters[currentBlock];
    
    if (!srcLine.label.empty()) {
        Symbol sym;
        sym.name = srcLine.label;
        sym.address = blockCounters[currentBlock];
        sym.relative = true;
        sym.block = currentBlock;
        
        if (symbolTable.find(sym.name) != symbolTable.end()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "DUPLICATE_SYMBOL",
                    "Symbol '" + sym.name + "' already defined");
        } else {
            symbolTable[sym.name] = sym;
        }
    }
    
    // Validate operand
    validateOperand(srcLine);
    
    // Check for literals
    if (!srcLine.operand.empty() && srcLine.operand[0] == '=') {
        addLiteral(srcLine.operand, srcLine.lineNumber);
    }
    
    std::string baseOpcode = srcLine.opcode;
    if (!baseOpcode.empty() && baseOpcode[0] == '+') {
        baseOpcode = baseOpcode.substr(1);
    }
    
    if (!optab.isOpcode(baseOpcode)) {
        addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPCODE",
                "Unknown opcode '" + srcLine.opcode + "'");
        return;
    }
    
    int length = getInstructionLength(srcLine);
    blockCounters[currentBlock] += length;
}

void Pass1::calculateBlockAddresses() {
    int currentAddress = startAddress;
    
    // First, calculate lengths
    for (auto& block : blockTable) {
        block.second.length = blockCounters[block.first] - 
                             (block.first == "DEFAULT" ? startAddress : 0);
    }
    
    // Assign starting addresses in order
    for (int i = 0; i <= blockNumber; i++) {
        for (auto& block : blockTable) {
            if (block.second.number == i) {
                block.second.startAddress = currentAddress;
                currentAddress += block.second.length;
            }
        }
    }
    
    programLength = currentAddress - startAddress;
    
    // Update symbol addresses to absolute addresses
    for (auto& sym : symbolTable) {
        // For symbols in non-DEFAULT blocks, add the block start address
        if (sym.second.block != "DEFAULT" && blockTable.find(sym.second.block) != blockTable.end()) {
            sym.second.address += blockTable[sym.second.block].startAddress;
        }
    }
    
    // Update literal addresses to absolute addresses
    for (auto& lit : literalTable) {
        // For literals in non-DEFAULT blocks, add the block start address
        if (lit.block != "DEFAULT" && blockTable.find(lit.block) != blockTable.end()) {
            lit.address += blockTable[lit.block].startAddress;
        }
    }
}

bool Pass1::processFile(const std::string& inputFile) {
    std::ifstream file(inputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open input file " << inputFile << std::endl;
        return false;
    }
    
    std::string line;
    int lineNumber = 0;
    
    while (std::getline(file, line)) {
        lineNumber++;
        SourceLine srcLine;
        srcLine.lineNumber = lineNumber;
        
        parseLine(line, srcLine);
        
        if (srcLine.isComment) {
            sourceLines.push_back(srcLine);
            continue;
        }
        
        if (srcLine.opcode.empty()) {
            sourceLines.push_back(srcLine);
            continue;
        }
        
        // Check if directive
        if (srcLine.opcode == "START" || srcLine.opcode == "END" || 
            srcLine.opcode == "USE" || srcLine.opcode == "LTORG" ||
            srcLine.opcode == "EQU" || srcLine.opcode == "ORG" ||
            srcLine.opcode == "BASE" || srcLine.opcode == "NOBASE" ||
            srcLine.opcode == "WORD" || srcLine.opcode == "BYTE" ||
            srcLine.opcode == "RESW" || srcLine.opcode == "RESB") {
            processDirective(srcLine);
        } else {
            processInstruction(srcLine);
        }
        
        sourceLines.push_back(srcLine);
    }
    
    file.close();
    
    // Check for required directives
    if (!hasStart) {
        addError(0, "", "MISSING_START", "Program must have a START directive");
    }
    
    if (!hasEnd) {
        addError(lineNumber + 1, "", "MISSING_END", "Program must have an END directive");
    }
    
    if (!errorFlag) {
        calculateBlockAddresses();
    }
    
    return !errorFlag;
}

void Pass1::writeIntermediateFile(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create intermediate file" << std::endl;
        return;
    }
    
    for (const auto& line : sourceLines) {
        if (!line.isComment && !line.opcode.empty()) {
            file << Utils::intToHex(line.address, 4) << "\t";
        } else {
            file << "    \t";
        }
        
        file << line.block << "\t"
             << line.label << "\t"
             << line.opcode << "\t"
             << line.operand << "\t"
             << line.comment << std::endl;
    }
    
    file.close();
}

void Pass1::writeSymbolTable(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create symbol table file" << std::endl;
        return;
    }
    
    file << "Symbol\tAddress\tBlock\tRelative" << std::endl;
    file << "------\t-------\t-----\t--------" << std::endl;
    
    for (const auto& sym : symbolTable) {
        file << sym.second.name << "\t"
             << Utils::intToHex(sym.second.address, 4) << "\t"
             << sym.second.block << "\t"
             << (sym.second.relative ? "R" : "A") << std::endl;
    }
    
    file.close();
}

void Pass1::writeLiteralTable(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create literal table file" << std::endl;
        return;
    }
    
    file << "Literal\tValue\tAddress\tLength\tBlock" << std::endl;
    file << "-------\t-----\t-------\t------\t-----" << std::endl;
    
    for (const auto& lit : literalTable) {
        file << lit.name << "\t"
             << lit.value << "\t"
             << Utils::intToHex(lit.address, 4) << "\t"
             << lit.length << "\t"
             << lit.block << std::endl;
    }
    
    file.close();
}

void Pass1::writeBlockTable(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create block table file" << std::endl;
        return;
    }
    
    file << "Block\tNumber\tAddress\tLength" << std::endl;
    file << "-----\t------\t-------\t------" << std::endl;
    
    for (int i = 0; i <= blockNumber; i++) {
        for (const auto& block : blockTable) {
            if (block.second.number == i) {
                file << block.second.name << "\t"
                     << block.second.number << "\t"
                     << Utils::intToHex(block.second.startAddress, 4) << "\t"
                     << Utils::intToHex(block.second.length, 4) << std::endl;
            }
        }
    }
    
    file.close();
}

void Pass1::writeErrorReport(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create error report file" << std::endl;
        return;
    }
    
    file << "========================================" << std::endl;
    file << "   ASSEMBLY ERROR REPORT - PASS 1" << std::endl;
    file << "========================================" << std::endl;
    file << "Total Errors: " << errors.size() << std::endl;
    file << "========================================" << std::endl << std::endl;
    
    for (const auto& error : errors) {
        file << "Error at Line " << error.lineNumber << ":" << std::endl;
        file << "  Type: " << error.errorType << std::endl;
        file << "  Message: " << error.message << std::endl;
        if (!error.line.empty()) {
            file << "  Source: " << error.line << std::endl;
        }
        file << std::endl;
    }
    
    file.close();
}