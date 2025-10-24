#include "pass2.h"
#include "utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>

Pass2::Pass2() : startAddress(0), programLength(0), baseRegister(-1), 
                 baseSet(false), errorFlag(false) {}

void Pass2::addError(int lineNumber, const std::string& line, const std::string& type, const std::string& message) {
    AssemblyError error;
    error.lineNumber = lineNumber;
    error.line = line;
    error.errorType = type;
    error.message = message;
    errors.push_back(error);
    errorFlag = true;
}

void Pass2::loadIntermediateFile(const std::string& inputFile) {
    std::ifstream file(inputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open intermediate file" << std::endl;
        return;
    }
    
    std::string line;
    int lineNumber = 0;
    
    while (std::getline(file, line)) {
        lineNumber++;
        SourceLine srcLine;
        srcLine.lineNumber = lineNumber;
        
        // Split by tabs
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string part;
        
        while (std::getline(ss, part, '\t')) {
            parts.push_back(part);
        }
        
        // Parse based on number of parts
        if (parts.size() >= 1) {
            std::string addrStr = Utils::trim(parts[0]);
            if (!addrStr.empty() && addrStr.find_first_not_of(" \t") != std::string::npos) {
                srcLine.address = Utils::hexToInt(addrStr);
                srcLine.isComment = false;
            } else {
                srcLine.isComment = true;
            }
        }
        
        if (parts.size() >= 2) {
            srcLine.block = Utils::trim(parts[1]);
        }
        
        if (parts.size() >= 3) {
            srcLine.label = Utils::trim(parts[2]);
        }
        
        if (parts.size() >= 4) {
            srcLine.opcode = Utils::trim(parts[3]);
        }
        
        if (parts.size() >= 5) {
            srcLine.operand = Utils::trim(parts[4]);
        }
        
        if (parts.size() >= 6) {
            srcLine.comment = Utils::trim(parts[5]);
        }
        
        sourceLines.push_back(srcLine);
        
        if (srcLine.opcode == "START") {
            programName = srcLine.label;
            startAddress = srcLine.address;
        }
    }
    
    file.close();
}

void Pass2::loadSymbolTable(const std::string& inputFile) {
    std::ifstream file(inputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open symbol table file" << std::endl;
        return;
    }
    
    std::string line;
    std::getline(file, line); // Header
    std::getline(file, line); // Separator
    
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        Symbol sym;
        std::string addrStr, relStr;
        
        iss >> sym.name >> addrStr >> sym.block >> relStr;
        sym.address = Utils::hexToInt(addrStr);
        sym.relative = (relStr == "R");
        
        symbolTable[sym.name] = sym;
    }
    
    file.close();
}

void Pass2::loadLiteralTable(const std::string& inputFile) {
    std::ifstream file(inputFile);
    if (!file.is_open()) {
        return; // Optional file
    }
    
    std::string line;
    std::getline(file, line); // Header
    std::getline(file, line); // Separator
    
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        Literal lit;
        std::string addrStr;
        
        iss >> lit.name >> lit.value >> addrStr >> lit.length >> lit.block;
        lit.address = Utils::hexToInt(addrStr);
        
        literalTable[lit.name] = lit;
    }
    
    file.close();
}

void Pass2::loadBlockTable(const std::string& inputFile) {
    std::ifstream file(inputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open block table file" << std::endl;
        return;
    }
    
    std::string line;
    std::getline(file, line); // Header
    std::getline(file, line); // Separator
    
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        ProgramBlock block;
        std::string addrStr, lenStr;
        
        iss >> block.name >> block.number >> addrStr >> lenStr;
        block.startAddress = Utils::hexToInt(addrStr);
        block.length = Utils::hexToInt(lenStr);
        
        blockTable[block.name] = block;
    }
    
    // Calculate total program length
    int maxAddress = 0;
    for (const auto& block : blockTable) {
        int endAddr = block.second.startAddress + block.second.length;
        if (endAddr > maxAddress) maxAddress = endAddr;
    }
    programLength = maxAddress - startAddress;
    
    file.close();
}

