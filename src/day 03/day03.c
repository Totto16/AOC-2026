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

static uint64_t solve_part1(const size_t square_size, const Tile* const tiles) {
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

	return sum;
}

static uint64_t solve_part2(const size_t square_size, const Tile* const tiles) {
	uint64_t sum = 0;

	for(size_t i = 0; i < square_size; ++i) {
		for(size_t j = 0; j < square_size; ++j) {
			const Tile start_tile = tiles[(i * square_size) + j];

			if(start_tile == TileTree) {

				fprintf(stderr, "1: at tile: %zu %zu\n", i, j);

				for(size_t next_right1 = j + 1; next_right1 < square_size; ++next_right1) {
					const size_t distance_x = next_right1 - j;

					for(size_t next_down1 = i; next_down1 < square_size; ++next_down1) {
						const size_t distance_y = next_down1 - i;

						const Tile next_tile_right_down =
						    tiles[(next_down1 * square_size) + next_right1];

						if(next_tile_right_down == TileTree) {

							fprintf(stderr, "2: at tile: %zu %zu\n", next_down1, next_right1);

							fprintf(stderr, "2: at DIST: %zu %zu\n", distance_x, distance_y);

							const size_t total_distance = distance_x + distance_y;

							// now we need to search all possible combination for that total
							// distance, the third point can be arbitrary sized, the fourth not

							for(size_t dist_search = 0; dist_search < total_distance;
							    ++dist_search) {

								const size_t distance_x_new = dist_search + 1;
								const size_t distance_y_new = total_distance - distance_x_new;

								if(distance_x_new < next_right1) {

									const size_t next_left2 = next_right1 - distance_x_new;

									const size_t next_down2 = next_down1 + distance_y_new;

									if(next_down2 < square_size) {

										const Tile next_tile_left_down =
										    tiles[(next_down2 * square_size) + next_left2];

										if(next_tile_left_down == TileTree) {

											fprintf(stderr, "3: at tile: %zu %zu\n", next_down2,
											        next_left2);

											fprintf(stderr, "3: at DIST: %zu %zu\n", distance_x_new,
											        distance_y_new);

											const size_t next_down3 = i + distance_y_new;

											if(next_down3 < square_size) {

												fprintf(stderr, "3: at dd: %zu \n", next_down3);

												if(distance_x_new <= j) {

													const size_t next_left3 = j - distance_x_new;

													const Tile next_tile_down =
													    tiles[(next_down3 * square_size) +
													          next_left3];

													if(next_tile_down == TileTree) {

														sum++;
													}
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}

	return sum;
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
	if(part == DayPart1) {
		sum = solve_part1(square_size, tiles);
	} else {
		sum = solve_part2(square_size, tiles);
	}

	UNUSED(is_example);
	UNUSED(part);

	free(tiles);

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
                        .second = 196,
                    },
                .real = {.first = {.has_result = true, .result = 300},
                         .second = {.has_result = false, .result = -1}}},
};

REGISTER_AOC_DAY(3, day03)
