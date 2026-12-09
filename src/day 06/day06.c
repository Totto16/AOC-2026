#include "helpers/base.h"

#include <tmap.h>
#include <tset.h>
#include <tvec.h>

#include <math.h>

typedef struct {
	uint64_t value;
} Light;

#define INITIAL_LIGHT_VALUE (uint64_t)(UINT64_MAX)

#define INITIAL_LIGHT ((Light){.value = INITIAL_LIGHT_VALUE})

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TSET_DEFINE_AND_IMPLEMENT_SET_TYPE(Light, light, LightSetImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

TSET_HASH_FUNC_SIG(Light, light) {
	return TSET_HASH_SCALAR(val.value);
}

TSET_EQ_FUNC_SIG(Light, light) {
	return val1.value == val2.value;
}

typedef TSET_TYPENAME_SET(LightSetImpl) LightSet;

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

#define INITIAL_ARRAY_IDX (size_t)(SIZE_MAX)

typedef struct {
	LightSet edges;
	size_t array_idx;
} LightInfo2;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, LightInfo2, LightMap2Impl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(LightMap2Impl) LightMap2;

static void insert_light_into_array(LightMap* map, Light light1, Light light2) {

	LightInfo new_info = {
	    .edges = TSET_EMPTY(LightSetImpl),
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

	TsetInsertResult insert_result2 = TSET_INSERT(LightSetImpl, &(entry->edges), light2, false);

	if(insert_result2 == TsetInsertResultOk) {
		// noop
	} else if(insert_result2 == TsetInsertResultWouldOverwrite) {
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
	    .edges = TSET_EMPTY(LightSetImpl),
	    .array_idx = INITIAL_ARRAY_IDX,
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

	TsetInsertResult insert_result2 = TSET_INSERT(LightSetImpl, &(entry->edges), light2, false);

	if(insert_result2 == TsetInsertResultOk) {
		// noop
	} else if(insert_result2 == TsetInsertResultWouldOverwrite) {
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

	TSET_TYPENAME_ITER(LightSetImpl)
	iter = TSET_ITER_INIT(LightSetImpl, &(parent->edges));

	TSET_TYPENAME_ENTRY(LightSetImpl) value;

	while(TSET_ITER_NEXT(LightSetImpl, &iter, &value)) {

		LightInfo* info = TMAP_GET_MUT(LightMapImpl, map, value.value);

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

typedef struct {
	Light light;
	LightInfo2* info;
} Node;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(Node)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(Node) NodesArray;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TSET_DEFINE_AND_IMPLEMENT_SET_TYPE(Node, node, NodeSetImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

TSET_HASH_FUNC_SIG(Node, node) {
	return TSET_HASH_SCALAR(val.light.value);
}

TSET_EQ_FUNC_SIG(Node, node) {
	return val1.light.value == val2.light.value;
}

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Node, node, Node, NodeMapImplD6)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(NodeMapImplD6) NodeMap;

TMAP_HASH_FUNC_SIG(Node, node) {
	return TMAP_HASH_SCALAR(key.light.value);
}

TMAP_EQ_FUNC_SIG(Node, node) {
	return key1.light.value == key2.light.value;
}

typedef TSET_TYPENAME_SET(NodeSetImpl) NodeSet;

static void free_node_map(NodeMap* came_from) {
	TMAP_FREE(NodeMapImplD6, came_from);
}

static void free_node_set(NodeSet* visited) {
	TSET_FREE(NodeSetImpl, visited);
}

static void free_nodes_array(NodesArray* queue) {
	TVEC_FREE(Node, queue);
}

static LightInfo2* find_adjacent_corner(LightMap2* map, Light* lights_array, Node parent,
                                        const size_t array_size) {

	// this is a BFS (breath first search)

	// set it to the the top right, so that the recursive algorithm can set the found
	// values more easily, without needing to know the size
	lights_array[array_size - 1] = parent.light;
	parent.info->array_idx = array_size - 1;

	NodesArray queue = TVEC_EMPTY(Node);
	size_t head = 0;

	{
		TvecResult push_res = TVEC_PUSH(Node, &queue, parent);

		if(push_res != TvecResultOk) {
			ABORT_WITH_MESSAGE("array push OOM");
		}
	}

	NodeSet visited = TSET_EMPTY(NodeSetImpl);

	{
		TsetInsertResult insert_result = TSET_INSERT(NodeSetImpl, &visited, parent, false);

		if(insert_result != TsetInsertResultOk) {
			ABORT_WITH_MESSAGE("invalid insert");
		}
	}

	NodeMap came_from = TMAP_EMPTY(NodeMapImplD6);

#define FREE_AT_END() \
	do { \
		free_node_map(&came_from); \
		free_node_set(&visited); \
		free_nodes_array(&queue); \
	} while(false)

	while(head < TVEC_LENGTH(Node, queue)) {

		const Node current = TVEC_AT(Node, queue, head);
		++head;

		const size_t size = TSET_SIZE(LightSetImpl, &(current.info->edges));

		if(size == 2 && current.light.value != parent.light.value) {
			size_t i = 0;

			// we found the corner, set the info and array positions
			lights_array[i] = current.light;
			current.info->array_idx = i;
			++i;

			Node node = current;

			while(true) {

				Node* came_entry = TMAP_GET_MUT(NodeMapImplD6, &came_from, node);

				if(came_entry == NULL) {
					break;
				}

				lights_array[i] = came_entry->light;
				came_entry->info->array_idx = i;

				node = *came_entry;
				++i;
			}

			if(i != array_size) {

				ABORT_WITH_MESSAGE("invalid path to edge");
			}

			FREE_AT_END();
			return current.info;
		}

		TSET_TYPENAME_ITER(LightSetImpl)
		iter = TSET_ITER_INIT(LightSetImpl, &(current.info->edges));

		TSET_TYPENAME_ENTRY(LightSetImpl) value;

		while(TSET_ITER_NEXT(LightSetImpl, &iter, &value)) {

			LightInfo2* child_info = TMAP_GET_MUT(LightMap2Impl, map, value.value);

			if(child_info == NULL) {
				ABORT_WITH_MESSAGE("invalid get of edge");
			}
			const Node child = {.info = child_info, .light = value.value};

			const bool was_visited = TSET_HAS(NodeSetImpl, &visited, child);

			if(was_visited) {
				continue;
			}

			TsetInsertResult insert_result = TSET_INSERT(NodeSetImpl, &visited, child, false);

			if(insert_result != TsetInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			TmapInsertResult insert_result2 =
			    TMAP_INSERT(NodeMapImplD6, &came_from, child, current, false);

			if(insert_result2 != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			TvecResult push_res = TVEC_PUSH(Node, &queue, child);

			if(push_res != TvecResultOk) {
				ABORT_WITH_MESSAGE("array push OOM");
			}
		}
	}

	FREE_AT_END();
	return NULL;
}
#undef FREE_AT_END

static void determine_distance(LightMap* map) {

	size_t corner_count = 0;

	{

		TMAP_TYPENAME_ITER(LightMapImpl)
		iter = TMAP_ITER_INIT(LightMapImpl, map);

		TMAP_TYPENAME_ENTRY(LightMapImpl) value;

		while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

			const size_t size = TSET_SIZE(LightSetImpl, &(value.value.edges));

			if(size == 2) {
				// start with all corners
				LightInfo* corner = TMAP_GET_MUT(LightMapImpl, map, value.key);
				corner->distance = 0;
				recursive_distance_determination_impl(map, corner, 0);
				++corner_count;
			}
		}
	}

	if(corner_count != 4) {
		ABORT_WITH_MESSAGE("couldn't find all corners");
	}
}

typedef struct {
	Light value;
	Distance distance;
	bool found;
} Middle;

static void free_light_set(LightSet* set) {

	TSET_FREE(LightSetImpl, set);
}

static void free_light_info(LightInfo* info) {

	free_light_set(&(info->edges));
}

static void free_light_map(LightMap* map) {

	TMAP_TYPENAME_ITER(LightMapImpl)
	iter = TMAP_ITER_INIT(LightMapImpl, map);

	TMAP_TYPENAME_ENTRY(LightMapImpl) value;

	while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

		free_light_info(&value.value);
	}

	TMAP_FREE(LightMapImpl, map);
}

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

	free_light_map(&map);

	DayResult result = DAY_RESULT_NUMBER(middle.value.value);

	return result;
}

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

#define ID_POSITIONS_SIZE 3

typedef struct {
	Coordinate coordinates[ID_POSITIONS_SIZE];
} IdPositions;

typedef struct {
	Light light;
	LightInfo2* info;
} TempEdge;

static bool helper_is_correct_edge(LightMap2* map, const TempEdge* edge) {

	const LightInfo2* info = TMAP_GET(LightMap2Impl, map, edge->light);

	if(info == NULL) {
		ABORT_WITH_MESSAGE("invalid get of edge");
	}

	size_t unknown_edges = 0;

	TSET_TYPENAME_ITER(LightSetImpl)
	iter = TSET_ITER_INIT(LightSetImpl, &(info->edges));

	TSET_TYPENAME_ENTRY(LightSetImpl) value;

	while(TSET_ITER_NEXT(LightSetImpl, &iter, &value)) {

		LightInfo2* edge_info = TMAP_GET_MUT(LightMap2Impl, map, value.value);

		if(edge_info == NULL) {
			ABORT_WITH_MESSAGE("invalid get of edge");
		}

		//  don't set already set ones
		if(edge_info->array_idx == INITIAL_ARRAY_IDX) {
			unknown_edges++;
		}
	}

	return unknown_edges == 1;
}

typedef enum : uint8_t {
	ArrayTransformNothing = 0,
	ArrayTransform90D,
	ArrayTransform180D,
	ArrayTransform270D,
	ArrayTransformFlipV,
	ArrayTransformFlipH,
	ArrayTransformFlipDiagM,
	ArrayTransformFlipDiagA,
	//
	ArrayTransformFlipMAX
} ArrayTransform;

static Light* transform_array(const Light* source, const size_t array_size,
                              ArrayTransform transform) {

	switch(transform) {
		case ArrayTransformNothing: {
			// no transform
			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			memcpy(copy, source, sizeof(Light) * array_size * array_size);

			return copy;
		}
		case ArrayTransform90D: {
			// rotate by 90°

			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			for(size_t i = 0; i < array_size; ++i) {
				for(size_t j = 0; j < array_size; ++j) {
					copy[(j * array_size) + (array_size - 1 - i)] = source[(i * array_size) + j];
				}
			}

			return copy;
		}
		case ArrayTransform180D: {
			// rotate by 180°

			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			for(size_t i = 0; i < array_size; ++i) {
				for(size_t j = 0; j < array_size; ++j) {
					copy[((array_size - 1 - i) * array_size) + (array_size - 1 - j)] =
					    source[(i * array_size) + j];
				}
			}

			return copy;
		}
		case ArrayTransform270D: {
			// rotate by 270°

			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			for(size_t i = 0; i < array_size; ++i) {
				for(size_t j = 0; j < array_size; ++j) {
					copy[((array_size - 1 - j) * array_size) + i] = source[(i * array_size) + j];
				}
			}

			return copy;
		}
		case ArrayTransformFlipV: {
			// flip vertically (left <-> right)

			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			for(size_t i = 0; i < array_size; ++i) {
				for(size_t j = 0; j < array_size; ++j) {
					copy[(i * array_size) + (array_size - 1 - j)] = source[(i * array_size) + j];
				}
			}

			return copy;
		}
		case ArrayTransformFlipH: {
			// flip horizontally (top <-> bottom)

			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			for(size_t i = 0; i < array_size; ++i) {
				for(size_t j = 0; j < array_size; ++j) {
					copy[((array_size - 1 - i) * array_size) + j] = source[(i * array_size) + j];
				}
			}

			return copy;
		}
		case ArrayTransformFlipDiagM: {
			// flip along main diagonal

			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			for(size_t i = 0; i < array_size; ++i) {
				for(size_t j = 0; j < array_size; ++j) {
					copy[(j * array_size) + j] = source[(i * array_size) + j];
				}
			}

			return copy;
		}
		case ArrayTransformFlipDiagA: {
			// flip along anti diagonal

			Light* copy = malloc(sizeof(Light) * array_size * array_size);

			if(copy == NULL) {
				ABORT_WITH_MESSAGE("OOM");
			}

			for(size_t i = 0; i < array_size; ++i) {
				for(size_t j = 0; j < array_size; ++j) {
					copy[((array_size - 1 - j) * array_size) + (array_size - 1 - i)] =
					    source[(i * array_size) + j];
				}
			}

			return copy;
		}
		default: {
			ABORT_WITH_MESSAGE("implementation error");
		}
	}
}

static Coordinate transform_array_idx(const size_t array_idx, const size_t array_size,
                                      ArrayTransform transform) {
	switch(transform) {
		case ArrayTransformNothing: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return orig;
		}
		case ArrayTransform90D: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return (Coordinate){.x = array_size - 1 - orig.y, .y = orig.x};
		}
		case ArrayTransform180D: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return (Coordinate){.x = array_size - 1 - orig.x, .y = array_size - 1 - orig.y};
		}
		case ArrayTransform270D: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return (Coordinate){.x = orig.y, .y = array_size - 1 - orig.x};
		}
		case ArrayTransformFlipV: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return (Coordinate){.x = array_size - 1 - orig.x, .y = orig.y};
		}
		case ArrayTransformFlipH: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return (Coordinate){.x = orig.x, .y = array_size - 1 - orig.y};
		}
		case ArrayTransformFlipDiagM: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return (Coordinate){.x = orig.y, .y = orig.x};
		}
		case ArrayTransformFlipDiagA: {
			const Coordinate orig = {.x = array_idx % array_size, .y = array_idx / array_size};

			return (Coordinate){.x = array_size - 1 - orig.y, .y = array_size - 1 - orig.x};
		}
		default: {
			ABORT_WITH_MESSAGE("implementation error");
		}
	}
}

