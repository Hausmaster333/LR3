# Windows: mingw32-make, Linux: make
CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -Iinclude
GTEST = googletest/googletest
GTEST_FLAGS = -I$(GTEST)/include -I$(GTEST)
GUI_FLAGS = -Ivendor/imgui -Ivendor/implot -DIMGUI_DEFINE_MATH_OPERATORS

HEADERS = $(wildcard include/*/*.h include/*/*.tpp)
SRC = $(wildcard src/graph/*.cpp src/gen/*.cpp src/bench/*.cpp)
GUI_SRC = $(wildcard src/gui/*.cpp)
TESTS = $(wildcard tests/*.cpp)

VENDOR = imgui imgui_draw imgui_tables imgui_widgets imgui_impl_glfw imgui_impl_opengl3 implot implot_items
vpath %.cpp vendor/imgui vendor/implot

ifeq ($(OS),Windows_NT)
BUILD = build/windows
MKDIR = if not exist $(subst /,\,$(BUILD)) mkdir $(subst /,\,$(BUILD)) # из PowerShell рецепты идут через cmd, там нет mkdir -p
LDFLAGS = -static # иначе из PATH может подхватиться чужая libstdc++-6.dll
GUI_LIBS = -lglfw3 -lopengl32 -lgdi32 -limm32
else
BUILD = build/linux
MKDIR = mkdir -p $(BUILD)
LDFLAGS = -pthread
GUI_LIBS = -lglfw -lGL -ldl -lX11
endif

GTEST_OBJ = $(BUILD)/gtest-all.o $(BUILD)/gtest_main.o
VENDOR_OBJ = $(VENDOR:%=$(BUILD)/%.o)

all: unit_tests benchmark gui

$(BUILD):
	$(MKDIR)

$(BUILD)/gtest%.o: $(GTEST)/src/gtest%.cc | $(BUILD)
	$(CXX) -std=c++17 -O2 $(GTEST_FLAGS) -c $< -o $@

$(BUILD)/%.o: %.cpp | $(BUILD)
	$(CXX) -std=c++17 -O2 $(GUI_FLAGS) -c $< -o $@

unit_tests: $(TESTS) $(SRC) $(GTEST_OBJ) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(GTEST_FLAGS) $(TESTS) $(SRC) $(GTEST_OBJ) -o $@ $(LDFLAGS)

benchmark: benchmarks/benchmark_main.cpp $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) -O2 -DNDEBUG benchmarks/benchmark_main.cpp $(SRC) -o $@ $(LDFLAGS)

gui: src/gui_main.cpp $(SRC) $(GUI_SRC) $(VENDOR_OBJ) $(HEADERS)
	$(CXX) $(CXXFLAGS) -O2 $(GUI_FLAGS) src/gui_main.cpp $(SRC) $(GUI_SRC) $(VENDOR_OBJ) -o $@ $(GUI_LIBS) $(LDFLAGS)

clean:
	rm -rf build unit_tests benchmark gui *.exe

.PHONY: all clean
