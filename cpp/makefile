# Define the compiler and flags
CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -O3 -pthread

# Define the output directory and target name
BIN_DIR = bin
TARGET = $(BIN_DIR)/rs_codec

# Source files
SRCS = main.cpp

# Default rule
all: $(TARGET)

# Rule to build the executable
$(TARGET): $(SRCS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS)

# Rule to clean up the bin directory
clean:
	rm -rf $(BIN_DIR)