#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

typedef enum : uint8_t {
	LineTypeAbs = 0,
	LineTypeRel,
	LineTypeBtw,
	LineTypeMax,
} LineType;

typedef struct {
	tstr_view name;
} NodeName;

typedef struct {
	NodeName src;
	uint64_t x;
	uint64_t y;
} LineAbs;

typedef struct {
	NodeName src;
	int64_t rel_x;
	int64_t rel_y;
	NodeName rel_to;
} LineRel;

typedef struct {
	NodeName src;
	NodeName dest_start;
	NodeName dest_end;
} LineBtw;

typedef struct {
	LineType type;
	union {
		LineAbs abs;
		LineRel rel;
		LineBtw btw;
	} data;
} Line;

static bool is_valid_number_cont(const char character) {
	return character >= '0' && character <= '9';
}

static bool is_valid_number_start(const char character) {
	if(character >= '0' && character <= '9') {
		return true;
	}

	if(character == '-') {
		return true;
	}

	if(character == '+') {
		return true;
	}

	return false;
}

typedef enum : uint8_t {
	ParseStateInitial = 0,
	ParseStateDetection,
	ParseStateHaveAbs,
	ParseStateHaveRel,
	ParseStateHaveBtw,
} ParseState;

static Line parse_line_from_str(tstr_view input) {

	ParseState state = ParseStateInitial;
	uint8_t sub_state = 0;
	tstr_view acc = (tstr_view){.data = input.data, .len = 0};

	Line result = {.type = LineTypeMax, .data = {}};
	NodeName src = {.name = TSTR_EMPTY_VIEW};

	for(size_t i = 0; i < input.len; ++i) {
		const char character = input.data[i];

		switch(state) {
			case ParseStateInitial: {
				if(character == ' ') {
					src.name = acc;
					acc = (tstr_view){.data = input.data + i, .len = 0};
					state = ParseStateDetection;
				} else {
					acc.len++;
				}
				break;
			}
			case ParseStateDetection: {
				if(acc.len == 0) {
					if(character != 'i') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else if(acc.len == 1) {
					if(character != 's') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else if(acc.len == 2) {
					if(character != ' ') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else {
					if(character == 'a') {
						state = ParseStateHaveAbs;
						result = (Line){
						    .type = LineTypeAbs,
						    .data =
						        {
						            .abs =
						                {
						                    .src = src,
						                    .x = 0,
						                    .y = 0,
						                },
						        },
						};

						// skip to the numbers
						const tstr_view check_pattern = TSTR_VIEW_LIT("at ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
					} else if(character == 'b') {
						state = ParseStateHaveBtw;
						result = (Line){
						    .type = LineTypeBtw,
						    .data =
						        {
						            .btw =
						                {
						                    .src = src,
						                    .dest_start = {.name = TSTR_EMPTY_VIEW},
						                    .dest_end = {.name = TSTR_EMPTY_VIEW},
						                },
						        },
						};

						// skip to the letters
						const tstr_view check_pattern = TSTR_VIEW_LIT("between ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};

					} else if(is_valid_number_start(character)) {
						state = ParseStateHaveRel;
						result = (Line){
						    .type = LineTypeRel,
						    .data =
						        {
						            .rel =
						                {
						                    .src = src,
						                    .rel_x = 0,
						                    .rel_y = 0,
						                    .rel_to = {.name = TSTR_EMPTY_VIEW},
						                },
						        },
						};

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i, .len = 1};
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				}

				break;
			}
			case ParseStateHaveAbs: {
				if(sub_state == 0) {
					if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ',') {

						uint64_t num = 0;
						bool res_ok = tstr_view_to_uint64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get uint64_t from view");
						}

						result.data.abs.x = num;

						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
						sub_state = 1;
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 1) {
					if(is_valid_number_cont(character)) {
						acc.len++;

						if(i + 1 == input.len) {
							uint64_t num = 0;
							bool res_ok = tstr_view_to_uint64_t(acc, &num);

							if(!res_ok) {
								ABORT_WITH_MESSAGE("can't get uint64_t from view:"
								                   "'" TSTR_FMT "'",
								                   TSV_FMT_ARGS(acc));
							}

							result.data.abs.y = num;

							acc = (tstr_view){.data = input.data + i, .len = 0};
							sub_state = 2;
						}
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			case ParseStateHaveRel: {
				if(sub_state == 0) {
					if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ',') {

						int64_t num = 0;
						bool res_ok = tstr_view_to_int64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get int64_t from view:"
							                   "'" TSTR_FMT "'",
							                   TSV_FMT_ARGS(acc));
						}

						result.data.rel.rel_x = num;

						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
						sub_state = 1;
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 1) {
					if(acc.len == 0) {
						if(!is_valid_number_start(character)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}
						acc.len++;
					} else if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ' ') {

						int64_t num = 0;
						bool res_ok = tstr_view_to_int64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get int64_t from view:"
							                   "'" TSTR_FMT "'",
							                   TSV_FMT_ARGS(acc));
						}

						result.data.rel.rel_y = num;

						sub_state = 2;

						// skip to the final letter
						const tstr_view check_pattern = TSTR_VIEW_LIT(" from ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 2) {

					acc.len++;

					if(i + 1 == input.len) {
						result.data.rel.rel_to = (NodeName){.name = acc};

						acc = (tstr_view){.data = input.data + i, .len = 0};
						sub_state = 3;
					}

				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			case ParseStateHaveBtw: {
				if(sub_state == 0) {
					if(character == ' ') {

						result.data.btw.dest_start = (NodeName){.name = acc};

						sub_state = 1;

						// skip to the final letter
						const tstr_view check_pattern = TSTR_VIEW_LIT(" and ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};

					} else {
						acc.len++;
					}
				} else if(sub_state == 1) {

					acc.len++;

					if(i + 1 == input.len) {
						result.data.btw.dest_end = (NodeName){.name = acc};

						acc = (tstr_view){.data = input.data + i, .len = 0};
						sub_state = 2;
					}

				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			default: {
				return (Line){.type = LineTypeMax, .data = {}};
			}
		}
	}

	if(result.type == LineTypeAbs) {
		if(sub_state != 2) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	} else if(result.type == LineTypeRel) {
		if(sub_state != 3) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	} else if(result.type == LineTypeBtw) {
		if(sub_state != 2) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	}

	return result;
}

[[maybe_unused]] static void print_line(FILE* stream, const Line* line) {
	switch(line->type) {
		case LineTypeAbs: {
			const LineAbs* abs = &(line->data.abs);

			fprintf(stream, "abs " TSTR_FMT " " UINT64_T_FMT "," UINT64_T_FMT,
			        TSV_FMT_ARGS(abs->src.name), abs->x, abs->y);

			break;
		}
		case LineTypeRel: {
			const LineRel* rel = &(line->data.rel);

			fprintf(stream, "rel " TSTR_FMT " " INT64_T_FMT "," INT64_T_FMT " to " TSTR_FMT,
			        TSV_FMT_ARGS(rel->src.name), rel->rel_x, rel->rel_y,
			        TSV_FMT_ARGS(rel->rel_to.name));

			break;
		}
		case LineTypeBtw: {
			const LineBtw* btw = &(line->data.btw);

			fprintf(stream, "btw " TSTR_FMT " -> " TSTR_FMT " and " TSTR_FMT,
			        TSV_FMT_ARGS(btw->src.name), TSV_FMT_ARGS(btw->dest_start.name),
			        TSV_FMT_ARGS(btw->dest_end.name));

			break;
		}

		default: {
			ABORT_WITH_MESSAGE("invalid line type");
		}
	}
}

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(Line)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(Line) LineArray;

typedef struct {
	size_t idx;
} LineIdx;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(LineIdx)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(LineIdx) LineIdxArray;

typedef int64_t CoordinatePoint;

typedef struct {
	CoordinatePoint x;
	CoordinatePoint y;
} Position;

typedef struct {
	Position pos;
} NodeInfo;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(NodeName, node_name, NodeInfo, NodeMapImplD7)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_HASH_FUNC_SIG(NodeName, node_name) {
	return TMAP_HASH_BYTES(key.name.data, key.name.len);
}

TMAP_EQ_FUNC_SIG(NodeName, node_name) {
	return tstr_view_eq_view(key1.name, key2.name);
}
typedef TMAP_TYPENAME_MAP(NodeMapImplD7) NodeMap;

static inline CoordinatePoint add_relative_coords(const CoordinatePoint src,
                                                  const CoordinatePoint rel) {
	return src + rel;
}

static inline CoordinatePoint sub_relative_coords(const CoordinatePoint src,
                                                  const CoordinatePoint rel) {
	return src - rel;
}

static inline CoordinatePoint get_halfpoint(const CoordinatePoint start, const CoordinatePoint end,
                                            bool* ok) {

	// NOTE: the truncation, when the sum is not a multiple of 2 is intended

	if((start + end) % 2 != 0) {
		*ok = false;
		return (start + end) / 2;
		ABORT_WITH_MESSAGE("invalid numbers");
	}

	*ok = true;
	return (start + end) / 2;
}

static inline CoordinatePoint get_halfpoint_reversed(const CoordinatePoint start,
                                                     const CoordinatePoint end) {

	// NOTE: the truncation, when the sum is not a multiple of 2 is intended
	return (2 * start) - end;
}

static bool try_resolve_line(NodeMap* map, const Line* line);

static bool try_resolve_line_part2(NodeMap* map, const Line* line) {
	bool part1_resolved = try_resolve_line(map, line);

	if(part1_resolved) {
		return part1_resolved;
	}

	switch(line->type) {
		case LineTypeAbs: {
			ABORT_WITH_MESSAGE("an abs line should never end here");
		}
		case LineTypeRel: {
			const LineRel* rel = &(line->data.rel);

			// if the source node has already and entry, reformulate this and then solve it

			const NodeInfo* src_entry = TMAP_GET(NodeMapImplD7, map, rel->src);

			if(src_entry == NULL) {
				return false;
			}

			// original equation:
			// src = dest + rel
			// => dest = src - rel

			const CoordinatePoint pos_x = sub_relative_coords(src_entry->pos.x, rel->rel_x);

			const CoordinatePoint pos_y = sub_relative_coords(src_entry->pos.y, rel->rel_y);

			NodeInfo info = {.pos = {
			                     .x = pos_x,
			                     .y = pos_y,
			                 }};

			fprintf(stderr, "REL: resolved: %zu %zu\n", pos_x, pos_y);

			TmapInsertResult insert_result =
			    TMAP_INSERT(NodeMapImplD7, map, rel->rel_to, info, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			return true;
		}
		case LineTypeBtw: {
			const LineBtw* btw = &(line->data.btw);

			// if tow of the involved nodes have already and entry, reformulate this and then solve
			// it

			const NodeInfo* src_entry = TMAP_GET(NodeMapImplD7, map, btw->src);

			if(src_entry == NULL) {
				return false;
			}

			const NodeInfo* start_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_start);

			const NodeInfo* end_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_end);

			if(start_entry == NULL && end_entry == NULL) {
				return false;
			}

			if(start_entry != NULL && end_entry != NULL) {
				ABORT_WITH_MESSAGE("should be unreachable");
			}

			if(start_entry != NULL) {

				// original equation:
				// src = (start + end) / 2
				// => end =  (2 * src) - start

				const CoordinatePoint pos_x =
				    get_halfpoint_reversed(src_entry->pos.x, start_entry->pos.x);

				const CoordinatePoint pos_y =
				    get_halfpoint_reversed(src_entry->pos.y, start_entry->pos.y);

				NodeInfo info = {.pos = {
				                     .x = pos_x,
				                     .y = pos_y,
				                 }};

				fprintf(stderr, "BTW: resolved: %zu %zu\n", pos_x, pos_y);

				TmapInsertResult insert_result =
				    TMAP_INSERT(NodeMapImplD7, map, btw->dest_end, info, false);

				if(insert_result != TmapInsertResultOk) {
					ABORT_WITH_MESSAGE("invalid insert");
				}

				return true;
			} else {

				// original equation:
				// src = (start + end) / 2
				// => start =  (2 * src) - end

				const CoordinatePoint pos_x =
				    get_halfpoint_reversed(src_entry->pos.x, end_entry->pos.x);

				const CoordinatePoint pos_y =
				    get_halfpoint_reversed(src_entry->pos.y, end_entry->pos.y);

				NodeInfo info = {.pos = {
				                     .x = pos_x,
				                     .y = pos_y,
				                 }};

				fprintf(stderr, "BTW: resolved: %zu %zu\n", pos_x, pos_y);

				TmapInsertResult insert_result =
				    TMAP_INSERT(NodeMapImplD7, map, btw->dest_start, info, false);

				if(insert_result != TmapInsertResultOk) {
					ABORT_WITH_MESSAGE("invalid insert");
				}

				return true;
			}
		}

		default: {
			ABORT_WITH_MESSAGE("invalid line type");
		}
	}
}

#ifdef _AOC_2026_DAY_07_HAVE_Z3

	#include <z3.h>

typedef struct {
	tstr str;
	Z3_ast ast;
	Z3_symbol symbol;
} Z3SymbolInfo;

typedef struct {
	Z3SymbolInfo x;
	Z3SymbolInfo y;
} Z3SymbolsInfo;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(NodeName, node_name, Z3SymbolsInfo, Z3SymbolMapImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(Z3SymbolMapImpl) Z3SymbolMap;

static const Z3SymbolsInfo* get_node_symbol_for(Z3SymbolMap* map, const Z3_sort* int_sort,
                                                Z3_context* ctx, const NodeName* name) {

	const Z3SymbolsInfo* entry = TMAP_GET(Z3SymbolMapImpl, map, *name);

	if(entry != NULL) {
		return entry;
	}

	Z3SymbolsInfo info = {};

	{

		tstr value_x = tstr_from("");

		TStrResult result = tstr_fmt(&value_x, TSTR_FMT "__impl__x", TSV_FMT_ARGS(name->name));

		if(result != TStrResultOk) {
			ABORT_WITH_MESSAGE("OOM");
		}

		Z3_symbol symbol = Z3_mk_string_symbol(*ctx, tstr_cstr(&value_x));

		Z3_ast ast = Z3_mk_const(*ctx, symbol, *int_sort);

		info.x = (Z3SymbolInfo){.str = value_x, .symbol = symbol, .ast = ast};
	}

	{

		tstr value = tstr_from("");

		TStrResult result = tstr_fmt(&value, TSTR_FMT "__impl__y", TSV_FMT_ARGS(name->name));

		if(result != TStrResultOk) {
			ABORT_WITH_MESSAGE("OOM");
		}

		Z3_symbol symbol = Z3_mk_string_symbol(*ctx, tstr_cstr(&value));

		Z3_ast ast = Z3_mk_const(*ctx, symbol, *int_sort);

		info.y = (Z3SymbolInfo){.str = value, .symbol = symbol, .ast = ast};
	}

	TmapInsertResult insert_result = TMAP_INSERT(Z3SymbolMapImpl, map, *name, info, false);

	if(insert_result != TmapInsertResultOk) {
		ABORT_WITH_MESSAGE("invalid insert");
	}

	const Z3SymbolsInfo* entry2 = TMAP_GET(Z3SymbolMapImpl, map, *name);

	if(entry2 == NULL) {
		ABORT_WITH_MESSAGE("invalid insert");
	}

	return entry2;
}

static void add_value_for_symbols(NodeMap* map, Z3_context* ctx, Z3_model* model,
                                  const NodeName* name, const Z3SymbolsInfo* symbols) {

	Z3_ast value_x;
	CoordinatePoint pos_x;
	if(!Z3_model_eval(*ctx, *model, symbols->x.ast, true, &value_x)) {
		ABORT_WITH_MESSAGE("Z3 doesn't know value of a variable");
	}

	#ifdef _Z3_USE_REALS

	if(!Z3_get_numeral_int64(*ctx, value_x, &pos_x)) {
		ABORT_WITH_MESSAGE("a Z3 variable can not be converted to int64_t");
	}

	#else
	double d_x = Z3_get_numeral_double(*ctx, value_x);

	pos_x = (CoordinatePoint)d_x;

	#endif

	Z3_ast value_y;
	CoordinatePoint pos_y;
	if(!Z3_model_eval(*ctx, *model, symbols->y.ast, true, &value_y)) {
		ABORT_WITH_MESSAGE("Z3 doesn't know value of a variable");
	}

	#ifdef _Z3_USE_REALS

	if(!Z3_get_numeral_int64(*ctx, value_x, &pos_y)) {
		ABORT_WITH_MESSAGE("a Z3 variable can not be converted to int64_t");
	}

	#else
	double d_y = Z3_get_numeral_double(*ctx, value_y);

	pos_y = (CoordinatePoint)d_y;

	#endif

	NodeInfo info = {.pos = {
	                     .x = pos_x,
	                     .y = pos_y,
	                 }};

	TmapInsertResult insert_result = TMAP_INSERT(NodeMapImplD7, map, *name, info, false);

	if(insert_result == TmapInsertResultOk) {
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// check if the resolved pos is the same as the one from us

		const NodeInfo* entry = TMAP_GET(NodeMapImplD7, map, *name);

		if(entry == NULL) {
			ABORT_WITH_MESSAGE("invalid GET, even if we would overwrite");
		}
		if(entry->pos.x != info.pos.x) {
			ABORT_WITH_MESSAGE("custom and Z3 solver disagree on values");
		}

		if(entry->pos.y != info.pos.y) {
			ABORT_WITH_MESSAGE("custom and Z3 solver disagree on values");
		}

	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}
}

[[maybe_unused]] static Z3_ast Z3_mk_div_by_two_impl(Z3_context* ctx, const Z3_sort* int_sort,
                                                     const Z3_ast* arg) {
	Z3_ast zero = Z3_mk_int64(*ctx, 0, *int_sort);
	Z3_ast two = Z3_mk_int64(*ctx, 2, *int_sort);

	Z3_ast neg_x = Z3_mk_unary_minus(*ctx, *arg);

	Z3_ast positive_div = Z3_mk_div(*ctx, *arg, two);
	Z3_ast negative_div = Z3_mk_unary_minus(*ctx, Z3_mk_div(*ctx, neg_x, two));

	Z3_ast result = Z3_mk_ite(*ctx, Z3_mk_ge(*ctx, *arg, zero), positive_div, negative_div);

	return result;
}

	#define _Z3_USE_REALS

static void try_solving_with_z3(NodeMap* map, LineIdxArray* to_process, const LineArray* lines) {

	// 1. Create Z3 context
	Z3_config cfg = Z3_mk_config();
	Z3_context ctx = Z3_mk_context(cfg);
	Z3_del_config(cfg);

	// 2. Create solver
	Z3_solver solver = Z3_mk_solver(ctx);
	Z3_solver_inc_ref(ctx, solver);

	// 3. Declare integer variables
	#ifdef _Z3_USE_REALS
	Z3_sort int_sort = Z3_mk_real_sort(ctx);
	#else
	Z3_sort int_sort = Z3_mk_int_sort(ctx);
	#endif

	Z3SymbolMap z3_symbols = TMAP_EMPTY(Z3SymbolMapImpl);

	// setup the whole system

	// set the known positions

	TMAP_TYPENAME_ITER(NodeMapImplD7)
	iter = TMAP_ITER_INIT(NodeMapImplD7, map);

	TMAP_TYPENAME_ENTRY(NodeMapImplD7) value;

	while(TMAP_ITER_NEXT(NodeMapImplD7, &iter, &value)) {

		const Z3SymbolsInfo* node_symbols =
		    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &value.key);

		Z3_ast pos_x = Z3_mk_int64(ctx, value.value.pos.x, int_sort);
		Z3_ast x_res = Z3_mk_eq(ctx, node_symbols->x.ast, pos_x);

		Z3_solver_assert(ctx, solver, x_res);

		Z3_ast pos_y = Z3_mk_int64(ctx, value.value.pos.y, int_sort);
		Z3_ast y_res = Z3_mk_eq(ctx, node_symbols->y.ast, pos_y);

		Z3_solver_assert(ctx, solver, y_res);
	}

	// set the unknown positions

	for(size_t i = 0; i < TVEC_LENGTH(LineIdx, *to_process); ++i) {

		const LineIdx idx = TVEC_AT(LineIdx, *to_process, i);

		const Line line = TVEC_AT(Line, *lines, idx.idx);

		switch(line.type) {
			case LineTypeAbs: {
				ABORT_WITH_MESSAGE("an abs line should never end here");
			}
			case LineTypeRel: {
				const LineRel* rel = &(line.data.rel);

				const Z3SymbolsInfo* src_symbols =
				    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(rel->src));

				const Z3SymbolsInfo* dest_symbols =
				    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(rel->rel_to));

				// src = dest + rel

				{
					Z3_ast rel_x = Z3_mk_int64(ctx, rel->rel_x, int_sort);

					Z3_ast args_x[] = {dest_symbols->x.ast, rel_x};
					Z3_ast sum_x = Z3_mk_add(ctx, 2, args_x);

					Z3_ast x_res = Z3_mk_eq(ctx, src_symbols->x.ast, sum_x);

					Z3_solver_assert(ctx, solver, x_res);
				}

				{
					Z3_ast rel_y = Z3_mk_int64(ctx, rel->rel_y, int_sort);

					Z3_ast args_y[] = {dest_symbols->y.ast, rel_y};
					Z3_ast sum_y = Z3_mk_add(ctx, 2, args_y);

					Z3_ast y_res = Z3_mk_eq(ctx, src_symbols->y.ast, sum_y);

					Z3_solver_assert(ctx, solver, y_res);
				}

				break;
			}
			case LineTypeBtw: {
				const LineBtw* btw = &(line.data.btw);

				const Z3SymbolsInfo* src_symbols =
				    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(btw->src));

				const Z3SymbolsInfo* dest_start_symbols =
				    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(btw->dest_start));

				const Z3SymbolsInfo* dest_end_symbols =
				    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(btw->dest_end));

				const uint8_t Z3_CONSTRAINTS_BETWEEN = 0;
				// src = (start + end) / 2

				if(Z3_CONSTRAINTS_BETWEEN == 0) {

					{
						Z3_ast args_x[] = {dest_start_symbols->x.ast, dest_end_symbols->x.ast};
						Z3_ast sum_x = Z3_mk_add(ctx, 2, args_x);

						Z3_ast two_x = Z3_mk_int64(ctx, 2, int_sort);

						// Note this has the expected rounding behaviour as it operates on ints and
						// not reals!
						Z3_ast div_x = Z3_mk_div(ctx, sum_x, two_x);

						Z3_ast x_res = Z3_mk_eq(ctx, src_symbols->x.ast, div_x);

						Z3_solver_assert(ctx, solver, x_res);
					}

					{
						Z3_ast args_y[] = {dest_start_symbols->y.ast, dest_end_symbols->y.ast};
						Z3_ast sum_y = Z3_mk_add(ctx, 2, args_y);

						Z3_ast two_y = Z3_mk_int64(ctx, 2, int_sort);

						// Note this has the expected rounding behaviour as it operates on ints and
						// not reals!

						Z3_ast div_y = Z3_mk_div(ctx, sum_y, two_y);

						Z3_ast y_res = Z3_mk_eq(ctx, src_symbols->y.ast, div_y);

						Z3_solver_assert(ctx, solver, y_res);
					}

				} else if(Z3_CONSTRAINTS_BETWEEN == 1) {
					// but we encode it as
					// src * 2 = start + end so that we don't have any division

					{

						Z3_ast args_x[] = {dest_start_symbols->x.ast, dest_end_symbols->x.ast};
						Z3_ast sum_x = Z3_mk_add(ctx, 2, args_x);

						Z3_ast two_x = Z3_mk_int64(ctx, 2, int_sort);
						Z3_ast zero_x = Z3_mk_int64(ctx, 0, int_sort);

						Z3_ast mod_x = Z3_mk_mod(ctx, sum_x, two_x);
						Z3_ast even_x = Z3_mk_eq(ctx, mod_x, zero_x);

						Z3_ast div_x = Z3_mk_div(ctx, sum_x, two_x);

						Z3_ast x_res = Z3_mk_eq(ctx, src_symbols->x.ast, div_x);

						//

						Z3_ast args_y[] = {dest_start_symbols->y.ast, dest_end_symbols->y.ast};
						Z3_ast sum_y = Z3_mk_add(ctx, 2, args_y);

						Z3_ast two_y = Z3_mk_int64(ctx, 2, int_sort);
						Z3_ast zero_y = Z3_mk_int64(ctx, 0, int_sort);

						Z3_ast mod_y = Z3_mk_mod(ctx, sum_y, two_y);
						Z3_ast even_y = Z3_mk_eq(ctx, mod_y, zero_y);

						Z3_ast div_y = Z3_mk_div(ctx, sum_y, two_y);

						Z3_ast y_res = Z3_mk_eq(ctx, src_symbols->y.ast, div_y);

						//

						Z3_ast e_args[] = {even_x, even_y};
						Z3_ast even_both = Z3_mk_and(ctx, 2, e_args);

						Z3_ast c_args[] = {x_res, y_res};
						Z3_ast both_constraints = Z3_mk_and(ctx, 2, c_args);

						Z3_ast use_if = Z3_mk_implies(ctx, even_both, both_constraints);

						Z3_solver_assert(ctx, solver, use_if);
					}

				} else if(Z3_CONSTRAINTS_BETWEEN == 2) {

					{
						Z3_ast args_x[] = {dest_start_symbols->x.ast, dest_end_symbols->x.ast};
						Z3_ast sum_x = Z3_mk_add(ctx, 2, args_x);

						Z3_ast two_x = Z3_mk_int64(ctx, 2, int_sort);

						Z3_ast p_args_x[] = {src_symbols->x.ast, two_x};
						Z3_ast prod_x = Z3_mk_mul(ctx, 2, p_args_x);

						Z3_ast x_res = Z3_mk_eq(ctx, prod_x, sum_x);

						Z3_solver_assert(ctx, solver, x_res);
					}
					{
						Z3_ast args_y[] = {dest_start_symbols->y.ast, dest_end_symbols->y.ast};
						Z3_ast sum_y = Z3_mk_add(ctx, 2, args_y);

						Z3_ast two_y = Z3_mk_int64(ctx, 2, int_sort);

						Z3_ast p_args_y[] = {src_symbols->y.ast, two_y};
						Z3_ast prod_y = Z3_mk_mul(ctx, 2, p_args_y);

						Z3_ast y_res = Z3_mk_eq(ctx, prod_y, sum_y);

						Z3_solver_assert(ctx, solver, y_res);
					}

				} else if(Z3_CONSTRAINTS_BETWEEN == 3) {

					// but we encode it as
					// (start + end) % 2 == 0 => src * 2 = start + end so that we don't have any
					// division

					{

						Z3_ast args_x[] = {dest_start_symbols->x.ast, dest_end_symbols->x.ast};
						Z3_ast sum_x = Z3_mk_add(ctx, 2, args_x);

						Z3_ast two_x = Z3_mk_int64(ctx, 2, int_sort);
						Z3_ast zero_x = Z3_mk_int64(ctx, 0, int_sort);

						Z3_ast mod_x = Z3_mk_mod(ctx, sum_x, two_x);
						Z3_ast even_x = Z3_mk_eq(ctx, mod_x, zero_x);

						Z3_ast p_args_x[] = {src_symbols->x.ast, two_x};
						Z3_ast prod_x = Z3_mk_mul(ctx, 2, p_args_x);

						Z3_ast x_res = Z3_mk_eq(ctx, prod_x, sum_x);

						//

						Z3_ast args_y[] = {dest_start_symbols->y.ast, dest_end_symbols->y.ast};
						Z3_ast sum_y = Z3_mk_add(ctx, 2, args_y);

						Z3_ast two_y = Z3_mk_int64(ctx, 2, int_sort);
						Z3_ast zero_y = Z3_mk_int64(ctx, 0, int_sort);

						Z3_ast mod_y = Z3_mk_mod(ctx, sum_y, two_y);
						Z3_ast even_y = Z3_mk_eq(ctx, mod_y, zero_y);

						Z3_ast p_args_y[] = {src_symbols->y.ast, two_y};
						Z3_ast prod_y = Z3_mk_mul(ctx, 2, p_args_y);

						Z3_ast y_res = Z3_mk_eq(ctx, prod_y, sum_y);

						//

						Z3_ast e_args[] = {even_x, even_y};
						Z3_ast even_both = Z3_mk_and(ctx, 2, e_args);

						Z3_ast c_args[] = {x_res, y_res};
						Z3_ast both_constraints = Z3_mk_and(ctx, 2, c_args);

						Z3_ast use_if = Z3_mk_implies(ctx, even_both, both_constraints);

						Z3_solver_assert(ctx, solver, use_if);
					}

				} else if(Z3_CONSTRAINTS_BETWEEN == 4) {

					{
						Z3_ast args_x[] = {dest_start_symbols->x.ast, dest_end_symbols->x.ast};
						Z3_ast sum_x = Z3_mk_add(ctx, 2, args_x);

						Z3_ast div_x = Z3_mk_div_by_two_impl(&ctx, &int_sort, &sum_x);

						Z3_ast x_res = Z3_mk_eq(ctx, src_symbols->x.ast, div_x);

						Z3_solver_assert(ctx, solver, x_res);
					}

					{
						Z3_ast args_y[] = {dest_start_symbols->y.ast, dest_end_symbols->y.ast};
						Z3_ast sum_y = Z3_mk_add(ctx, 2, args_y);

						Z3_ast div_y = Z3_mk_div_by_two_impl(&ctx, &int_sort, &sum_y);

						Z3_ast y_res = Z3_mk_eq(ctx, src_symbols->y.ast, div_y);

						Z3_solver_assert(ctx, solver, y_res);
					}

				} else if(Z3_CONSTRAINTS_BETWEEN == 5) {

					Z3_ast args_x[] = {dest_start_symbols->x.ast, dest_end_symbols->x.ast};
					Z3_ast sum_x = Z3_mk_add(ctx, 2, args_x);

					Z3_ast two_x = Z3_mk_int64(ctx, 2, int_sort);

					// Note this has the expected rounding behaviour as it operates on ints and
					// not reals!
					Z3_ast div_x = Z3_mk_div(ctx, sum_x, two_x);

					Z3_ast x_res = Z3_mk_eq(ctx, src_symbols->x.ast, div_x);

					Z3_solver_assert(ctx, solver, x_res);

					Z3_ast args_y[] = {dest_start_symbols->y.ast, dest_end_symbols->y.ast};
					Z3_ast sum_y = Z3_mk_add(ctx, 2, args_y);

					Z3_ast two_y = Z3_mk_int64(ctx, 2, int_sort);

					// Note this has the expected rounding behaviour as it operates on ints and
					// not reals!

					Z3_ast div_y = Z3_mk_div(ctx, sum_y, two_y);

					Z3_ast y_res = Z3_mk_eq(ctx, src_symbols->y.ast, div_y);

					Z3_solver_assert(ctx, solver, y_res);

					// additionally assert that they use both the same truncating!

					Z3_ast mul_args_x[] = {sum_x, two_x};
					Z3_ast mul_x = Z3_mk_mul(ctx, 2, mul_args_x);
					Z3_ast sub_args_x[] = {mul_x, div_x};
					Z3_ast diff_div_x = Z3_mk_sub(ctx, 2, sub_args_x);

					Z3_ast mul_args_y[] = {sum_y, two_y};
					Z3_ast mul_y = Z3_mk_mul(ctx, 2, mul_args_y);
					Z3_ast sub_args_y[] = {mul_y, div_y};
					Z3_ast diff_div_y = Z3_mk_sub(ctx, 2, sub_args_y);

					Z3_ast same_div_diff_res = Z3_mk_eq(ctx, diff_div_x, diff_div_y);

					Z3_solver_assert(ctx, solver, same_div_diff_res);

				} else {
					ABORT_WITH_MESSAGE("implementation error");
				}

				break;
			}

			default: {
				ABORT_WITH_MESSAGE("invalid line type");
			}
		}
	}

	Z3_solver_inc_ref(ctx, solver);
	fprintf(stderr, "SOLVER:\n%s\n", Z3_solver_to_string(ctx, solver));

	// 6. Check satisfiability
	Z3_solver_inc_ref(ctx, solver);
	Z3_lbool result = Z3_solver_check(ctx, solver);

	if(result == Z3_L_TRUE) {
		// 7. Retrieve model
		Z3_model model = Z3_solver_get_model(ctx, solver);
		Z3_model_inc_ref(ctx, model);

		fprintf(stderr, "MODEL:\n%s\n", Z3_model_to_string(ctx, model));

		// check if we have another solution
		{

			Z3_model_inc_ref(ctx, model);

			NodeName final_node = (NodeName){.name = TSTR_VIEW_LIT("X")};

			const Z3SymbolsInfo* final_symbols =
			    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &final_node);

			{ // Evaluate x
				Z3_ast value_x;
				Z3_model_eval(ctx, model, final_symbols->x.ast, true, &value_x);

				// Block this value: x != value
				Z3_ast block_x = Z3_mk_not(ctx, Z3_mk_eq(ctx, final_symbols->x.ast, value_x));

				// Add blocking constraint
				Z3_solver_assert(ctx, solver, block_x);
			}

			{ // Evaluate y
				Z3_ast value_y;
				Z3_model_eval(ctx, model, final_symbols->y.ast, true, &value_y);

				// Block this value: y != value
				Z3_ast block_y = Z3_mk_not(ctx, Z3_mk_eq(ctx, final_symbols->y.ast, value_y));

				// Add blocking constraint
				Z3_solver_assert(ctx, solver, block_y);
			}

			// Check for another solution
			Z3_lbool result = Z3_solver_check(ctx, solver);

			if(result == Z3_L_TRUE) {
				fprintf(stderr, "Multiple solutions\n");

				fprintf(stderr, "SOLVER 2:\n%s\n", Z3_solver_to_string(ctx, solver));

				Z3_model model2 = Z3_solver_get_model(ctx, solver);
				Z3_model_inc_ref(ctx, model2);

				fprintf(stderr, "MODEL 2:\n%s\n", Z3_model_to_string(ctx, model2));

				// TODO
				// ABORT_WITH_MESSAGE("Z3 error: Multiple solutions");

			} else if(result == Z3_L_FALSE) {
				// fprintf(stderr, "Unique solution for x\n");

			} else {
				ABORT_WITH_MESSAGE("Z3 error: Could not determine uniqueness");
			}

			Z3_model_dec_ref(ctx, model);
		}

		// now process each entry and add a value if needed
		for(size_t i = 0; i < TVEC_LENGTH(LineIdx, *to_process); ++i) {

			const LineIdx idx = TVEC_AT(LineIdx, *to_process, i);

			const Line line = TVEC_AT(Line, *lines, idx.idx);

			switch(line.type) {
				case LineTypeAbs: {
					ABORT_WITH_MESSAGE("an abs line should never end here");
				}
				case LineTypeRel: {
					const LineRel* rel = &(line.data.rel);

					{
						const Z3SymbolsInfo* src_symbols =
						    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(rel->src));

						add_value_for_symbols(map, &ctx, &model, &(rel->src), src_symbols);
					}

					{
						const Z3SymbolsInfo* dest_symbols =
						    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(rel->rel_to));

						add_value_for_symbols(map, &ctx, &model, &(rel->rel_to), dest_symbols);
					}

					break;
				}
				case LineTypeBtw: {
					const LineBtw* btw = &(line.data.btw);

					{
						const Z3SymbolsInfo* src_symbols =
						    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(btw->src));

						add_value_for_symbols(map, &ctx, &model, &(btw->src), src_symbols);
					}

					{

						const Z3SymbolsInfo* dest_start_symbols =
						    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(btw->dest_start));

						add_value_for_symbols(map, &ctx, &model, &(btw->dest_start),
						                      dest_start_symbols);
					}

					{
						const Z3SymbolsInfo* dest_end_symbols =
						    get_node_symbol_for(&z3_symbols, &int_sort, &ctx, &(btw->dest_end));

						add_value_for_symbols(map, &ctx, &model, &(btw->dest_end),
						                      dest_end_symbols);
					}

					break;
				}

				default: {
					ABORT_WITH_MESSAGE("invalid line type");
				}
			}
		}

		*to_process = TVEC_EMPTY(LineIdx);

	} else if(result == Z3_L_FALSE) {
		ABORT_WITH_MESSAGE("Z3 error: not solveable");
	} else {
		ABORT_WITH_MESSAGE("Z3 error: UNKNOWN");
	}

	// 8. Cleanup
	Z3_solver_dec_ref(ctx, solver);
	Z3_del_context(ctx);
}
#endif