int Pass2::getRegisterNumber(const std::string& reg) {
    std::string upper = Utils::toUpper(reg);
    if (upper == "A") return 0;
    if (upper == "X") return 1;
    if (upper == "L") return 2;
    if (upper == "B") return 3;
    if (upper == "S") return 4;
    if (upper == "T") return 5;
    if (upper == "F") return 6;
    if (upper == "PC") return 8;
    if (upper == "SW") return 9;
    return -1;
}

bool Pass2::isImmediate(const std::string& operand) {
    return !operand.empty() && operand[0] == '#';
}

bool Pass2::isIndirect(const std::string& operand) {
    return !operand.empty() && operand[0] == '@';
}

bool Pass2::isIndexed(const std::string& operand) {
    return operand.find(",X") != std::string::npos || 
           operand.find(",x") != std::string::npos;
}

std::string Pass2::getBaseOperand(const std::string& operand) {
    std::string base = operand;
    
    // Remove addressing mode prefix
    if (!base.empty() && (base[0] == '#' || base[0] == '@')) {
        base = base.substr(1);
    }
    
    // Remove indexing
    size_t commaPos = base.find(',');
    if (commaPos != std::string::npos) {
        base = base.substr(0, commaPos);
    }
    
    return Utils::trim(base);
}

std::string Pass2::processFormat1(const std::string& opcode) {
    int op = optab.getOpcode(opcode);
    return Utils::intToHex(op, 2);
}

std::string Pass2::processFormat2(const std::string& opcode, const std::string& operand, int lineNumber) {
    int op = optab.getOpcode(opcode);
    std::string objCode = Utils::intToHex(op, 2);
    
    std::vector<std::string> regs = Utils::split(operand, ',');
    
    int r1 = 0, r2 = 0;
    
    if (regs.size() >= 1) {
        r1 = getRegisterNumber(regs[0]);
        if (r1 == -1) {
            if (Utils::isNumber(regs[0])) {
                r1 = std::stoi(regs[0]);
                if (r1 < 0 || r1 > 15) {
                    addError(lineNumber, "", "INVALID_REGISTER",
                            "Register number must be between 0 and 15");
                    r1 = 0;
                }
            } else {
                addError(lineNumber, "", "INVALID_REGISTER",
                        "Invalid register '" + regs[0] + "'");
                r1 = 0;
            }
        }
    }
    
    if (regs.size() >= 2) {
        r2 = getRegisterNumber(regs[1]);
        if (r2 == -1) {
            if (Utils::isNumber(regs[1])) {
                r2 = std::stoi(regs[1]);
                if (r2 < 0 || r2 > 15) {
                    addError(lineNumber, "", "INVALID_REGISTER",
                            "Register number must be between 0 and 15");
                    r2 = 0;
                }
            } else {
                addError(lineNumber, "", "INVALID_REGISTER",
                        "Invalid register '" + regs[1] + "'");
                r2 = 0;
            }
        }
    }
    
    objCode += Utils::intToHex(r1 * 16 + r2, 2);
    
    return objCode;
}

