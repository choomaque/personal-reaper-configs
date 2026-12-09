CXX := g++
CXXFLAGS := -std=c++17 -O2 -fPIC -Wall -Wextra -Werror
LDFLAGS := -shared -ldl

OUT := ../../UserPlugins/reaper_fl_playlist.so
SRC := reaper_fl_playlist.cpp
TEST_BIN := build_test_fl_playlist

.PHONY: all test clean

all: $(OUT)

$(OUT): $(SRC) reaper_fl_sdk.h fl_playlist_engine.h
	@mkdir -p $(dir $(OUT))
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT) $(LDFLAGS)

test: tests/test_fl_playlist.cpp reaper_fl_sdk.h fl_playlist_engine.h
	$(CXX) $(CXXFLAGS) tests/test_fl_playlist.cpp -o $(TEST_BIN)
	./$(TEST_BIN)
	rm -f $(TEST_BIN)

clean:
	rm -f $(OUT) $(TEST_BIN)
