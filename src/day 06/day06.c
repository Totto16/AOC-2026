#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

typedef struct {
	uint64_t value;
} Light;

typedef struct {
	bool _unused;
} Monostate;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, Monostate, LightSetImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(LightSetImpl) LightSet;

typedef uint64_t Distance;

#define INITIAL_DISTANCE (uint64_t)(UINT64_MAX)

typedef struct {
	LightSet edges;
	Distance distance;
} LightInfo;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, LightInfo, LightMapImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_HASH_FUNC_SIG(Light, light) {
	return TMAP_HASH_SCALAR(key.value);
}

TMAP_EQ_FUNC_SIG(Light, light) {
	return key1.value == key2.value;
}

typedef TMAP_TYPENAME_MAP(LightMapImpl) LightMap;

typedef struct {
	size_t x;
	size_t y;
} Coordinate;

#define INITIAL_COORDINATE_POS (size_t)(SIZE_MAX)

#define INITIAL_COORDINATE \
	((Coordinate){ \
	    .x = INITIAL_COORDINATE_POS, \
	    .y = INITIAL_COORDINATE_POS, \
	})

typedef struct {
	LightSet edges;
	Coordinate position;
} LightInfo2;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, LightInfo2, LightMap2Impl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(LightMap2Impl) LightMap2;

static void insert_light_into_array(LightMap* map, Light light1, Light light2) {

	LightInfo new_info = {
	    .edges = TMAP_EMPTY(LightSetImpl),
	    .distance = INITIAL_DISTANCE,
	};

	TmapInsertResult insert_result = TMAP_INSERT(LightMapImpl, map, light1, new_info, false);

	if(insert_result == TmapInsertResultOk) {
		// do nothing
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop, we just get the array later
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}

	LightInfo* entry = TMAP_GET_MUT(LightMapImpl, map, light1);

	insert_result = TMAP_INSERT(LightSetImpl, &(entry->edges), light2, (Monostate){}, false);

	if(insert_result == TmapInsertResultOk) {
		// noop
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}
}

static void add_light_pair(LightMap* map, Light light1, Light light2) {

	insert_light_into_array(map, light1, light2);
	insert_light_into_array(map, light2, light1);
}

static void insert_light_into_array2(LightMap2* map, Light light1, Light light2) {

	LightInfo2 new_info = {
	    .edges = TMAP_EMPTY(LightSetImpl),
	    .position = INITIAL_COORDINATE,
	};

	TmapInsertResult insert_result = TMAP_INSERT(LightMap2Impl, map, light1, new_info, false);

	if(insert_result == TmapInsertResultOk) {
		// do nothing
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop, we just get the array later
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}

	LightInfo2* entry = TMAP_GET_MUT(LightMap2Impl, map, light1);

	insert_result = TMAP_INSERT(LightSetImpl, &(entry->edges), light2, (Monostate){}, false);

	if(insert_result == TmapInsertResultOk) {
		// noop
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}
}

static void add_light_pair2(LightMap2* map, Light light1, Light light2) {

	insert_light_into_array2(map, light1, light2);
	insert_light_into_array2(map, light2, light1);
}

typedef struct {
	LightInfo* info[4];
	uint8_t count;
} InfoAcc;

static void recursive_distance_determination_impl(LightMap* map, const LightInfo* parent,
                                                  Distance previous_distance) {

	const Distance new_distance = previous_distance + 1;

	TMAP_TYPENAME_ITER(LightSetImpl)
	iter = TMAP_ITER_INIT(LightSetImpl, &(parent->edges));

	TMAP_TYPENAME_ENTRY(LightSetImpl) value;

	while(TMAP_ITER_NEXT(LightSetImpl, &iter, &value)) {

		LightInfo* info = TMAP_GET_MUT(LightMapImpl, map, value.key);

		if(info == NULL) {
			ABORT_WITH_MESSAGE("invalid get of edge");
		}

		if(info->distance <= new_distance) {
			// no need to recurse into this node, as it already has a better or equal path
		} else {
			info->distance = new_distance;
			recursive_distance_determination_impl(map, info, new_distance);
		}
	}
}