std::string Pass2::processFormat3(const SourceLine& srcLine) {
    int op = optab.getOpcode(srcLine.opcode);
    
    // nixbpe flags
    int n = 1, i = 1, x = 0, b = 0, p = 0, e = 0;
    
    if (isImmediate(srcLine.operand)) {
        n = 0;
        i = 1;
    } else if (isIndirect(srcLine.operand)) {
        n = 1;
        i = 0;
    }
    
    if (isIndexed(srcLine.operand)) {
        x = 1;
    }
    
    std::string baseOp = getBaseOperand(srcLine.operand);
    int targetAddress = 0;
    bool found = false;
    
    // Check if it's a literal
    if (!baseOp.empty() && baseOp[0] == '=') {
        if (literalTable.find(baseOp) != literalTable.end()) {
            targetAddress = literalTable[baseOp].address;
            found = true;
        } else {
            addError(srcLine.lineNumber, srcLine.originalLine, "UNDEFINED_LITERAL",
                    "Undefined literal '" + baseOp + "'");
        }
    }
    // Check if it's a symbol
    else if (!baseOp.empty() && symbolTable.find(baseOp) != symbolTable.end()) {
        targetAddress = symbolTable[baseOp].address;
        found = true;
    }
    // Check if it's immediate number
    else if (isImmediate(srcLine.operand)) {
        if (Utils::isNumber(baseOp)) {
            targetAddress = std::stoi(baseOp);
            found = true;
        } else if (Utils::isHexNumber(baseOp)) {
            targetAddress = Utils::hexToInt(baseOp);
            found = true;
        } else if (!baseOp.empty()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_IMMEDIATE",
                    "Invalid immediate value '" + baseOp + "'");
        }
    }
    else if (!baseOp.empty()) {
        addError(srcLine.lineNumber, srcLine.originalLine, "UNDEFINED_SYMBOL",
                "Undefined symbol '" + baseOp + "'");
    }
    
    int disp = 0;
    
    if (found && !isImmediate(srcLine.operand)) {
        // Try PC-relative
        int pc = srcLine.address + 3;
        disp = targetAddress - pc;
        
        if (disp >= -2048 && disp <= 2047) {
            p = 1;
            disp = disp & 0xFFF;
        }
        // Try base-relative
        else if (baseSet && baseRegister >= 0) {
            disp = targetAddress - baseRegister;
            if (disp >= 0 && disp <= 4095) {
                b = 1;
            } else {
                addError(srcLine.lineNumber, srcLine.originalLine, "DISPLACEMENT_ERROR",
                        "Address out of range for both PC-relative and base-relative addressing");
                disp = 0;
            }
        } else {
            addError(srcLine.lineNumber, srcLine.originalLine, "DISPLACEMENT_ERROR",
                    "Address out of PC-relative range and base register not set");
            disp = targetAddress & 0xFFF;
        }
    } else if (isImmediate(srcLine.operand)) {
        disp = targetAddress & 0xFFF;
    }
    
    // Construct object code
    int firstByte = op + (n * 2) + i;
    int secondByte = (x * 128) + (b * 64) + (p * 32) + (e * 16) + ((disp >> 8) & 0x0F);
    int thirdByte = disp & 0xFF;
    
    return Utils::intToHex(firstByte, 2) + 
           Utils::intToHex(secondByte, 2) + 
           Utils::intToHex(thirdByte, 2);
}

