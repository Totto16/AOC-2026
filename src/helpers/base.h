#pragma once

#include "./parser.h"
#include "./utils.h"
#include <stdbool.h>
#include <stdint.h>
#include <tstr.h>

#include <tcolored_cio/fprintf.h>

typedef int64_t DayResult;

typedef enum : bool {
	DayPart1 = false,
	DayPart2 = true,
} DayPart;

typedef DayResult (*DaySolveFn)(const tstr* input, const bool is_example, const DayPart part);

typedef enum : uint8_t {
	ExamplesTypeSeparate = 0,
	ExamplesTypeSingle,
} ExamplesType;

typedef struct {
	DayResult expected;
	tstr_static file;
} DayExample;

typedef struct {
	ExamplesType type;
	DayExample first;
	DayExample second;
} DayExamples;

typedef struct {
	// TODO: allow parts to have differnt real inputs
	// TODO: also add expected results for the real parts, as it is a god test for refactorings
	tstr_static input;
	DayExamples examples;
	DaySolveFn solve_fn;
} DayStruct;

bool run_day(const DayStruct* day, size_t day_num);

#define DAYS_IN_AOC 25

extern DayStruct g_days[DAYS_IN_AOC];

#define REGISTER_AOC_DAY(num, value) \
	__attribute__((constructor)) void construtcor_day_##num() { \
		do { \
			if((size_t)(num) >= DAYS_IN_AOC) { \
				ABORT_WITH_MESSAGE("num is too high: %zu\n", (size_t)(num)); \
			} \
			if((num) < 0) { \
				ABORT_WITH_MESSAGE("num is too low: %d\n", (int)(num)); \
			} \
\
			if(g_days[(num)].solve_fn != NULL) { \
				ABORT_WITH_MESSAGE("day %zu already defined\n", (size_t)(num)); \
			} \
\
			g_days[(num)] = (value); \
\
		} while(false); \
	}

bool run_day_by_number(size_t num);

bool can_run_day_by_number(size_t num);

#define ABORT_WITH_MESSAGE(msg, ...) \
	do { \
		tcolored_cio_fprintf( \
		    stderr, COLOR_RED "ABORT" COLOR_CYAN "[%s:%d]" COLOR_YELLOW ": " msg COLOR_RESET, \
		    __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__); \
		exit(1); \
	} while(false)