static void find_results_part2(NodeMap* map, LineIdxArray* to_process, const LineArray* lines) {

#if defined(_AOC_2026_DAY_07_HAVE_Z3) && true
	try_solving_with_z3(map, to_process, lines);

	if(TVEC_LENGTH(LineIdx, *to_process) != 0) {
		// in part 2 we need to resolve ALL nodes

		fprintf(stderr, "remaining nodes: %zu\n", TVEC_LENGTH(LineIdx, *to_process));

		// TODO: solve ourselves, if we have the will to do that xD
		ABORT_WITH_MESSAGE("deadlock on trying to resolve all nodes");
	}

#endif

	// for our custom example this is the reasoning
	// (1,1) = (-3,-3) + B =>  B = (4,4)
	// (3,3) = [X + (4,4)] / 2 => X = (2,2)

	while(TVEC_LENGTH(LineIdx, *to_process) != 0) {

		bool progress = false;

		for(size_t i = 0; i < TVEC_LENGTH(LineIdx, *to_process); ++i) {

			const LineIdx idx = TVEC_AT(LineIdx, *to_process, i);

			const Line line = TVEC_AT(Line, *lines, idx.idx);

			fprintf(stderr, "Parsed line: ");
			print_line(stderr, &line);
			fprintf(stderr, "\n");

			bool resolved = try_resolve_line_part2(map, &line);

			fprintf(stderr, "resolved: %d\n", resolved);

			if(resolved) {
				progress = true;

				TVEC_SWAP_REMOVE(LineIdx, to_process, i);

				// we break, as the size of the vector changes, so it's generally safer to just
				// restart the whole loop
				break;
			}
		}

		if(!progress) {
			// in part 2 we need to resolve ALL nodes

			fprintf(stderr, "remaining nodes: %zu\n", TVEC_LENGTH(LineIdx, *to_process));

#ifdef _AOC_2026_DAY_07_HAVE_Z3
			try_solving_with_z3(map, to_process, lines);
#else
			// TODO: solve ourselves, if we have the will to do that xD
			ABORT_WITH_MESSAGE("deadlock on trying to resolve all nodes");
#endif

			break;
		}
	}
}

