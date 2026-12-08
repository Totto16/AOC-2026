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

static DayResult solve_day06(const tstr* input, const bool is_example, const DayPart part) {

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

	UNUSED(is_example);
	UNUSED(part);

	return result;
}

static const DayStruct day06 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day06,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER(6),
                        .second = DAY_RESULT_NUMBER(-1),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER(1555)},
                         .second = {.has_result = false, .result = DAY_RESULT_NUMBER(-1)}}},
};

REGISTER_AOC_DAY(6, day06)
