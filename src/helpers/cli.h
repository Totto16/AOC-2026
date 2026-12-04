#pragma once

#include <stdint.h>

typedef enum : uint8_t {
	AllParts = 0,
	OnlyPart1,
	OnlyPart2,
} Parts;

typedef struct {
	bool strict;
	bool verbose;
	Parts parts;
} CliOptions;