static Coordinate determine_coordinates(LightMap2* map, const IdPositions* positions,
                                        Light id_for_coordinates) {

	// we can align the grid semi-correctly without any known positions just based on corners, we
	// search the fastest path from one corner to the next and then we rotate the grid if the
	// positions don't match

	// we allocate a 2d array for the temp grid (wrong orientation, but directions for each node
	// + edge is correct)

	const size_t map_size = TMAP_SIZE(LightMap2Impl, map);

	const size_t array_size = sqrt(map_size);

	if(array_size * array_size != map_size) {
		ABORT_WITH_MESSAGE("not a grid");
	}

	Light* lights_array = malloc(sizeof(Light) * array_size * array_size);

	if(lights_array == NULL) {
		ABORT_WITH_MESSAGE("OOM");
	}

	// could us memset for speed, but maybe the optimizer catches that?
	for(size_t i = 0; i < array_size; ++i) {
		for(size_t j = 0; j < array_size; ++j) {
			lights_array[(i * array_size) + j] = INITIAL_LIGHT;
		}
	}

	{
		// find one corner and then one of the adjacent ones

		TMAP_TYPENAME_ITER(LightMap2Impl)
		iter = TMAP_ITER_INIT(LightMap2Impl, map);

		TMAP_TYPENAME_ENTRY(LightMap2Impl) value;

		while(TMAP_ITER_NEXT(LightMap2Impl, &iter, &value)) {

			const size_t size = TSET_SIZE(LightSetImpl, &(value.value.edges));

			if(size == 2) {
				// got an corner
				LightInfo2* corner = TMAP_GET_MUT(LightMap2Impl, map, value.key);

				Node corner_node = {.light = value.key, .info = corner};

				LightInfo2* corner2 =
				    find_adjacent_corner(map, lights_array, corner_node, array_size);

				if(corner2 == NULL) {
					ABORT_WITH_MESSAGE("couldn't find corner");
				}

				break;
			}
		}
	}

	// now we have one full row, so we iterate every entry in that row and set the not set
	// neighbors yet
	for(size_t i = 1; i < array_size; ++i) {
		for(size_t j = 0; j < array_size; ++j) {

			const Light* old_edge = &(lights_array[((i - 1) * array_size) + j]);
			Light* new_edge = &(lights_array[(i * array_size) + j]);

			const LightInfo2* old_info = TMAP_GET(LightMap2Impl, map, *old_edge);

			if(old_info == NULL) {
				ABORT_WITH_MESSAGE("invalid get of edge");
			}

			TempEdge edges[2] = {};
			size_t edges_count = 0;

			TSET_TYPENAME_ITER(LightSetImpl)
			iter = TSET_ITER_INIT(LightSetImpl, &(old_info->edges));

			TSET_TYPENAME_ENTRY(LightSetImpl) value;

			while(TSET_ITER_NEXT(LightSetImpl, &iter, &value)) {

				LightInfo2* edge_info = TMAP_GET_MUT(LightMap2Impl, map, value.value);

				if(edge_info == NULL) {
					ABORT_WITH_MESSAGE("invalid get of edge");
				}

				//  don't set already set ones
				if(edge_info->array_idx != INITIAL_ARRAY_IDX) {
					continue;
				}

				if(edges_count >= 2) {
					ABORT_WITH_MESSAGE("no more than 2 edges should be unset per array index");
				}

				edges[edges_count] = (TempEdge){.info = edge_info, .light = value.value};
				edges_count++;
			}

			if(edges_count == 0) {
				ABORT_WITH_MESSAGE("at least one edge should be unset per array index");
			} else if(edges_count == 1) {
				// only one edge, so this is the correct one
				*new_edge = edges[0].light;
				edges[0].info->array_idx = (i * array_size) + j;
			} else {

				if(edges_count != 2) {
					ABORT_WITH_MESSAGE("implementation error");
				}
				// check which edge is the correct one

				bool first_correct = helper_is_correct_edge(map, &(edges[0]));

				bool second_correct = helper_is_correct_edge(map, &(edges[1]));

				if(first_correct == second_correct) {
					ABORT_WITH_MESSAGE("implementation error");
				}

				if(first_correct) {
					*new_edge = edges[0].light;
					edges[0].info->array_idx = (i * array_size) + j;
				} else {
					*new_edge = edges[1].light;
					edges[1].info->array_idx = (i * array_size) + j;
				}
			}
		}
	}

	const Light light_positions[ID_POSITIONS_SIZE] = {(Light){.value = 1}, (Light){.value = 2},
	                                                  (Light){.value = 3}};

	// get the original mapped coordinates

	// NOTE: The distance between nodes is just 1, in the explanation it just says it is the same.
	const size_t distance = 1;

	// rotate and flip the array until it is correct

	ArrayTransform transformed = ArrayTransformFlipMAX;

	for(ArrayTransform transform = 0; transform < ArrayTransformFlipMAX; ++transform) {

		Light* transformed_array = transform_array(lights_array, array_size, transform);

		bool ok = true;

		for(size_t j = 0; j < ID_POSITIONS_SIZE; ++j) {
			for(size_t k = 0; k < ID_POSITIONS_SIZE; ++k) {
				if(j == k) {
					continue;
				}

				const Coordinate pos1 = positions->coordinates[j];
				LightInfo2* info1 = TMAP_GET_MUT(LightMap2Impl, map, light_positions[j]);

				if(info1 == NULL) {
					ABORT_WITH_MESSAGE("invalid get of edge");
				}

				if(info1->array_idx == INITIAL_ARRAY_IDX) {
					ABORT_WITH_MESSAGE("implementation error");
				}

				const Coordinate mapped_pos1 =
				    transform_array_idx(info1->array_idx, array_size, transform);

				int64_t diff_x1 = ((int64_t)pos1.x - (int64_t)mapped_pos1.x) / (int64_t)distance;
				int64_t diff_y1 = ((int64_t)pos1.y - (int64_t)mapped_pos1.y) / (int64_t)distance;

				const Coordinate pos2 = positions->coordinates[k];
				LightInfo2* info2 = TMAP_GET_MUT(LightMap2Impl, map, light_positions[k]);

				if(info2 == NULL) {
					ABORT_WITH_MESSAGE("invalid get of edge");
				}

				if(info2->array_idx == INITIAL_ARRAY_IDX) {
					ABORT_WITH_MESSAGE("implementation error");
				}

				const Coordinate mapped_pos2 =
				    transform_array_idx(info2->array_idx, array_size, transform);

				int64_t diff_x2 = ((int64_t)pos2.x - (int64_t)mapped_pos2.x) / (int64_t)distance;
				int64_t diff_y2 = ((int64_t)pos2.y - (int64_t)mapped_pos2.y) / (int64_t)distance;

				if(diff_x1 != diff_x2) {
					ok = false;
					goto break_loops;
				}

				if(diff_y1 != diff_y2) {
					ok = false;
					goto break_loops;
				}
			}
		}

	break_loops:

		if(ok) {
			free(lights_array);
			lights_array = NULL;
			lights_array = transformed_array;
			transformed = transform;
		} else {
			free(transformed_array);
		}
	}

	if(transformed >= ArrayTransformFlipMAX) {

		ABORT_WITH_MESSAGE("implementation error: no valid transformation");
	}

	// determine which real world position the left corner has

	// juts use the first one, we do arithmetic, no graph algorithm for this
	const size_t light_idx = 0;

	LightInfo2* info = TMAP_GET_MUT(LightMap2Impl, map, light_positions[light_idx]);

	if(info == NULL) {
		ABORT_WITH_MESSAGE("invalid get of edge");
	}

	if(info->array_idx == INITIAL_ARRAY_IDX) {
		ABORT_WITH_MESSAGE("implementation error");
	}

	const Coordinate distance_pos = transform_array_idx(info->array_idx, array_size, transformed);

#define CHECKED_SUB(res, a, b) \
	if((b) > (a)) { \
		ABORT_WITH_MESSAGE("implementation error: sub would underflow"); \
	} \
	res = (a) - (b)

	CHECKED_SUB(const size_t corner_x, positions[light_idx].coordinates->x,
	            (distance_pos.x * distance));

	CHECKED_SUB(const size_t corner_y, positions[light_idx].coordinates->y,
	            (distance_pos.y * distance));

	const Coordinate corner_pos = {.x = corner_x, .y = corner_y};

	// get the offset for the final position

	LightInfo2* final_info = TMAP_GET_MUT(LightMap2Impl, map, id_for_coordinates);

	if(final_info == NULL) {
		ABORT_WITH_MESSAGE("invalid get of edge");
	}

	if(final_info->array_idx == INITIAL_ARRAY_IDX) {
		ABORT_WITH_MESSAGE("implementation error");
	}

	const Coordinate final_pos_array =
	    transform_array_idx(final_info->array_idx, array_size, transformed);

	const size_t final_x = corner_pos.x + (final_pos_array.x * distance);

	const size_t final_y = corner_pos.y + (final_pos_array.y * distance);

	const Coordinate final_pos = {.x = final_x, .y = final_y};

	free(lights_array);
	return final_pos;
}

