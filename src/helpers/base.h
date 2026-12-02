#pragma once

#include "./utils.h"
#include <stdbool.h>
#include <stdint.h>
#include <tstr.h>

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
	tstr_static input;
	DayExamples examples;
	DaySolveFn solve_fn;
} DayStruct;

void run_day(const DayStruct* day);

#define DAYS_IN_AOC 25

extern DayStruct g_days[DAYS_IN_AOC];

#define REGISTER_AOC_DAY(num, value) \
	do { \
		if((num) > g_days) { \
			ABORT_WITH_MESSAGE("num is too high: %zu\n", (num)); \
		} \
		if((num) < 0) { \
			ABORT_WITH_MESSAGE(("num is too low: %d\n", num)); \
		} \
\
		if(g_days[(num)].solve_fn != NULL) { \
			ABORT_WITH_MESSAGE("day %zu already defined\n", (num)); \
		} \
\
		g_days[(num)] = (value); \
\
	} while(false)

void run_day_by_number(size_t num);
