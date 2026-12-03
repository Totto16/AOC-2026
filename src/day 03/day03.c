#include "helpers/base.h"

typedef enum : bool {
	TileGround = false,
	TileTree = true,
} Tile;

static Tile parse_tile_from_char(const char input) {
	switch(input) {
		case '#': {
			return TileTree;
		}
		case '.': {
			return TileGround;
		}
		default: {
			ABORT_WITH_MESSAGE("invalid tile");
		}
	}
}

static DayResult solve_day03(const tstr* input, const bool is_example, const DayPart part) {

	size_t square_size = 0;

	// noo need for a dynamic array
	Tile* tiles = NULL;

	tstr_split_iter split_iter = tstr_split_init(tstr_as_view(input), "\n");

	for(size_t i = 0;; ++i) {
		tstr_view part;

		bool split_succeeded = tstr_split_next(&split_iter, &part);

		if(!split_succeeded) {
			break;
		}

		if(part.len == 0) {
			continue;
		}

		if(tiles == NULL) {
			square_size = part.len;
			tiles = malloc(sizeof(Tile) * square_size * square_size);

			if(square_size == 0) {
				ABORT_WITH_MESSAGE("invalid input");
			}
		}

		if(i >= square_size) {
			ABORT_WITH_MESSAGE("invalid input");
		}

		for(size_t j = 0; j < part.len; ++j) {
			const char character = part.data[j];

			Tile tile = parse_tile_from_char(character);

			if(j >= square_size) {
				ABORT_WITH_MESSAGE("invalid input");
			}

			tiles[(i * square_size) + j] = tile;
		}
	}

	uint64_t sum = 0;

	for(size_t i = 0; i < square_size; ++i) {
		for(size_t j = 0; j < square_size; ++j) {
			const Tile start_tile = tiles[(i * square_size) + j];

			if(start_tile == TileTree) {
				for(size_t next_right = j + 1; next_right < square_size; ++next_right) {
					const size_t distance = next_right - j;

					const Tile next_tile_right = tiles[(i * square_size) + next_right];

					if(next_tile_right == TileTree) {

						const size_t next_down = i + distance;

						if(next_down < square_size) {
							const Tile next_tile_down = tiles[(next_down * square_size) + j];

							if(next_tile_down == TileTree) {

								const Tile next_tile_diag =
								    tiles[(next_down * square_size) + next_right];

								if(next_tile_diag == TileTree) {
									sum++;
								}
							}
						}
					}
				}
			}
		}
	}

	UNUSED(is_example);
	UNUSED(part);

	DayResult result = (DayResult)sum;

	return result;
}

static const DayStruct day03 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day03,
    .results = {.example =
                    {
                        .first = 2,
                        .second = -1,
                    },
                .real = {.first = {.has_result = true, .result = 300},
                         .second = {.has_result = false, .result = -1}}},
};

REGISTER_AOC_DAY(3, day03)