static bool try_resolve_line(NodeMap* map, const Line* line) {
	switch(line->type) {
		case LineTypeAbs: {
			ABORT_WITH_MESSAGE("an abs line should never end here");
		}
		case LineTypeRel: {
			const LineRel* rel = &(line->data.rel);

			const NodeInfo* entry = TMAP_GET(NodeMapImplD7, map, rel->rel_to);

			if(entry == NULL) {
				return false;
			}

			const CoordinatePoint pos_x = add_relative_coords(entry->pos.x, rel->rel_x);

			const CoordinatePoint pos_y = add_relative_coords(entry->pos.y, rel->rel_y);

			NodeInfo info = {.pos = {
			                     .x = pos_x,
			                     .y = pos_y,
			                 }};

			TmapInsertResult insert_result = TMAP_INSERT(NodeMapImplD7, map, rel->src, info, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			return true;
		}
		case LineTypeBtw: {
			const LineBtw* btw = &(line->data.btw);

			const NodeInfo* start_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_start);

			if(start_entry == NULL) {
				return false;
			}

			const NodeInfo* end_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_end);

			if(end_entry == NULL) {
				return false;
			}

			bool ok = false;
			const CoordinatePoint pos_x = get_halfpoint(start_entry->pos.x, end_entry->pos.x, &ok);

			if(!ok) {
				return false;
			}

			const CoordinatePoint pos_y = get_halfpoint(start_entry->pos.y, end_entry->pos.y, &ok);
			if(!ok) {
				return false;
			}
			NodeInfo info = {.pos = {
			                     .x = pos_x,
			                     .y = pos_y,
			                 }};

			TmapInsertResult insert_result = TMAP_INSERT(NodeMapImplD7, map, btw->src, info, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			return true;
		}

		default: {
			ABORT_WITH_MESSAGE("invalid line type");
		}
	}
}

