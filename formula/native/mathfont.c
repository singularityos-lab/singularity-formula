#define _GNU_SOURCE
#include <fontconfig/fontconfig.h>
#include <foundation/runtime.h>
#include <harfbuzz/hb-ot.h>
#include <harfbuzz/hb.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    double *data;
    size_t length;
    size_t capacity;
} values;

typedef struct {
    hb_blob_t *blob;
    hb_face_t *face;
    hb_font_t *font;
} math_font;

static void put(values *list, double value)
{
    if (list->length == list->capacity) {
        size_t capacity = list->capacity ? list->capacity * 2 : 16;
        double *data = realloc(list->data, capacity * sizeof(double));
        if (!data)
            abort();
        list->data = data;
        list->capacity = capacity;
    }
    list->data[list->length++] = value;
}

static values *new_values(void)
{
    values *list = calloc(1, sizeof(values));
    if (!list)
        abort();
    return list;
}

static char *native_text(const fdn_string *value)
{
    return strndup(value->data ? (const char *)value->data : "", value->length);
}

static void copy_result(fdn_string *result, const char *value)
{
    fdn_string source = fdn_string_static(value, strlen(value));
    *result = foundation_runtime_string_copy(&source);
}

static math_font *from_handle(uint64_t handle)
{
    return (math_font *)(uintptr_t)handle;
}

static hb_direction_t direction(bool vertical)
{
    return vertical ? HB_DIRECTION_BTT : HB_DIRECTION_LTR;
}

uint64_t formula_values_length(uint64_t handle)
{
    return ((values *)(uintptr_t)handle)->length;
}

double formula_values_at(uint64_t handle, uint64_t index)
{
    return ((values *)(uintptr_t)handle)->data[index];
}

void formula_values_free(uint64_t handle)
{
    values *list = (values *)(uintptr_t)handle;
    free(list->data);
    free(list);
}

bool formula_font_match(const fdn_string *family, fdn_string *file, fdn_string *matched)
{
    char *name = native_text(family);
    FcPattern *pattern = FcNameParse((const FcChar8 *)name);
    free(name);
    if (!pattern)
        return false;
    FcConfigSubstitute(NULL, pattern, FcMatchPattern);
    FcDefaultSubstitute(pattern);
    FcResult result;
    FcPattern *found = FcFontMatch(NULL, pattern, &result);
    FcPatternDestroy(pattern);
    if (!found)
        return false;
    FcChar8 *path = NULL;
    FcChar8 *title = NULL;
    bool ok = FcPatternGetString(found, FC_FILE, 0, &path) == FcResultMatch;
    if (ok) {
        copy_result(file, (const char *)path);
        if (FcPatternGetString(found, FC_FAMILY, 0, &title) == FcResultMatch)
            copy_result(matched, (const char *)title);
    }
    FcPatternDestroy(found);
    return ok;
}

uint64_t formula_fonts_open(void)
{
    FcPattern *pattern = FcPatternCreate();
    FcObjectSet *objects = FcObjectSetBuild(FC_FAMILY, FC_FILE, (char *)NULL);
    FcFontSet *set = FcFontList(NULL, pattern, objects);
    FcObjectSetDestroy(objects);
    FcPatternDestroy(pattern);
    return (uint64_t)(uintptr_t)set;
}

int32_t formula_fonts_count(uint64_t handle)
{
    FcFontSet *set = (FcFontSet *)(uintptr_t)handle;
    return set ? set->nfont : 0;
}

bool formula_fonts_at(uint64_t handle, int32_t index, fdn_string *family, fdn_string *file)
{
    FcFontSet *set = (FcFontSet *)(uintptr_t)handle;
    FcChar8 *title = NULL;
    FcChar8 *path = NULL;
    if (FcPatternGetString(set->fonts[index], FC_FAMILY, 0, &title) != FcResultMatch)
        return false;
    if (FcPatternGetString(set->fonts[index], FC_FILE, 0, &path) != FcResultMatch)
        return false;
    copy_result(family, (const char *)title);
    copy_result(file, (const char *)path);
    return true;
}

void formula_fonts_close(uint64_t handle)
{
    if (handle)
        FcFontSetDestroy((FcFontSet *)(uintptr_t)handle);
}

