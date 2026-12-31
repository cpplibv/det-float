// Project: det-float, File: benchmark/benchmark.cpp

#include <det_float/ieee_float_inline_asm.hpp>
#include <det_float/math.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <numbers>
#include <random>
#include <vector>

// Compares the operations of float and std with those of Det Float. Each operation is a lambda of two arguments

namespace {
using fp = det_float::ieee_float_inline_asm;

/// The size of one array. The three arrays of a loop fit in the L1 cache together
constexpr std::size_t array_byte_count = 8 * 1024;
/// 2048 for a class of 4 bytes. With MSVC, the class has 16 bytes
constexpr std::size_t input_count = array_byte_count / sizeof(fp);
/// The passes over the inputs in one timing
constexpr std::size_t pass_count = 24'576 / input_count;
/// The table shows the fastest round, because other programs can only slow a round down
constexpr int round_count = 501;
/// 0, which the compiler cannot know
const volatile float opaque_zero = 0.f;

/// The compiler has to assume that the memory behind the pointer is read and changed here
void escape(const void* pointer) noexcept {
#if defined(__GNUC__) || defined(__clang__)
	asm volatile("" : : "r"(pointer) : "memory");
#else
	static const void* volatile sink;
	sink = pointer;
	std::atomic_signal_fence(std::memory_order_seq_cst);
#endif
}

/// Nanoseconds per operation, where pass runs input_count operations.
/// The first call is not timed, because it brings the inputs into the cache
template <std::invocable Pass>
double time_passes(Pass pass) {
	using clock = std::chrono::steady_clock;

	pass();
	const auto start = clock::now();
	for (std::size_t i = 0; i < pass_count; ++i)
		pass();
	const std::chrono::duration<double, std::nano> duration = clock::now() - start;
	return duration.count() / double(pass_count * input_count);
}

/// Nanoseconds per operation
struct timing {
	double throughput = std::numeric_limits<double>::max();
	double latency = std::numeric_limits<double>::max();
};

/// The size of a memory page, and the distance at which a CPU can mistake a load for one that depends on an earlier store
constexpr std::size_t page_byte_count = 4096;

/// Each array starts on its own page. With other offsets, some loops take several times as long
template <typename T>
struct buffers {
	alignas(page_byte_count) std::array<T, input_count> x;
	alignas(page_byte_count) std::array<T, input_count> y;
	alignas(page_byte_count) std::array<T, input_count> out;
};

/// Keeps the fastest timings of operation in best
template <auto operation, typename T>
void measure(buffers<T>& data, timing& best) {
	const T* x = data.x.data();
	const T* y = data.y.data();
	T* out = data.out.data();

	const double throughput = time_passes([=] {
		escape(x);
		escape(y);
		escape(out);
		for (std::size_t i = 0; i < input_count; ++i)
			out[i] = operation(x[i], y[i]);
	});
	escape(out);

	// Each input depends on the previous result. previous * zero is 0, but the compiler has to compute it,
	// also with fast math, which folds previous - previous
	const T zero = T(float(opaque_zero));
	T previous = x[0];
	const double latency = time_passes([&] {
		for (std::size_t i = 0; i < input_count; ++i)
			previous = operation(x[i] + previous * zero, y[i]);
	});
	const T result = previous;
	escape(&result);

	best.throughput = std::min(best.throughput, throughput);
	best.latency = std::min(best.latency, latency);
}

struct operation_row {
	const char* name;
	/// The inputs are uniformly random in [low, high]
	float low;
	float high;
	void (*measure_float)(buffers<float>&, timing&);
	void (*measure_det_float)(buffers<fp>&, timing&);
	bool is_in_mean;
};

template <auto float_operation, auto det_float_operation = float_operation>
constexpr operation_row row(const char* name, float low, float high, bool is_in_mean = true) {
	// A double overload of std would give a wrong comparison
	static_assert(std::same_as<decltype(float_operation(0.f, 0.f)), float>);
	static_assert(std::same_as<decltype(det_float_operation(fp(), fp())), fp>);
	return {name, low, high, measure<float_operation, float>, measure<det_float_operation, fp>, is_in_mean};
}

constexpr auto std_sin = [](float a, float) { return std::sin(a); };
constexpr auto std_cos = [](float a, float) { return std::cos(a); };
constexpr auto std_tan = [](float a, float) { return std::tan(a); };
constexpr auto det_sin = [](fp a, fp) { return det_float::sin(a); };
constexpr auto det_cos = [](fp a, fp) { return det_float::cos(a); };
constexpr auto det_tan = [](fp a, fp) { return det_float::tan(a); };

constexpr float two_pi = 2 * std::numbers::pi_v<float>;
constexpr float quarter_pi = std::numbers::pi_v<float> / 4;
constexpr float large_angle = 1e5f;

constexpr operation_row operation_rows[] = {
		// The latency chain without an operation
		row<[](auto a, auto) { return a; }>("(empty)", -100.f, 100.f, false),
		row<[](auto a, auto b) { return a + b; }>("+", -100.f, 100.f),
		row<[](auto a, auto b) { return a - b; }>("-", -100.f, 100.f),
		row<[](auto a, auto b) { return a * b; }>("*", -100.f, 100.f),
		row<[](auto a, auto b) { return a / b; }>("/", 1.f, 100.f),
		// Includes the conversion of the bool back to the number type
		row<[](auto a, auto b) { return decltype(a)(float(a < b)); }>("<", -100.f, 100.f),
		row<[](auto a, auto) { return -a; }>("unary -", -100.f, 100.f),
		row<[](float a, float) { return std::abs(a); }, [](fp a, fp) { return det_float::abs(a); }>("abs", -100.f, 100.f),
		row<[](float a, float b) { return std::min(a, b); }, [](fp a, fp b) { return det_float::min(a, b); }>("min", -100.f, 100.f),
		row<[](float a, float b) { return std::max(a, b); }, [](fp a, fp b) { return det_float::max(a, b); }>("max", -100.f, 100.f),
		row<[](float a, float) { return std::floor(a); }, [](fp a, fp) { return det_float::floor(a); }>("floor", -100.f, 100.f),
		row<[](float a, float) { return std::ceil(a); }, [](fp a, fp) { return det_float::ceil(a); }>("ceil", -100.f, 100.f),
		row<[](float a, float) { return std::trunc(a); }, [](fp a, fp) { return det_float::trunc(a); }>("trunc", -100.f, 100.f),
		row<[](float a, float) { return std::round(a); }, [](fp a, fp) { return det_float::round(a); }>("round", -100.f, 100.f),
		row<[](float a, float) { return std::sqrt(a); }, [](fp a, fp) { return det_float::sqrt(a); }>("sqrt", 0.01f, 100.f),
		row<[](float a, float b) { return std::fmod(a, b); }, [](fp a, fp b) { return det_float::fmod(a, b); }>("fmod", 1.f, 100.f),
		row<[](float a, float) { return std::exp(a); }, [](fp a, fp) { return det_float::exp(a); }>("exp", -10.f, 10.f),
		row<[](float a, float) { return std::log(a); }, [](fp a, fp) { return det_float::log(a); }>("log", 0.01f, 100.f),
		row<[](float a, float) { return std::log10(a); }, [](fp a, fp) { return det_float::log10(a); }>("log10", 0.01f, 100.f),
		row<[](float a, float) { return std::asin(a); }, [](fp a, fp) { return det_float::asin(a); }>("asin", -1.f, 1.f),
		row<[](float a, float) { return std::acos(a); }, [](fp a, fp) { return det_float::acos(a); }>("acos", -1.f, 1.f),
		row<[](float a, float) { return std::atan(a); }, [](fp a, fp) { return det_float::atan(a); }>("atan", -10.f, 10.f),
		row<[](float a, float b) { return std::atan2(a, b); }, [](fp a, fp b) { return det_float::atan2(a, b); }>("atan2", -10.f, 10.f),
		row<std_sin, det_sin>("sin", -two_pi, two_pi),
		row<std_cos, det_cos>("cos", -two_pi, two_pi),
		row<std_tan, det_tan>("tan", -two_pi, two_pi),
		// More ranges of the same functions, which the means leave out
		row<std_sin, det_sin>("sin", -quarter_pi, quarter_pi, false),
		row<std_cos, det_cos>("cos", -quarter_pi, quarter_pi, false),
		row<std_tan, det_tan>("tan", -quarter_pi, quarter_pi, false),
		row<std_sin, det_sin>("sin", -large_angle, large_angle, false),
		row<std_cos, det_cos>("cos", -large_angle, large_angle, false),
		row<std_tan, det_tan>("tan", -large_angle, large_angle, false),
};

struct measurement {
	operation_row operation;
	buffers<float> float_data;
	buffers<fp> det_float_data;
	timing float_best;
	timing det_float_best;
};

std::vector<measurement> make_measurements() {
	std::mt19937 generator;
	std::vector<measurement> measurements;
	for (const operation_row& operation : operation_rows) {
		measurement& added = measurements.emplace_back(operation);
		std::uniform_real_distribution<float> distribution(operation.low, operation.high);
		for (std::size_t i = 0; i < input_count; ++i) {
			const float x = distribution(generator);
			const float y = distribution(generator);
			added.float_data.x[i] = x;
			added.float_data.y[i] = y;
			added.det_float_data.x[i] = x;
			added.det_float_data.y[i] = y;
		}
	}
	return measurements;
}

void print_columns(const char* name, const char* range, const timing& float_time, const timing& det_float_time) {
	std::printf("%-9s %-18s %8.3f %9.3f %7.2f   %8.3f %9.3f %7.2f\n", name, range,
			float_time.throughput, det_float_time.throughput, det_float_time.throughput / float_time.throughput,
			float_time.latency, det_float_time.latency, det_float_time.latency / float_time.latency);
}

void print_table(const std::vector<measurement>& measurements) {
	std::printf("%-28s %-28s %s\n", "", "throughput, ns", "latency, ns");
	std::printf("%-9s %-18s %8s %9s %7s   %8s %9s %7s\n", "operation", "range",
			"float", "DetFloat", "ratio", "float", "DetFloat", "ratio");

	// The sums of the logarithms, for the geometric means
	timing float_sum{0, 0};
	timing det_float_sum{0, 0};
	int mean_count = 0;
	for (const measurement& result : measurements) {
		char range[32];
		std::snprintf(range, sizeof(range), "[%.3g, %.3g]", double(result.operation.low), double(result.operation.high));
		print_columns(result.operation.name, range, result.float_best, result.det_float_best);

		if (!result.operation.is_in_mean)
			continue;
		float_sum.throughput += std::log(result.float_best.throughput);
		float_sum.latency += std::log(result.float_best.latency);
		det_float_sum.throughput += std::log(result.det_float_best.throughput);
		det_float_sum.latency += std::log(result.det_float_best.latency);
		++mean_count;
	}

	const auto mean = [mean_count](const timing& sum) {
		return timing{std::exp(sum.throughput / mean_count), std::exp(sum.latency / mean_count)};
	};
	print_columns("geomean", "", mean(float_sum), mean(det_float_sum));
}
} // namespace

int main() {
	std::vector<measurement> measurements = make_measurements();

	// Every round times every operation, so a short disturbance does not hit all rounds of one operation
	for (int round = 0; round < round_count; ++round)
		for (measurement& current : measurements) {
			// The order alternates, so neither side always runs after the other
			const bool is_float_first = round % 2 == 0;
			if (is_float_first)
				current.operation.measure_float(current.float_data, current.float_best);
			current.operation.measure_det_float(current.det_float_data, current.det_float_best);
			if (!is_float_first)
				current.operation.measure_float(current.float_data, current.float_best);
		}

	print_table(measurements);
}