static void find_results_part1(NodeMap* map, LineIdxArray* to_process, const LineArray* lines) {
	while(TVEC_LENGTH(LineIdx, *to_process) != 0) {

		bool progress = false;

		for(size_t i = 0; i < TVEC_LENGTH(LineIdx, *to_process); ++i) {

			const LineIdx idx = TVEC_AT(LineIdx, *to_process, i);

			const Line line = TVEC_AT(Line, *lines, idx.idx);

			bool resolved = try_resolve_line(map, &line);

			if(resolved) {
				progress = true;

				TVEC_SWAP_REMOVE(LineIdx, to_process, i);

				// we break, as the size of the vector changes, so it's generally safer to just
				// restart the whole loop
				break;
			}
		}

		if(!progress) {

			// some nodes don't need resolving apparently, so I was doing this in the incorrect
			// order but it works and is fast enough for part 1 :)
			break;
		}
	}
}

static DayResult solve_day07(const tstr* input, const bool is_example, const DayPart part) {

	LineArray lines = TVEC_EMPTY(Line);

	tstr_split_iter split_iter = tstr_split_init(tstr_as_view(input), "\n");

	while(true) {
		tstr_view part;

		bool split_succeeded = tstr_split_next(&split_iter, &part);

		if(!split_succeeded) {
			break;
		}

		if(part.len == 0) {
			continue;
		}

		Line line = parse_line_from_str(part);

		if(line.type >= LineTypeMax) {
			ABORT_WITH_MESSAGE("invalid input");
		}

		TvecResult push_res = TVEC_PUSH(Line, &lines, line);

		if(push_res != TvecResultOk) {
			ABORT_WITH_MESSAGE("array push OOM");
		}
	}

	// setup the process queue, it contains the lines to be processed (as idx into the lines array)
	LineIdxArray to_process = TVEC_EMPTY(LineIdx);

	NodeMap map = TMAP_EMPTY(NodeMapImplD7);

	for(size_t i = 0; i < TVEC_LENGTH(Line, lines); ++i) {
		const Line line = TVEC_AT(Line, lines, i);

		switch(line.type) {
			case LineTypeAbs: {

				NodeName src = line.data.abs.src;
				NodeInfo info = {.pos = {
				                     .x = line.data.abs.x,
				                     .y = line.data.abs.y,
				                 }};

				TmapInsertResult insert_result = TMAP_INSERT(NodeMapImplD7, &map, src, info, false);

				if(insert_result != TmapInsertResultOk) {
					ABORT_WITH_MESSAGE("invalid insert");
				}

				break;
			}
			case LineTypeRel:
			case LineTypeBtw: {

				TvecResult push_res = TVEC_PUSH(LineIdx, &to_process, (LineIdx){.idx = i});

				if(push_res != TvecResultOk) {
					ABORT_WITH_MESSAGE("array push OOM");
				}

				break;
			}

			default: {
				ABORT_WITH_MESSAGE("invalid line type");
			}
		}
	}

	if(part == DayPart1) {
		find_results_part1(&map, &to_process, &lines);
	} else {
		find_results_part2(&map, &to_process, &lines);
	}

	NodeName final_node;
	if(part == DayPart1) {
		final_node = (NodeName){.name = TSTR_VIEW_LIT("SHOVEL")};
	} else {
		final_node = (NodeName){.name = TSTR_VIEW_LIT("X")};
	}

	const NodeInfo* entry = TMAP_GET(NodeMapImplD7, &map, final_node);

	if(entry == NULL) {
		ABORT_WITH_MESSAGE("final node not resolved");
	}

	tstr str = tstr_from("");

	TStrResult res = tstr_fmt(&str, INT64_T_FMT "," INT64_T_FMT, entry->pos.x, entry->pos.y);

	if(res != TStrResultOk) {
		ABORT_WITH_MESSAGE("octal string from number error");
	}

	// TODO: free here

	UNUSED(is_example);

	DayResult result = DAY_RESULT_STRING(str);
	return result;
}

static const DayStruct day07 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day07,
    .results =
        {.example =
             {
                 .first = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("10185,13797")),
                 .second = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("2,2")),
             },
         .real = {.first = {.has_result = true,
                            .result = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("15512,14274"))},
                  .second = {.has_result = true,
                             .result = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("12187,14041"))}}},
};

REGISTER_AOC_DAY(7, day07)
