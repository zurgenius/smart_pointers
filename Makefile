BUILD_DIR = build
RELEASE_DIR = build-release
BENCH_ARGS = --sizes 1,1000,100000 --repeats 7
MEMORY_ARGS = --sizes 1,1000,100000

.PHONY: all configure program run tests benchmark-build benchmarks benchmark-check format clean

all: program

configure:
	cmake -S . -B $(BUILD_DIR) -DBUILD_TESTING=ON

program: configure
	cmake --build $(BUILD_DIR) --target program

run: program
	./$(BUILD_DIR)/program

tests: configure
	cmake --build $(BUILD_DIR)
	ctest --test-dir $(BUILD_DIR) --output-on-failure

benchmark-build:
	cmake -S . -B $(RELEASE_DIR) -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
	cmake --build $(RELEASE_DIR) --target pointer_benchmarks pointer_memory_benchmarks pointer_benchmark_report pointer_benchmark_check

benchmarks: benchmark-build
	mkdir -p results
	./$(RELEASE_DIR)/pointer_benchmarks $(BENCH_ARGS) --output results/timings.csv
	./$(RELEASE_DIR)/pointer_memory_benchmarks $(MEMORY_ARGS) --output results/memory.csv
	./$(RELEASE_DIR)/pointer_benchmark_report --timings results/timings.csv --memory results/memory.csv --output results/report.html

benchmark-check: benchmark-build
	./$(RELEASE_DIR)/pointer_benchmark_check $(RELEASE_DIR)

format:
	clang-format -i include/*.h src/*.cpp tests/*.cpp benchmarks/*.h benchmarks/*.cpp

clean:
	rm -rf $(BUILD_DIR)
