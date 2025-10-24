#include "utils.h"
#include <iomanip>

std::string Utils::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

std::vector<std::string> Utils::split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(trim(token));
    }
    return tokens;
}

std::string Utils::toUpper(const std::string& str) {
    std::string upper = str;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    return upper;
}

bool Utils::isNumber(const std::string& str) {
    if (str.empty()) return false;
    size_t start = 0;
    if (str[0] == '-' || str[0] == '+') start = 1;
    if (start >= str.length()) return false;
    
    for (size_t i = start; i < str.length(); i++) {
        if (!isdigit(str[i])) return false;
    }
    return true;
}

bool Utils::isHexNumber(const std::string& str) {
    if (str.empty()) return false;
    for (char c : str) {
        if (!isxdigit(c)) return false;
    }
    return true;
}

int Utils::hexToInt(const std::string& hex) {
    int value;
    std::stringstream ss;
    ss << std::hex << hex;
    ss >> value;
    return value;
}

std::string Utils::intToHex(int value, int width) {
    std::stringstream ss;
    ss << std::uppercase << std::setfill('0') << std::setw(width) << std::hex << value;
    return ss.str();
}

bool Utils::startsWith(const std::string& str, const std::string& prefix) {
    return str.size() >= prefix.size() && 
           str.compare(0, prefix.size(), prefix) == 0;
}

bool Utils::isComment(const std::string& line) {
    std::string trimmed = trim(line);
    return trimmed.empty() || trimmed[0] == '.';
}

bool Utils::isValidLabel(const std::string& label) {
    if (label.empty() || label.length() > 8) return false;
    if (!isalpha(label[0])) return false;
    
    for (char c : label) {
        if (!isalnum(c)) return false;
    }
    return true;
}

bool Utils::isValidLiteral(const std::string& literal) {
    if (literal.length() < 4) return false;
    if (literal[0] != '=') return false;
    
    if (literal[1] == 'C') {
        return literal.find('\'') == 2 && literal.rfind('\'') == literal.length() - 1;
    } else if (literal[1] == 'X') {
        size_t start = literal.find('\'');
        size_t end = literal.rfind('\'');
        if (start != 2 || end != literal.length() - 1) return false;
        std::string hexStr = literal.substr(start + 1, end - start - 1);
        return isHexNumber(hexStr) && hexStr.length() % 2 == 0;
    }
    
    return false;
}