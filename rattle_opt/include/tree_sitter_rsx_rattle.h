#ifndef TREE_SITTER_RSX_RATTLE_H
#define TREE_SITTER_RSX_RATTLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Preconditions: parent < 127 && child < 127. Returns 1 if parent can contain child, else 0. */
uint8_t ts_rsx_rattle_can_contain_base(uint8_t parent, uint8_t child);
uint8_t ts_rsx_rattle_can_contain_opt(uint8_t parent, uint8_t child);

/* Preconditions: c < 128. Returns uppercased ASCII tag char or 0 if not an ASCII tag char. */
uint32_t ts_rsx_rattle_ascii_tag_upper_base(uint32_t c);
uint32_t ts_rsx_rattle_ascii_tag_upper_opt(uint32_t c);

/* Preconditions: bs_ptr != NULL && 1 <= bs_len && bs_len <= 8. */
uint64_t ts_rsx_rattle_pack_u64_be_base(const uint8_t *bs_ptr, size_t bs_len);
uint64_t ts_rsx_rattle_pack_u64_be_opt(const uint8_t *bs_ptr, size_t bs_len);

/* Preconditions:
 * - keys_ptr != NULL && vals_ptr != NULL
 * - lo <= hi && hi <= keys_len && vals_len == keys_len
 * - For *_opt: keys[lo..hi] must be strictly increasing.
 */
uint8_t ts_rsx_rattle_lookup_u64_range_base(
    const uint64_t *keys_ptr, size_t keys_len,
    const uint8_t *vals_ptr, size_t vals_len,
    size_t lo, size_t hi, uint64_t key, uint8_t default_val);

uint8_t ts_rsx_rattle_lookup_u64_range_opt(
    const uint64_t *keys_ptr, size_t keys_len,
    const uint8_t *vals_ptr, size_t vals_len,
    size_t lo, size_t hi, uint64_t key, uint8_t default_val);

#ifdef __cplusplus
}
#endif

#endif /* TREE_SITTER_RSX_RATTLE_H */