static void free_light_info2(LightInfo2* info) {

	free_light_set(&(info->edges));
}

static void free_light_map2(LightMap2* map) {

	TMAP_TYPENAME_ITER(LightMap2Impl)
	iter = TMAP_ITER_INIT(LightMap2Impl, map);

	TMAP_TYPENAME_ENTRY(LightMap2Impl) value;

	while(TMAP_ITER_NEXT(LightMap2Impl, &iter, &value)) {

		free_light_info2(&value.value);
	}

	TMAP_FREE(LightMap2Impl, map);
}

static DayResult solve_part2(const tstr* input, const bool is_example) {

	IdPositions positions = {};
	Light id_for_coordinates = {};
	if(is_example) {
		// In the above example, if you were to instead place the light with ID 1 at 11,20,
		// place the light with ID 2 at 10,22, and place the light with ID 3 at 12,20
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

	Coordinate position = determine_coordinates(&map, &positions, id_for_coordinates);

	if(position.x == INITIAL_COORDINATE_POS || position.y == INITIAL_COORDINATE_POS) {
		ABORT_WITH_MESSAGE("missing position for node");
	}

	tstr str = tstr_from("");

	TStrResult res = tstr_fmt(&str, SIZE_T_FMT "," SIZE_T_FMT, position.x, position.y);

	if(res != TStrResultOk) {
		ABORT_WITH_MESSAGE("octal string from number error");
	}

	free_light_map2(&map);

	DayResult result = DAY_RESULT_STRING(str);
	return result;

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
                        .first = DAY_RESULT_NUMBER_CONST(6),
                        .second = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("12,22")),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(1555)},
                         .second = {.has_result = true,
                                    .result = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("30,50"))}}},
};

REGISTER_AOC_DAY(6, day06)
