BUILD_DIR = build
RELEASE_DIR = build-release

.PHONY: all configure program run tests benchmarks format clean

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

benchmarks:
	cmake -S . -B $(RELEASE_DIR) -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
	cmake --build $(RELEASE_DIR) --target start_benchs
	mkdir -p results
	@set -e; report=$$(mktemp results/report.XXXXXX); \
	trap 'rm -f "$$report"' 0; \
	./$(RELEASE_DIR)/start_benchs > "$$report"; \
	chmod 644 "$$report"; \
	mv "$$report" results/report.html
	@printf '%s\n' "$(CURDIR)/results/report.html"

format:
	clang-format -i include/*.h include/detail/*.tpp src/*.cpp tests/*.h tests/*/*.cpp benchmarks/*.h benchmarks/*.cpp

clean:
	rm -rf $(BUILD_DIR)
