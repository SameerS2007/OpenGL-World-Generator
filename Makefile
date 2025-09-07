# Compiler
CXX = clang++
CXXFLAGS = -std=c++17 -Iinclude -I/opt/homebrew/include

# Linker flags for OpenGL & GLFW (macOS)
LDFLAGS = -L/opt/homebrew/opt/glfw/lib -lglfw -framework OpenGL

# Output binary name
TARGET = app

# Source files
SRCS = main.cpp glad.c
OBJS = $(SRCS:.cpp=.o)
OBJS := $(OBJS:.c=.o)  # handle .c files too

# Default rule: build executable
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $(TARGET)

# Compile .cpp -> .o
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compile .c -> .o
%.o: %.c
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Run your program after building
run: all
	./$(TARGET)

# Clean build files
clean:
	rm -f $(OBJS) $(TARGET)
