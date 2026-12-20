/* Russian ЙЦУКЕН on a QWERTY key grid, European dead keys and long-press accents. */
#include "ime.h"
#include "ime_internal.h"

/* ---- Cyrillic ------------------------------------------------------- */
static const struct { char k; uint16_t c; } RU[] = {
    {'q', 0x0439}, {'w', 0x0446}, {'e', 0x0443}, {'r', 0x043A}, {'t', 0x0435}, {'y', 0x043D},
    {'u', 0x0433}, {'i', 0x0448}, {'o', 0x0449}, {'p', 0x0437}, {'[', 0x0445}, {']', 0x044A},
    {'a', 0x0444}, {'s', 0x044B}, {'d', 0x0432}, {'f', 0x0430}, {'g', 0x043F}, {'h', 0x0440},
    {'j', 0x043E}, {'k', 0x043B}, {'l', 0x0434}, {';', 0x0436}, {'\'', 0x044D}, {'z', 0x044F},
    {'x', 0x0447}, {'c', 0x0441}, {'v', 0x043C}, {'b', 0x0438}, {'n', 0x0442}, {'m', 0x044C},
    {',', 0x0431}, {'.', 0x044E}, {'/', '.'}, {'`', 0x0451},
    /* shifted */
    {'{', 0x0425}, {'}', 0x042A}, {':', 0x0416}, {'"', 0x042D}, {'<', 0x0411}, {'>', 0x042E},
    {'?', ','}, {'~', 0x0401}, {'@', '"'}, {'#', 0x2116}, {'$', ';'}, {'^', ':'}, {'&', '?'},
};

static uint16_t ru_map(uint32_t key) {
    if (key >= 'A' && key <= 'Z') {
        uint16_t lo = ru_map(key + ('a' - 'A'));
        return (lo >= 0x0430 && lo <= 0x044F) ? (uint16_t)(lo - 0x20) : lo;
    }
    for (unsigned i = 0; i < sizeof(RU) / sizeof(RU[0]); i++)
        if ((uint32_t)(unsigned char)RU[i].k == key) return RU[i].c;
    return key <= 0xFFFF ? (uint16_t)key : 0;
}

ime_result cyr_key(ime_ctx *c, uint32_t key) {
    uint16_t ch = ru_map(key);
    if (!ch) return IME_IGNORED;
    return ime_internal_commit_char(c, ch);
}

/* ---- dead keys -------------------------------------------------------- */
/* typed dead key → combining mark */
static uint16_t mark_of(uint32_t k) {
    switch (k) {
    case '`': case 0x02CB: return 0x0300;
    case '\'': case 0x00B4: case 0x02CA: return 0x0301;
    case '^': case 0x02C6: return 0x0302;
    case '~': case 0x02DC: return 0x0303;
    case 0x00AF: case 0x02C9: return 0x0304;
    case 0x02D8: return 0x0306;
    case 0x02D9: return 0x0307;
    case '"': case 0x00A8: return 0x0308;
    case 0x02DA: return 0x030A;
    case 0x02DD: return 0x030B;
    case 0x02C7: return 0x030C;
    case 0x00B8: return 0x0327;
    case 0x02DB: return 0x0328;
    default: return (k >= 0x0300 && k <= 0x036F) ? (uint16_t)k : 0;
    }
}

uint16_t ime_dead_compose(uint32_t dead, uint32_t base) {
    uint16_t m = mark_of(dead);
    if (!m || base > 0xFFFF) return 0;
    unsigned lo = 0, hi = ime_accent_table_n;          /* sorted by (dead, base) */
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        const accent_entry *e = &ime_accent_table[mid];
        if (e->dead == m && e->base == base) return e->out;
        if (e->dead < m || (e->dead == m && e->base < base)) lo = mid + 1; else hi = mid;
    }
    return 0;
}

static int is_dead(uint32_t k) { return k <= 0xFFFF && !(k >= 0x0300 && k <= 0x036F) && mark_of(k); }

void dead_flush(ime_ctx *c) {
    if (c->dead) ime_internal_commit_char(c, c->dead);
    c->dead = 0;
}

ime_result dead_key(ime_ctx *c, uint32_t key) {
    if (!c->dead) {
        if (is_dead(key)) { c->dead = (uint16_t)key; return IME_OK; }
        if (key > 0xFFFF) return IME_IGNORED;
        return ime_internal_commit_char(c, (uint16_t)key);
    }
    uint16_t d = c->dead;
    c->dead = 0;
    if (key == ' ' || key == d) return ime_internal_commit_char(c, d);   /* literal mark */
    uint16_t out;
    if (d == '\'' && (key == 'c' || key == 'C')) out = key == 'c' ? 0x00E7 : 0x00C7; /* US-Intl: 'c = ç (´c = ć) */
    else out = ime_dead_compose(d, key);
    if (out) return ime_internal_commit_char(c, out);
    ime_internal_commit_char(c, d);
    if (is_dead(key)) { c->dead = (uint16_t)key; return IME_COMMITTED; }
    if (key > 0xFFFF) return IME_COMMITTED;
    return ime_internal_commit_char(c, (uint16_t)key);
}

size_t ime_accent_variants(uint32_t base, uint16_t *out, size_t cap) {
    for (unsigned i = 0; i < ime_accent_variant_table_n; i++) {
        if (ime_accent_variant_table[i].base != base) continue;
        const uint16_t *l = ime_accent_variant_table[i].list;
        size_t n = 0;
        while (l[n] && n < cap) { out[n] = l[n]; n++; }
        return n;
    }
    return 0;
}
