#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cctype>

class Utils {
public:
    static std::string trim(const std::string& str);
    static std::vector<std::string> split(const std::string& str, char delimiter);
    static std::string toUpper(const std::string& str);
    static bool isNumber(const std::string& str);
    static bool isHexNumber(const std::string& str);
    static int hexToInt(const std::string& hex);
    static std::string intToHex(int value, int width);
    static bool startsWith(const std::string& str, const std::string& prefix);
    static bool isComment(const std::string& line);
    static bool isValidLabel(const std::string& label);
    static bool isValidLiteral(const std::string& literal);
};

#endif