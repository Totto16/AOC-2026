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

// TODO: add to global tvec of the days, and that is then scanend by main.c
#define REGISTER_AOC_DAY(num, value)
