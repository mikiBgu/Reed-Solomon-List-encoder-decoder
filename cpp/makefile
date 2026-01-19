# Define the compiler
CXX = g++

# Define compiler flags (optional but recommended)
# -Wall enables all compiler's warning messages
CXXFLAGS = -Wall -g

# The build target (the name of your executable)
TARGET = hello

# The default rule to build the program
all: $(TARGET)

$(TARGET): main.cpp
	mkdir -p bin
	$(CXX) $(CXXFLAGS) -o bin/$(TARGET) main.cpp

# A rule to clean up the directory
clean:
	rm -f $(TARGET)