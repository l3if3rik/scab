#ifndef SCAB_FLTK_BRIDGE_H
#define SCAB_FLTK_BRIDGE_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
uint64_t scab_fltk_open(void);
int32_t scab_fltk_next(uint64_t handle);
uint64_t scab_fltk_arg(uint64_t handle, uint64_t index);
uint64_t scab_fltk_text_len(uint64_t handle, uint64_t which);
uint64_t scab_fltk_text(uint64_t handle, uint64_t which, uint8_t* out, uint64_t capacity);
void scab_fltk_present(uint64_t handle, const uint8_t* text, uint64_t length,
 uint64_t anchor, uint64_t caret, bool wrap, bool reveal_caret, const uint8_t* title, uint64_t title_len,
 const uint8_t* status, uint64_t status_len);
int32_t scab_fltk_pick(uint64_t handle, bool save, const uint8_t* initial, uint64_t length);
int32_t scab_fltk_ask(uint64_t handle, int32_t kind);
void scab_fltk_alert(uint64_t handle, const uint8_t* message, uint64_t length);
void scab_fltk_find(uint64_t handle, bool replace, const uint8_t* query, uint64_t qlen,
 const uint8_t* replacement, uint64_t rlen, bool sensitive);
void scab_fltk_paste(uint64_t handle);
bool scab_fltk_copy(uint64_t handle, const uint8_t* text, uint64_t length);
void scab_fltk_close(uint64_t handle);
#ifdef __cplusplus
}
#endif
#endif