static void determine_distance(LightMap* map) {

	size_t edge_count = 0;

	{

		TMAP_TYPENAME_ITER(LightMapImpl)
		iter = TMAP_ITER_INIT(LightMapImpl, map);

		TMAP_TYPENAME_ENTRY(LightMapImpl) value;

		while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

			const size_t size = TMAP_SIZE(LightSetImpl, &(value.value.edges));

			if(size == 2) {
				// start with all edges
				LightInfo* edge = TMAP_GET_MUT(LightMapImpl, map, value.key);
				edge->distance = 0;
				recursive_distance_determination_impl(map, edge, 0);
				++edge_count;
			}
		}
	}

	if(edge_count != 4) {
		ABORT_WITH_MESSAGE("couldn't find all edges");
	}
}

typedef struct {
	Light value;
	Distance distance;
	bool found;
} Middle;

static DayResult solve_part1(const tstr* input) {
	LightMap map = TMAP_EMPTY(LightMapImpl);

	tstr_split_iter split_iter_newline = tstr_split_init(tstr_as_view(input), "\n");

	while(true) {
		tstr_view line;

		bool split_succeeded = tstr_split_next(&split_iter_newline, &line);

		if(!split_succeeded) {
			break;
		}

		if(line.len == 0) {
			continue;
		}

		tstr_split_result split_res = tstr_split(line, "-");

		if(!split_res.ok) {
			ABORT_WITH_MESSAGE("invalid input");
		}

		uint64_t first_num = 0;
		bool res_ok = tstr_view_to_uint64_t(split_res.first, &first_num);

		if(!res_ok) {
			ABORT_WITH_MESSAGE("number parse error");
		}

		tstr_view next_numbers = split_res.second;

		tstr_split_iter split_iter_comma = tstr_split_init(next_numbers, ",");

		while(true) {
			tstr_view number2;

			bool split_succeeded = tstr_split_next(&split_iter_comma, &number2);

			if(!split_succeeded) {
				break;
			}

			if(number2.len == 0) {
				continue;
			}

			uint64_t second_num = 0;
			bool res_ok = tstr_view_to_uint64_t(number2, &second_num);

			if(!res_ok) {
				ABORT_WITH_MESSAGE("number parse error");
			}

			add_light_pair(&map, (Light){.value = first_num}, (Light){.value = second_num});
		}
	}

	determine_distance(&map);

	Middle middle = {.found = false, .distance = 0, .value = (Light){.value = 0}};

	TMAP_TYPENAME_ITER(LightMapImpl)
	iter = TMAP_ITER_INIT(LightMapImpl, &map);

	TMAP_TYPENAME_ENTRY(LightMapImpl) value;

	while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

		if(value.value.distance == INITIAL_DISTANCE) {
			ABORT_WITH_MESSAGE("missing distance for node");
		}

		if(value.value.distance > middle.distance) {
			middle = (Middle){.found = true, .distance = value.value.distance, .value = value.key};
		}
	}

	if(!middle.found) {
		ABORT_WITH_MESSAGE("no middle found");
	}

	DayResult result = DAY_RESULT_NUMBER(middle.value.value);

	return result;
}

#define ID_POSITIONS_SIZE 3

typedef struct {
	Coordinate coordinates[ID_POSITIONS_SIZE];
} IdPositions;

static void determine_coordinates(LightMap2* map, const IdPositions* positions) {

	// set the know coordinates
	{

		const Light light_positions[ID_POSITIONS_SIZE] = {(Light){.value = 1}, (Light){.value = 2},
		                                                  (Light){.value = 3}};

		TMAP_TYPENAME_ITER(LightMap2Impl)
		iter = TMAP_ITER_INIT(LightMap2Impl, map);

		TMAP_TYPENAME_ENTRY(LightMap2Impl) value;

		while(TMAP_ITER_NEXT(LightMap2Impl, &iter, &value)) {

			for(size_t i = 0; i < ID_POSITIONS_SIZE; ++i) {
				if(value.key.value == light_positions[i].value) {

					LightInfo2* info = TMAP_GET_MUT(LightMap2Impl, map, value.key);

					if(info == NULL) {
						ABORT_WITH_MESSAGE("invalid get of edge");
					}

					info->position = positions->coordinates[i];
				}
			}
		}
	}
}

