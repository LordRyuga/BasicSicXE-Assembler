#ifndef OPTAB_H
#define OPTAB_H

#include <string>
#include <map>

class OpTab {
private:
    std::map<std::string, int> opcodes;
    std::map<std::string, int> formats;
    
public:
    OpTab();
    bool isOpcode(const std::string& mnemonic);
    int getOpcode(const std::string& mnemonic);
    int getFormat(const std::string& mnemonic);
    bool canBeExtended(const std::string& mnemonic);
};

#endif