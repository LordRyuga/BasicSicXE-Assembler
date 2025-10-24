#include <iostream>
#include <string>
#include <iomanip>
#include "pass1.h"
#include "pass2.h"

void printUsage() {
    std::cout << "Usage: assembler <input_file>" << std::endl;
    std::cout << "Output files will be generated with the following names:" << std::endl;
    std::cout << "  - intermediate.txt   : Intermediate file" << std::endl;
    std::cout << "  - symtab.txt         : Symbol table" << std::endl;
    std::cout << "  - littab.txt         : Literal table" << std::endl;
    std::cout << "  - blocktab.txt       : Program block table" << std::endl;
    std::cout << "  - output.obj         : Object program" << std::endl;
    std::cout << "  - listing.txt        : Program listing" << std::endl;
    std::cout << "  - errors_pass1.txt   : Pass 1 error report (if errors exist)" << std::endl;
    std::cout << "  - errors_pass2.txt   : Pass 2 error report (if errors exist)" << std::endl;
}

void displayErrors(const std::vector<AssemblyError>& errors, const std::string& passName) {
    std::cout << "\n╔════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║  ASSEMBLY ERRORS - " << passName << std::string(40 - passName.length(), ' ') << "║" << std::endl;
    std::cout << "╠════════════════════════════════════════════════════════════╣" << std::endl;
    std::cout << "║  Total Errors: " << std::left << std::setw(43) << errors.size() << "║" << std::endl;
    std::cout << "╚════════════════════════════════════════════════════════════╝" << std::endl;
    
    for (const auto& error : errors) {
        std::cout << "\n[Line " << error.lineNumber << "] " << error.errorType << std::endl;
        std::cout << "  └─> " << error.message << std::endl;
        if (!error.line.empty()) {
            std::cout << "      Source: " << error.line << std::endl;
        }
    }
    std::cout << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printUsage();
        return 1;
    }
    
    std::string inputFile = argv[1];
    
    std::cout << "╔════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║     SIC/XE Two-Pass Assembler with Program Blocks         ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════════════════════╝" << std::endl;
    std::cout << "\nInput file: " << inputFile << std::endl << std::endl;
    
    // Pass 1
    std::cout << "▶ Running Pass 1..." << std::endl;
    Pass1 pass1;
    
    if (!pass1.processFile(inputFile)) {
        std::cerr << "\n✗ Pass 1 FAILED with " << pass1.getErrors().size() << " error(s)" << std::endl;
        displayErrors(pass1.getErrors(), "PASS 1");
        pass1.writeErrorReport("errors_pass1.txt");
        std::cout << "Error report written to: errors_pass1.txt" << std::endl;
        return 1;
    }
    
    pass1.writeIntermediateFile("intermediate.txt");
    pass1.writeSymbolTable("symtab.txt");
    pass1.writeLiteralTable("littab.txt");
    pass1.writeBlockTable("blocktab.txt");
    
    std::cout << "✓ Pass 1 completed successfully!" << std::endl;
    std::cout << "  Generated: intermediate.txt, symtab.txt, littab.txt, blocktab.txt" << std::endl << std::endl;
    
    // Pass 2
    std::cout << "▶ Running Pass 2..." << std::endl;
    Pass2 pass2;
    
    if (!pass2.processFiles("intermediate.txt", "symtab.txt", "littab.txt", "blocktab.txt")) {
        std::cerr << "\n✗ Pass 2 FAILED with " << pass2.getErrors().size() << " error(s)" << std::endl;
        displayErrors(pass2.getErrors(), "PASS 2");
        pass2.writeErrorReport("errors_pass2.txt");
        std::cout << "Error report written to: errors_pass2.txt" << std::endl;
        return 1;
    }
    
    pass2.generateOutput("output.obj", "listing.txt");
    
    std::cout << "✓ Pass 2 completed successfully!" << std::endl;
    std::cout << "  Generated: output.obj, listing.txt" << std::endl << std::endl;
    
    std::cout << "╔════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║  ✓ Assembly Completed Successfully!                       ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════════════════════╝" << std::endl;
    
    return 0;
}