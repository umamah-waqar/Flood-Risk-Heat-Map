CXX = g++
CXXFLAGS = -std=c++17 -O3 -fopenmp -Wall -Wextra -pedantic
TARGET = flood_sim
SRCS = main.cpp simulation.cpp benchmark.cpp correctness.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	del /Q $(TARGET).exe *.o results\benchmark.csv 2>nul || exit /b 0

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
