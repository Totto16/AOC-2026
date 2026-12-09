#pragma once

#include "./cli.h"
#include "./parser.h"
#include "./utils.h"
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <tstr.h>

#include <tcolored_cio/custom_formatter.h>
#include <tcolored_cio/fprintf.h>

typedef enum : uint8_t {
	DayResultTypeNumber = 0,
	DayResultTypeString,
} DayResultType;

typedef int64_t DayResultNumber;

typedef struct {
	DayResultType type;
	union {
		DayResultNumber number;
		tstr string;
	} data;
} DayResult;

#define DAY_RESULT_NUMBER(num) ((DayResult){.type = DayResultTypeNumber, .data = {.number = (num)}})
#define DAY_RESULT_STRING(str) ((DayResult){.type = DayResultTypeString, .data = {.string = (str)}})

#if defined(__GNUC__) && (!(defined(__clang__)))
	#define DAY_RESULT_NUMBER_CONST(num) \
		{ \
			.type = DayResultTypeNumber, .data = {.number = num } \
		}
	#define DAY_RESULT_STRING_CONST(str) \
		{ \
			.type = DayResultTypeString, .data = {.string = str } \
		}
#else
	#define DAY_RESULT_NUMBER_CONST(str) DAY_RESULT_NUMBER(str)
	#define DAY_RESULT_STRING_CONST(str) DAY_RESULT_STRING(str)
#endif

typedef enum : bool {
	DayPart1 = false,
	DayPart2 = true,
} DayPart;

typedef DayResult (*DaySolveFn)(const tstr* input, const bool is_example, const DayPart part);

typedef enum : uint8_t {
	InputTypeSeparate = 0,
	InputTypeSingle,
} InputType;

typedef struct {
	InputType type;
	tstr_static first;
	tstr_static second;
} DayExampleInputs;

typedef struct {
	InputType type;
	tstr_static first;
	tstr_static second;
} DayInputs;

typedef struct {
	DayResult first;
	DayResult second;
} ExampleResults;

typedef struct {
	DayResult result;
	bool has_result;
} RealResult;

typedef struct {
	RealResult first;
	RealResult second;
} RealResults;

typedef struct {
	ExampleResults example;
	RealResults real;
} DayResults;

typedef struct {
	DayInputs input;
	DayExampleInputs examples;
	DaySolveFn solve_fn;
	DayResults results;
} DayStruct;

bool day_result_eq(const DayResult* result1, const DayResult* result2);

void free_day_result(DayResult* result);

bool run_day(const DayStruct* day, size_t day_num, CliOptions options);

#define DAYS_IN_AOC 25

extern DayStruct g_days[DAYS_IN_AOC]; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

#define REGISTER_AOC_DAY(num, value) \
	static __attribute__((constructor)) void construtcor_day_##num(void) { \
		do { \
			if((size_t)(num) >= DAYS_IN_AOC) { \
				ABORT_WITH_MESSAGE("num is too high: " SIZE_T_FMT "\n", (size_t)(num)); \
			} \
			if((num) < 0) { \
				ABORT_WITH_MESSAGE("num is too low: %d\n", (int)(num)); \
			} \
\
			if(g_days[(num)].solve_fn != NULL) { \
				ABORT_WITH_MESSAGE("day " SIZE_T_FMT " already defined\n", (size_t)(num)); \
			} \
\
			g_days[(num)] = (value); \
\
		} while(false); \
	}

bool run_day_by_number(size_t num, CliOptions options);

bool can_run_day_by_number(size_t num);

#define ABORT_WITH_MESSAGE(msg, ...) \
	do { \
		tcolored_cio_fprintf( \
		    stderr, COLOR_RED "ABORT " COLOR_CYAN "[%s:%d]" COLOR_YELLOW ": " msg COLOR_RESET, \
		    __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__); \
		exit(1); \
	} while(false)

#define UINT64_T_FMT "%" PRIu64

#define INT64_T_FMT "%" PRId64

#define SIZE_T_FMT "%zu"

#define DAY_RESULT_FMT FPRINTF_CUSTOM_FMT

#define DAY_RESULT_NUMBER_FMT INT64_T_FMT

DEFINE_COLOR_CUSTOM_FORMATTER(DayResult);
