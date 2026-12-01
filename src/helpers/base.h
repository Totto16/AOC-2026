#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <tstr.h>

typedef int64_t DayResult;

typedef DayResult (*DaySolveFn)(const tstr* input, const bool is_example);

typedef enum : uint8_t {
	ExamplesTypeSeparate = 0,
	ExamplesTypeSingle,
} ExamplesType;

typedef struct {
	ExamplesType type;
	tstr_static first;
	tstr_static second;
} DayExamples;

typedef struct {
	tstr_static input;
	DayExamples examples;
	DaySolveFn solve_fn;
} DayStruct;

// TODO: add to global tvec of the days, and that is then scanend by main.c
#define REGISTER_AOC_DAY(num, value)