std::string Pass2::processFormat4(const SourceLine& srcLine) {
    std::string baseOpcode = srcLine.opcode.substr(1); // Remove '+'
    int op = optab.getOpcode(baseOpcode);
    
    if (op == -1) {
        addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPCODE",
                "Invalid opcode '" + baseOpcode + "'");
        return "00000000";
    }
    
    // nixbpe flags
    int n = 1, i = 1, x = 0, b = 0, p = 0, e = 1;  // e=1 for format 4
    
    // Handle addressing modes
    if (isImmediate(srcLine.operand)) {
        n = 0;
        i = 1;
    } else if (isIndirect(srcLine.operand)) {
        n = 1;
        i = 0;
    }
    
    if (isIndexed(srcLine.operand)) {
        x = 1;
    }
    
    std::string baseOp = getBaseOperand(srcLine.operand);
    int targetAddress = 0;
    bool found = false;
    
    // Check if it's a literal
    if (!baseOp.empty() && baseOp[0] == '=') {
        if (literalTable.find(baseOp) != literalTable.end()) {
            targetAddress = literalTable[baseOp].address;
            found = true;
        } else {
            addError(srcLine.lineNumber, srcLine.originalLine, "UNDEFINED_LITERAL",
                    "Undefined literal '" + baseOp + "'");
        }
    }
    // Check if it's a symbol
    else if (!baseOp.empty() && symbolTable.find(baseOp) != symbolTable.end()) {
        targetAddress = symbolTable[baseOp].address;
        found = true;
    }
    // Check if it's immediate number
    else if (isImmediate(srcLine.operand)) {
        if (Utils::isNumber(baseOp)) {
            targetAddress = std::stoi(baseOp);
            found = true;
        } else if (Utils::isHexNumber(baseOp)) {
            targetAddress = Utils::hexToInt(baseOp);
            found = true;
        } else if (!baseOp.empty()) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_IMMEDIATE",
                    "Invalid immediate value '" + baseOp + "'");
        }
    }
    else if (!baseOp.empty()) {
        addError(srcLine.lineNumber, srcLine.originalLine, "UNDEFINED_SYMBOL",
                "Undefined symbol '" + baseOp + "'");
    }
    
    // Format 4 uses direct addressing with 20-bit address
    if (targetAddress > 0xFFFFF) {
        addError(srcLine.lineNumber, srcLine.originalLine, "ADDRESS_OVERFLOW",
                "Address exceeds 20-bit limit for Format 4");
    }
    
    int address = targetAddress & 0xFFFFF;  // 20-bit address mask
    
    // Construct object code (4 bytes / 8 hex digits)
    int firstByte = op + (n * 2) + i;
    int secondByte = (x * 128) + (b * 64) + (p * 32) + (e * 16) + ((address >> 16) & 0x0F);
    int thirdByte = (address >> 8) & 0xFF;
    int fourthByte = address & 0xFF;
    
    return Utils::intToHex(firstByte, 2) + 
           Utils::intToHex(secondByte, 2) + 
           Utils::intToHex(thirdByte, 2) + 
           Utils::intToHex(fourthByte, 2);
}

std::string Pass2::processDirective(const SourceLine& srcLine) {
    if (srcLine.opcode == "BYTE") {
        if (srcLine.operand.length() < 3) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "BYTE operand format error");
            return "";
        }
        
        if (srcLine.operand[0] == 'C') {
            // Character constant
            size_t start = srcLine.operand.find('\'');
            size_t end = srcLine.operand.rfind('\'');
            if (start == std::string::npos || end == std::string::npos || start >= end) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "BYTE: Invalid character constant format");
                return "";
            }
            std::string chars = srcLine.operand.substr(start + 1, end - start - 1);
            
            std::string objCode;
            for (char c : chars) {
                objCode += Utils::intToHex((int)(unsigned char)c, 2);
            }
            return objCode;
        } else if (srcLine.operand[0] == 'X') {
            // Hex constant
            size_t start = srcLine.operand.find('\'');
            size_t end = srcLine.operand.rfind('\'');
            if (start == std::string::npos || end == std::string::npos || start >= end) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "BYTE: Invalid hex constant format");
                return "";
            }
            std::string hexStr = srcLine.operand.substr(start + 1, end - start - 1);
            if (!Utils::isHexNumber(hexStr)) {
                addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                        "BYTE: Invalid hex digits");
                return "";
            }
            return hexStr;
        } else {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "BYTE operand must start with C or X");
            return "";
        }
    } else if (srcLine.opcode == "WORD") {
        if (!Utils::isNumber(srcLine.operand)) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPERAND",
                    "WORD requires a numeric operand");
            return "000000";
        }
        int value = std::stoi(srcLine.operand);
        // Handle negative numbers (two's complement for 24-bit)
        if (value < 0) {
            value = (1 << 24) + value;
        }
        return Utils::intToHex(value & 0xFFFFFF, 6);
    }
    
    return "";
}