bool formula_font_has_math_file(const fdn_string *file)
{
    char *path = native_text(file);
    hb_blob_t *blob = hb_blob_create_from_file(path);
    free(path);
    bool math = false;
    if (hb_blob_get_length(blob) > 0) {
        hb_face_t *face = hb_face_create(blob, 0);
        math = hb_ot_math_has_data(face);
        hb_face_destroy(face);
    }
    hb_blob_destroy(blob);
    return math;
}

void formula_font_close(uint64_t handle)
{
    math_font *font = from_handle(handle);
    if (!font)
        return;
    hb_font_destroy(font->font);
    hb_face_destroy(font->face);
    hb_blob_destroy(font->blob);
    free(font);
}

uint64_t formula_font_open(const fdn_string *file)
{
    char *path = native_text(file);
    math_font *font = calloc(1, sizeof(math_font));
    if (!font)
        abort();
    font->blob = hb_blob_create_from_file(path);
    font->face = hb_face_create(font->blob, 0);
    font->font = hb_font_create(font->face);
    int scale = (int)hb_face_get_upem(font->face);
    hb_font_set_scale(font->font, scale, scale);
    bool ok = hb_blob_get_length(font->blob) > 0;
    free(path);
    if (!ok) {
        formula_font_close((uint64_t)(uintptr_t)font);
        return 0;
    }
    return (uint64_t)(uintptr_t)font;
}

bool formula_font_has_math(uint64_t handle)
{
    return hb_ot_math_has_data(from_handle(handle)->face);
}

uint32_t formula_font_upem(uint64_t handle)
{
    return hb_face_get_upem(from_handle(handle)->face);
}

int32_t formula_font_constant(uint64_t handle, int32_t index)
{
    return hb_ot_math_get_constant(from_handle(handle)->font, (hb_ot_math_constant_t)index);
}

uint32_t formula_font_glyph(uint64_t handle, uint32_t character)
{
    hb_codepoint_t glyph = 0;
    return hb_font_get_nominal_glyph(from_handle(handle)->font, character, &glyph) ? glyph : 0;
}

uint64_t formula_font_shape(uint64_t handle, const fdn_string *text, int32_t script)
{
    values *list = new_values();
    hb_buffer_t *buffer = hb_buffer_create();
    hb_buffer_add_utf8(buffer, (const char *)text->data, (int)text->length, 0, -1);
    hb_buffer_guess_segment_properties(buffer);
    hb_buffer_set_direction(buffer, HB_DIRECTION_LTR);
    hb_feature_t feature = {HB_TAG('s', 's', 't', 'y'), (uint32_t)script, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END};
    hb_shape(from_handle(handle)->font, buffer, &feature, script > 0 ? 1 : 0);
    unsigned count = 0;
    hb_glyph_info_t *infos = hb_buffer_get_glyph_infos(buffer, &count);
    hb_glyph_position_t *places = hb_buffer_get_glyph_positions(buffer, &count);
    for (unsigned i = 0; i < count; i++) {
        put(list, infos[i].codepoint);
        put(list, places[i].x_advance);
        put(list, infos[i].cluster);
    }
    hb_buffer_destroy(buffer);
    return (uint64_t)(uintptr_t)list;
}

double formula_font_advance(uint64_t handle, uint32_t glyph)
{
    return hb_font_get_glyph_h_advance(from_handle(handle)->font, glyph);
}

bool formula_font_extents(uint64_t handle, uint32_t glyph, double *x, double *y, double *width, double *height)
{
    hb_glyph_extents_t box;
    if (!hb_font_get_glyph_extents(from_handle(handle)->font, glyph, &box))
        return false;
    *x = box.x_bearing;
    *y = box.y_bearing;
    *width = box.width;
    *height = box.height;
    return true;
}

double formula_font_italic(uint64_t handle, uint32_t glyph)
{
    return hb_ot_math_get_glyph_italics_correction(from_handle(handle)->font, glyph);
}

double formula_font_top_accent(uint64_t handle, uint32_t glyph)
{
    return hb_ot_math_get_glyph_top_accent_attachment(from_handle(handle)->font, glyph);
}

bool formula_font_extended_shape(uint64_t handle, uint32_t glyph)
{
    return hb_ot_math_is_glyph_extended_shape(from_handle(handle)->face, glyph);
}

