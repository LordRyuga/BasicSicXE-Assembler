#include "optab.h"

OpTab::OpTab() {
    // Format 3/4 instructions
    opcodes["ADD"] = 0x18; formats["ADD"] = 3;
    opcodes["ADDF"] = 0x58; formats["ADDF"] = 3;
    opcodes["ADDR"] = 0x90; formats["ADDR"] = 2;
    opcodes["AND"] = 0x40; formats["AND"] = 3;
    opcodes["CLEAR"] = 0xB4; formats["CLEAR"] = 2;
    opcodes["COMP"] = 0x28; formats["COMP"] = 3;
    opcodes["COMPF"] = 0x88; formats["COMPF"] = 3;
    opcodes["COMPR"] = 0xA0; formats["COMPR"] = 2;
    opcodes["DIV"] = 0x24; formats["DIV"] = 3;
    opcodes["DIVF"] = 0x64; formats["DIVF"] = 3;
    opcodes["DIVR"] = 0x9C; formats["DIVR"] = 2;
    opcodes["FIX"] = 0xC4; formats["FIX"] = 1;
    opcodes["FLOAT"] = 0xC0; formats["FLOAT"] = 1;
    opcodes["HIO"] = 0xF4; formats["HIO"] = 1;
    opcodes["J"] = 0x3C; formats["J"] = 3;
    opcodes["JEQ"] = 0x30; formats["JEQ"] = 3;
    opcodes["JGT"] = 0x34; formats["JGT"] = 3;
    opcodes["JLT"] = 0x38; formats["JLT"] = 3;
    opcodes["JSUB"] = 0x48; formats["JSUB"] = 3;
    opcodes["LDA"] = 0x00; formats["LDA"] = 3;
    opcodes["LDB"] = 0x68; formats["LDB"] = 3;
    opcodes["LDCH"] = 0x50; formats["LDCH"] = 3;
    opcodes["LDF"] = 0x70; formats["LDF"] = 3;
    opcodes["LDL"] = 0x08; formats["LDL"] = 3;
    opcodes["LDS"] = 0x6C; formats["LDS"] = 3;
    opcodes["LDT"] = 0x74; formats["LDT"] = 3;
    opcodes["LDX"] = 0x04; formats["LDX"] = 3;
    opcodes["LPS"] = 0xD0; formats["LPS"] = 3;
    opcodes["MUL"] = 0x20; formats["MUL"] = 3;
    opcodes["MULF"] = 0x60; formats["MULF"] = 3;
    opcodes["MULR"] = 0x98; formats["MULR"] = 2;
    opcodes["NORM"] = 0xC8; formats["NORM"] = 1;
    opcodes["OR"] = 0x44; formats["OR"] = 3;
    opcodes["RD"] = 0xD8; formats["RD"] = 3;
    opcodes["RMO"] = 0xAC; formats["RMO"] = 2;
    opcodes["RSUB"] = 0x4C; formats["RSUB"] = 3;
    opcodes["SHIFTL"] = 0xA4; formats["SHIFTL"] = 2;
    opcodes["SHIFTR"] = 0xA8; formats["SHIFTR"] = 2;
    opcodes["SIO"] = 0xF0; formats["SIO"] = 1;
    opcodes["SSK"] = 0xEC; formats["SSK"] = 3;
    opcodes["STA"] = 0x0C; formats["STA"] = 3;
    opcodes["STB"] = 0x78; formats["STB"] = 3;
    opcodes["STCH"] = 0x54; formats["STCH"] = 3;
    opcodes["STF"] = 0x80; formats["STF"] = 3;
    opcodes["STI"] = 0xD4; formats["STI"] = 3;
    opcodes["STL"] = 0x14; formats["STL"] = 3;
    opcodes["STS"] = 0x7C; formats["STS"] = 3;
    opcodes["STSW"] = 0xE8; formats["STSW"] = 3;
    opcodes["STT"] = 0x84; formats["STT"] = 3;
    opcodes["STX"] = 0x10; formats["STX"] = 3;
    opcodes["SUB"] = 0x1C; formats["SUB"] = 3;
    opcodes["SUBF"] = 0x5C; formats["SUBF"] = 3;
    opcodes["SUBR"] = 0x94; formats["SUBR"] = 2;
    opcodes["SVC"] = 0xB0; formats["SVC"] = 2;
    opcodes["TD"] = 0xE0; formats["TD"] = 3;
    opcodes["TIO"] = 0xF8; formats["TIO"] = 1;
    opcodes["TIX"] = 0x2C; formats["TIX"] = 3;
    opcodes["TIXR"] = 0xB8; formats["TIXR"] = 2;
    opcodes["WD"] = 0xDC; formats["WD"] = 3;
}

bool OpTab::isOpcode(const std::string& mnemonic) {
    return opcodes.find(mnemonic) != opcodes.end();
}

int OpTab::getOpcode(const std::string& mnemonic) {
    if (opcodes.find(mnemonic) != opcodes.end()) {
        return opcodes[mnemonic];
    }
    return -1;
}

int OpTab::getFormat(const std::string& mnemonic) {
    if (formats.find(mnemonic) != formats.end()) {
        return formats[mnemonic];
    }
    return -1;
}

bool OpTab::canBeExtended(const std::string& mnemonic) {
    if (formats.find(mnemonic) != formats.end()) {
        return formats[mnemonic] == 3;
    }
    return false;
}