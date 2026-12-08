CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
# Generate .d files so objects are rebuilt when an #included file changes
DEPFLAGS = -MMD -MP

TARGET = main
SRCS = main.cpp static_vector.cpp btree.cpp
OBJS = $(SRCS:.cpp=.o)
DEPS = $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

-include $(DEPS)
