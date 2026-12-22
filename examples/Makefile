.PHONY: clean 

CXX      = g++
FILTER   = *
INCLUDE  = ../include
SOURCES  = $(wildcard $(FILTER).cpp)
EXECS    = $(notdir $(SOURCES:.cpp=))
STD      = c++11
FLAGS    = -I $(INCLUDE) -std=$(STD) -Wall -Wextra -Wpedantic -g -O0

.PHONY: all clean

all: $(EXECS)

#std::optional requires C++17
optional: STD = c++17

clean:
	find -type f -not -name "*.cpp" -not -name "Makefile" -not -name "runall" | xargs rm

% : %.cpp $(INCLUDE)/clipp.h
	$(CXX) $(FLAGS) -o $@ $<
