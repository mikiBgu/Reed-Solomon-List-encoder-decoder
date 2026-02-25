CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -O3 -pthread
BIN_DIR = bin

# Targets
DEMO_TARGET = $(BIN_DIR)/rs_demo
STATS_TARGET = $(BIN_DIR)/rs_stats

all: $(DEMO_TARGET) $(STATS_TARGET)

$(DEMO_TARGET): main.cpp
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $(DEMO_TARGET) main.cpp

# The Statistics Generator (formerly main.cpp)
$(STATS_TARGET): generate_stats.cpp
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $(STATS_TARGET) generate_stats.cpp

clean:
	rm -rf $(BIN_DIR)