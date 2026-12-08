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

typedef struct {
	LightSet edges;
	size_t ring;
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
	    .ring = 0,
	    .edges = TMAP_EMPTY(LightSetImpl),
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

static void recursive_ring_determination_impl(LightMap* map, const LightInfo* parent) {

	fprintf(stderr, "rec in ring: %zu\n", parent->ring);

	const size_t parent_ring = parent->ring;

	if(parent_ring == 0) {
		ABORT_WITH_MESSAGE("invalid recursion step");
	}

	InfoAcc next_infos = {.count = 0, .info = {}};

	TMAP_TYPENAME_ITER(LightSetImpl)
	iter = TMAP_ITER_INIT(LightSetImpl, &(parent->edges));

	TMAP_TYPENAME_ENTRY(LightSetImpl) value;

	while(TMAP_ITER_NEXT(LightSetImpl, &iter, &value)) {

		LightInfo* info = TMAP_GET_MUT(LightMapImpl, map, value.key);

		if(info == NULL) {
			ABORT_WITH_MESSAGE("invalid GET");
		}

		if(info->ring != 0) {
			fprintf(stderr, "already has a ring %zu ring %zu\n", value.key.value, info->ring);
			// no need to do anything, we already vistied all edges from this one
			continue;
		}

		const size_t size = TMAP_SIZE(LightSetImpl, &(info->edges));

		if(size == 2) {
			info->ring = 1;
			fprintf(stderr, "rescursing into edge %zu ring %zu\n", value.key.value, info->ring);
			recursive_ring_determination_impl(map, info);
		} else if(size == 3) {
			fprintf(stderr, "rescursing into edge %zu ring %zu\n", value.key.value, info->ring);
			info->ring = 1;
			recursive_ring_determination_impl(map, info);
		} else if(size == 4) {
			// check all neighbors of this node, if we have info about all, we can determine it,
			// otherwise we skip it, until we have enough info, which should be after the recursion
			// from all neighbors of the parent node finished

			InfoAcc child_info = {.count = 0, .info = {}};

			TMAP_TYPENAME_ITER(LightSetImpl)
			iter2 = TMAP_ITER_INIT(LightSetImpl, &(info->edges));

			TMAP_TYPENAME_ENTRY(LightSetImpl) value2;

			while(TMAP_ITER_NEXT(LightSetImpl, &iter2, &value2)) {

				LightInfo* info2 = TMAP_GET_MUT(LightMapImpl, map, value2.key);

				if(info2 == NULL) {
					ABORT_WITH_MESSAGE("invalid GET");
				}
				if(child_info.count >= 4) {
					ABORT_WITH_MESSAGE("invalid edges count");
				}

				fprintf(stderr, "size 4 info: %zu ring %zu\n", value2.key.value, info2->ring);

				child_info.info[child_info.count] = info2;
				child_info.count++;
			}

			if(child_info.count != 4) {
				ABORT_WITH_MESSAGE("invalid children size");
			}

			size_t zero_count = 0;
			bool have_parent_ring = false;
			size_t parent_ring = 0;
			bool not_enough_info = false;

			for(size_t i = 0; i < 4; ++i) {
				const LightInfo* ch_info = child_info.info[i];
				fprintf(stderr, "RING %zu\n", ch_info->ring);

				if(ch_info->ring == 0) {
					zero_count++;
				} else if(have_parent_ring) {
					if(ch_info->ring != parent_ring) {
						not_enough_info = true;
					}
				} else {
					parent_ring = ch_info->ring;
					have_parent_ring = true;
				}
			}

			if(not_enough_info) {
				if(next_infos.count >= 4) {
					ABORT_WITH_MESSAGE("invalid edges count");
				}

				next_infos.info[next_infos.count] = info;
				next_infos.count++;
			} else if(zero_count <= 2 && have_parent_ring) {
				info->ring = parent_ring + 1;
			} else {

				ABORT_WITH_MESSAGE("TODO: what to do here");
			}

		} else {
			ABORT_WITH_MESSAGE("invalid edges count");
		}
	}

	// TODO: process the rest
}

static void determine_rings(LightMap* map) {

	LightInfo* edge = NULL;

	// get an edge

	{

		TMAP_TYPENAME_ITER(LightMapImpl)
		iter = TMAP_ITER_INIT(LightMapImpl, map);

		TMAP_TYPENAME_ENTRY(LightMapImpl) value;

		while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

			const size_t size = TMAP_SIZE(LightSetImpl, &(value.value.edges));

			if(size == 2) {
				fprintf(stderr, "edge: %zu \n", value.key.value);
				edge = TMAP_GET_MUT(LightMapImpl, map, value.key);
				edge->ring = 1;
				break;
			}
		}
	}

	if(edge == NULL) {
		ABORT_WITH_MESSAGE("couldn't find edge");
	}

	// now visit all edges from an edge and determine it's ring number
	// all nodes on the outer ring have sizes 2 or 3, all other have 4, but we can say if we are
	// on the same or another ring as the parent, by determining all values from neighbors

	fprintf(stderr, "PROCESSING EDGE at ring : %zu\n", edge->ring);

	recursive_ring_determination_impl(map, edge);
}

typedef struct {
	Light value;
	uint64_t ring;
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

	determine_rings(&map);

	Middle middle = {.found = false, .ring = 0, .value = (Light){.value = 0}};

	TMAP_TYPENAME_ITER(LightMapImpl)
	iter = TMAP_ITER_INIT(LightMapImpl, &map);

	TMAP_TYPENAME_ENTRY(LightMapImpl) value;

	while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

		if(value.value.ring == 0) {
			ABORT_WITH_MESSAGE("unclassified node");
		}

		if(value.value.ring > middle.ring) {
			middle = (Middle){.found = true, .ring = value.value.ring, .value = value.key};
		}
	}

	if(!middle.found) {
		ABORT_WITH_MESSAGE("no middle found");
	}

	DayResult result = (DayResult)middle.value.value;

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
                        .first = 6,
                        .second = -1,
                    },
                .real = {.first = {.has_result = false, .result = -1},
                         .second = {.has_result = false, .result = -1}}},
};

REGISTER_AOC_DAY(6, day06)