std::string Pass2::generateObjectCode(const SourceLine& srcLine) {
    if (srcLine.isComment || srcLine.opcode.empty()) {
        return "";
    }
    
    // Handle BASE directive
    if (srcLine.opcode == "BASE") {
        if (symbolTable.find(srcLine.operand) != symbolTable.end()) {
            baseRegister = symbolTable[srcLine.operand].address;
            baseSet = true;
        } else {
            addError(srcLine.lineNumber, srcLine.originalLine, "UNDEFINED_SYMBOL",
                    "BASE operand '" + srcLine.operand + "' is not defined");
        }
        return "";
    }
    
    if (srcLine.opcode == "NOBASE") {
        baseSet = false;
        return "";
    }
    
    // Handle LTORG - generate code for all literals at this address
    if (srcLine.opcode == "LTORG") {
        std::string literalCode;
        
        // Convert local address to absolute address
        int ltorgAbsoluteAddr = srcLine.address;
        if (srcLine.block != "DEFAULT" && blockTable.find(srcLine.block) != blockTable.end()) {
            ltorgAbsoluteAddr += blockTable[srcLine.block].startAddress;
        }
        
        // Find all literals that should be generated starting at this absolute address
        int currentAddr = ltorgAbsoluteAddr;
        
        // Collect all literals and sort by address
        std::vector<std::pair<int, const Literal*>> sortedLiterals;
        for (const auto& litPair : literalTable) {
            sortedLiterals.push_back({litPair.second.address, &litPair.second});
        }
        std::sort(sortedLiterals.begin(), sortedLiterals.end());
        
        // Generate code for literals starting at LTORG address
        for (const auto& litPair : sortedLiterals) {
            const Literal* lit = litPair.second;
            
            // Check if this literal is at or immediately after the LTORG position
            if (lit->address >= ltorgAbsoluteAddr && lit->address < ltorgAbsoluteAddr + 100) {
                // Generate object code for this literal
                if (lit->name[1] == 'C') {
                    // Character literal
                    for (char c : lit->value) {
                        literalCode += Utils::intToHex((int)(unsigned char)c, 2);
                    }
                } else if (lit->name[1] == 'X') {
                    // Hex literal
                    literalCode += lit->value;
                }
            }
        }
        
        return literalCode;
    }
    
    // Directives that don't generate code
    if (srcLine.opcode == "START" || srcLine.opcode == "END" || 
        srcLine.opcode == "USE" ||
        srcLine.opcode == "RESW" || srcLine.opcode == "RESB" ||
        srcLine.opcode == "EQU" || srcLine.opcode == "ORG") {
        return "";
    }
    
    // Data directives
    if (srcLine.opcode == "BYTE" || srcLine.opcode == "WORD") {
        return processDirective(srcLine);
    }
    
    // Instructions
    std::string baseOpcode = srcLine.opcode;
    bool isFormat4 = false;
    
    if (!baseOpcode.empty() && baseOpcode[0] == '+') {
        isFormat4 = true;
        baseOpcode = baseOpcode.substr(1);
    }
    
    if (!optab.isOpcode(baseOpcode)) {
        addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_OPCODE",
                "Unknown opcode '" + srcLine.opcode + "'");
        return "";
    }
    
    int format = optab.getFormat(baseOpcode);
    
    if (isFormat4) {
        if (format != 3) {
            addError(srcLine.lineNumber, srcLine.originalLine, "INVALID_FORMAT",
                    "Only format 3 instructions can be extended to format 4");
            return "";
        }
        return processFormat4(srcLine);
    } else if (format == 1) {
        return processFormat1(baseOpcode);
    } else if (format == 2) {
        return processFormat2(baseOpcode, srcLine.operand, srcLine.lineNumber);
    } else if (format == 3) {
        return processFormat3(srcLine);
    }
    
    return "";
}