static DayResult solve_part2(const tstr* input, const bool is_example) {

	IdPositions positions = {};
	Light id_for_coordinates = {};
	if(is_example) {
		// In the above example, if you were to instead place the light with ID 1 at 11,20, place
		// the light with ID 2 at 10,22, and place the light with ID 3 at 12,20
		positions = (IdPositions){.coordinates = {(Coordinate){.x = 11, .y = 20},
		                                          (Coordinate){
		                                              .x = 10,
		                                              .y = 22,
		                                          },
		                                          (Coordinate){.x = 12, .y = 20}}};
		id_for_coordinates = (Light){.value = 7};
	} else {
		// The light with ID 1 goes at coordinates 47,30.
		// The light with ID 2 goes at coordinates 29,59.
		// The light with ID 3 goes at coordinates 56,35.
		positions = (IdPositions){.coordinates = {(Coordinate){.x = 47, .y = 30.},
		                                          (Coordinate){.x = 29, .y = 59},
		                                          (Coordinate){.x = 56, .y = 35}}};
		id_for_coordinates = (Light){.value = 2026};
	}

	// Example rotation (by hand)
	//             4--9--2 <- 10,22
	//             |  |  |
	//   11,20  -> 1--6--5
	//             |  |  |
	//             3--8--7
	//             ^
	//             |
	//             12,20

	// 4--1--3
	// |  |  |
	// 9--6--8
	// |  |  |
	// 2--5--7

	LightMap2 map = TMAP_EMPTY(LightMap2Impl);

	tstr_split_iter split_iter_newline = tstr_split_init(tstr_as_view(input), "\n");

	while(true) {
		tstr_view line;

		bool split_succeeded = tstr_split_next(&split_iter_newline, &line);

		if(!split_succeeded) {
			break;
		}

		if(line.len == 0) {
			continue;
		}

		tstr_split_result split_res = tstr_split(line, "-");

		if(!split_res.ok) {
			ABORT_WITH_MESSAGE("invalid input");
		}

		uint64_t first_num = 0;
		bool res_ok = tstr_view_to_uint64_t(split_res.first, &first_num);

		if(!res_ok) {
			ABORT_WITH_MESSAGE("number parse error");
		}

		tstr_view next_numbers = split_res.second;

		tstr_split_iter split_iter_comma = tstr_split_init(next_numbers, ",");

		while(true) {
			tstr_view number2;

			bool split_succeeded = tstr_split_next(&split_iter_comma, &number2);

			if(!split_succeeded) {
				break;
			}

			if(number2.len == 0) {
				continue;
			}

			uint64_t second_num = 0;
			bool res_ok = tstr_view_to_uint64_t(number2, &second_num);

			if(!res_ok) {
				ABORT_WITH_MESSAGE("number parse error");
			}

			add_light_pair2(&map, (Light){.value = first_num}, (Light){.value = second_num});
		}
	}

	determine_coordinates(&map, &positions);

	TMAP_TYPENAME_ITER(LightMap2Impl)
	iter = TMAP_ITER_INIT(LightMap2Impl, &map);

	TMAP_TYPENAME_ENTRY(LightMap2Impl) value;

	while(TMAP_ITER_NEXT(LightMap2Impl, &iter, &value)) {

		if(value.value.position.x == INITIAL_COORDINATE_POS ||
		   value.value.position.y == INITIAL_COORDINATE_POS) {
			ABORT_WITH_MESSAGE("missing position for node");
		}

		if(value.key.value == id_for_coordinates.value) {

			tstr str = tstr_from("");

			TStrResult res = tstr_fmt(&str, SIZE_T_FMT "," SIZE_T_FMT, value.value.position.x,
			                          value.value.position.y);

			if(res != TStrResultOk) {
				ABORT_WITH_MESSAGE("octal string from number error");
			}

			DayResult result = DAY_RESULT_STRING(str);
			return result;
		}
	}

	ABORT_WITH_MESSAGE("expted node not found");

	//
}

static DayResult solve_day06(const tstr* input, const bool is_example, const DayPart part) {

	if(part == DayPart1) {
		return solve_part1(input);
	}

	return solve_part2(input, is_example);
}

static const DayStruct day06 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSingle,
            .first = TSTR_STATIC_LIT_CONST("example.txt"),
            .second = TSTR_STATIC_LIT_CONST(""),
        },
    .solve_fn = solve_day06,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER(6),
                        .second = DAY_RESULT_STRING(TSTR_LIT("12,22")),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER(1555)},
                         .second = {.has_result = false, .result = DAY_RESULT_NUMBER(-1)}}},
};

REGISTER_AOC_DAY(6, day06)
