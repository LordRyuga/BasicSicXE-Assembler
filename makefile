CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -pedantic

# Object files
OBJS = main.o pass1.o pass2.o optab.o utils.o

# Executable name
TARGET = assembler

# Default target
all: $(TARGET)

# Link object files
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

# Compile source files
main.o: main.cpp pass1.h pass2.h
	$(CXX) $(CXXFLAGS) -c main.cpp

pass1.o: pass1.cpp pass1.h types.h optab.h utils.h
	$(CXX) $(CXXFLAGS) -c pass1.cpp

pass2.o: pass2.cpp pass2.h types.h optab.h utils.h
	$(CXX) $(CXXFLAGS) -c pass2.cpp

optab.o: optab.cpp optab.h
	$(CXX) $(CXXFLAGS) -c optab.cpp

utils.o: utils.cpp utils.h
	$(CXX) $(CXXFLAGS) -c utils.cpp

# Clean build files
clean:
	rm -f $(OBJS) $(TARGET) *.txt *.obj

# Clean all generated files including output
cleanall: clean
	rm -f intermediate.txt symtab.txt littab.txt blocktab.txt output.obj listing.txt

.PHONY: all clean cleanall