double formula_font_min_overlap(uint64_t handle, bool vertical)
{
    return hb_ot_math_get_min_connector_overlap(from_handle(handle)->font, direction(vertical));
}

uint64_t formula_font_variants(uint64_t handle, uint32_t glyph, bool vertical)
{
    values *list = new_values();
    hb_ot_math_glyph_variant_t variants[64];
    unsigned count = 64;
    hb_ot_math_get_glyph_variants(from_handle(handle)->font, glyph, direction(vertical), 0, &count, variants);
    for (unsigned i = 0; i < count && i < 64; i++) {
        put(list, variants[i].glyph);
        put(list, variants[i].advance);
    }
    return (uint64_t)(uintptr_t)list;
}

uint64_t formula_font_assembly(uint64_t handle, uint32_t glyph, bool vertical)
{
    values *list = new_values();
    hb_ot_math_glyph_part_t parts[32];
    unsigned count = 32;
    hb_position_t italic = 0;
    hb_ot_math_get_glyph_assembly(from_handle(handle)->font, glyph, direction(vertical), 0, &count, parts, &italic);
    put(list, italic);
    for (unsigned i = 0; i < count && i < 32; i++) {
        put(list, parts[i].glyph);
        put(list, parts[i].start_connector_length);
        put(list, parts[i].end_connector_length);
        put(list, parts[i].full_advance);
        put(list, (parts[i].flags & HB_OT_MATH_GLYPH_PART_FLAG_EXTENDER) != 0);
    }
    return (uint64_t)(uintptr_t)list;
}

static void move_to(hb_draw_funcs_t *funcs, void *data, hb_draw_state_t *state, float x, float y, void *user)
{
    (void)funcs;
    (void)state;
    (void)user;
    put(data, 0);
    put(data, x);
    put(data, y);
}

static void line_to(hb_draw_funcs_t *funcs, void *data, hb_draw_state_t *state, float x, float y, void *user)
{
    (void)funcs;
    (void)state;
    (void)user;
    put(data, 1);
    put(data, x);
    put(data, y);
}

static void cubic_to(hb_draw_funcs_t *funcs, void *data, hb_draw_state_t *state, float first_x, float first_y,
                     float second_x, float second_y, float x, float y, void *user)
{
    (void)funcs;
    (void)state;
    (void)user;
    put(data, 2);
    put(data, first_x);
    put(data, first_y);
    put(data, second_x);
    put(data, second_y);
    put(data, x);
    put(data, y);
}

static void quadratic_to(hb_draw_funcs_t *funcs, void *data, hb_draw_state_t *state, float control_x, float control_y,
                         float x, float y, void *user)
{
    (void)funcs;
    (void)user;
    double from_x = state->current_x;
    double from_y = state->current_y;
    put(data, 2);
    put(data, from_x + 2.0 * (control_x - from_x) / 3.0);
    put(data, from_y + 2.0 * (control_y - from_y) / 3.0);
    put(data, x + 2.0 * (control_x - x) / 3.0);
    put(data, y + 2.0 * (control_y - y) / 3.0);
    put(data, x);
    put(data, y);
}

static hb_draw_funcs_t *outline_draw;
static pthread_once_t outline_once = PTHREAD_ONCE_INIT;

static void make_outline_draw(void)
{
    outline_draw = hb_draw_funcs_create();
    hb_draw_funcs_set_move_to_func(outline_draw, move_to, NULL, NULL);
    hb_draw_funcs_set_line_to_func(outline_draw, line_to, NULL, NULL);
    hb_draw_funcs_set_quadratic_to_func(outline_draw, quadratic_to, NULL, NULL);
    hb_draw_funcs_set_cubic_to_func(outline_draw, cubic_to, NULL, NULL);
    hb_draw_funcs_make_immutable(outline_draw);
}

static hb_draw_funcs_t *outline_funcs(void)
{
    pthread_once(&outline_once, make_outline_draw);
    return outline_draw;
}

uint64_t formula_font_outline(uint64_t handle, uint32_t glyph)
{
    values *list = new_values();
    hb_font_draw_glyph(from_handle(handle)->font, glyph, outline_funcs(), list);
    return (uint64_t)(uintptr_t)list;
}