void Pass2::writeObjectFile(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create object file" << std::endl;
        return;
    }
    
    // Header record
    std::string progName = programName;
    if (progName.length() > 6) progName = progName.substr(0, 6);
    
    file << "H" << std::setw(6) << std::left << std::setfill(' ') << progName
         << Utils::intToHex(startAddress, 6)
         << Utils::intToHex(programLength, 6) << std::endl;
    
    // Text records
    std::string textRecord;
    int textStartAddr = -1;
    int textLength = 0;
    std::string currentBlock = "";
    
    for (size_t i = 0; i < sourceLines.size(); i++) {
        const auto& srcLine = sourceLines[i];
        
        if (i < objectCodes.size()) {
            const auto& objCode = objectCodes[i];
            
            if (objCode.code.empty()) continue;
            
            // Check if we need to start a new text record
            if (textRecord.empty() || 
                textLength + objCode.code.length() / 2 > 30 ||
                (textStartAddr >= 0 && srcLine.address != textStartAddr + textLength) ||
                currentBlock != srcLine.block) {
                
                // Write previous text record
                if (!textRecord.empty()) {
                    file << "T" << Utils::intToHex(textStartAddr, 6)
                         << Utils::intToHex(textLength, 2)
                         << textRecord << std::endl;
                }
                
                // Start new text record
                textRecord = objCode.code;
                textStartAddr = srcLine.address;
                textLength = objCode.code.length() / 2;
                currentBlock = srcLine.block;
            } else {
                textRecord += objCode.code;
                textLength += objCode.code.length() / 2;
            }
        }
    }
    
    // Write last text record
    if (!textRecord.empty()) {
        file << "T" << Utils::intToHex(textStartAddr, 6)
             << Utils::intToHex(textLength, 2)
             << textRecord << std::endl;
    }
    
    // End record
    int firstExecAddr = startAddress;
    for (const auto& line : sourceLines) {
        if (line.opcode == "END") {
            if (!line.operand.empty() && symbolTable.find(line.operand) != symbolTable.end()) {
                firstExecAddr = symbolTable[line.operand].address;
            }
            break;
        }
    }
    
    file << "E" << Utils::intToHex(firstExecAddr, 6) << std::endl;
    
    file.close();
}

void Pass2::writeListingFile(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create listing file" << std::endl;
        return;
    }
    
    file << "SIC/XE Assembler - Program Listing" << std::endl;
    file << "===================================" << std::endl << std::endl;
    
    file << std::left << std::setw(6) << "Line" 
         << std::setw(6) << "Addr" 
         << std::setw(10) << "Block"
         << std::setw(10) << "Label" 
         << std::setw(10) << "Opcode" 
         << std::setw(15) << "Operand" 
         << std::setw(12) << "Object Code" << std::endl;
    
    file << std::string(80, '-') << std::endl;
    
    for (size_t i = 0; i < sourceLines.size(); i++) {
        const auto& line = sourceLines[i];
        
        file << std::left << std::setw(6) << line.lineNumber;
        
        if (!line.isComment && !line.opcode.empty()) {
            file << std::setw(6) << Utils::intToHex(line.address, 4);
        } else {
            file << std::setw(6) << "";
        }
        
        file << std::setw(10) << line.block
             << std::setw(10) << line.label
             << std::setw(10) << line.opcode
             << std::setw(15) << line.operand;
        
        if (i < objectCodes.size() && !objectCodes[i].code.empty()) {
            file << std::setw(12) << objectCodes[i].code;
        }
        
        if (!line.comment.empty()) {
            file << "  " << line.comment;
        }
        
        file << std::endl;
    }
    
    file.close();
}

void Pass2::writeErrorReport(const std::string& outputFile) {
    std::ofstream file(outputFile);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create error report file" << std::endl;
        return;
    }
    
    file << "========================================" << std::endl;
    file << "   ASSEMBLY ERROR REPORT - PASS 2" << std::endl;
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

bool Pass2::processFiles(const std::string& intermediateFile,
                        const std::string& symbolFile,
                        const std::string& literalFile,
                        const std::string& blockFile) {
    loadIntermediateFile(intermediateFile);
    loadSymbolTable(symbolFile);
    loadLiteralTable(literalFile);
    loadBlockTable(blockFile);
    
    // Generate object codes
    for (const auto& srcLine : sourceLines) {
        ObjectCode objCode;
        objCode.address = srcLine.address;
        objCode.block = srcLine.block;
        objCode.code = generateObjectCode(srcLine);
        objectCodes.push_back(objCode);
    }
    
    return !errorFlag;
}

void Pass2::generateOutput(const std::string& objectFile, const std::string& listingFile) {
    writeObjectFile(objectFile);
    writeListingFile(listingFile);
}