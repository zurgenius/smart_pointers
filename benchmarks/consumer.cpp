#include "consumer.h"

static volatile std::uint64_t result_sink = 0;

void consume_result(std::uint64_t value) { result_sink = value; }
