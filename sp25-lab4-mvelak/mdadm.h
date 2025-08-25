#ifndef MDADM_H_
#define MDADM_H_

#include <stdint.h>
#include "jbod.h"

/* Return 1 on success and -1 on failure */
int mdadm_mount(void);

/* Return 1 on success and -1 on failure */
int mdadm_unmount(void);

/* Return the number of bytes read on success, -1 on failure. */
int mdadm_read(uint32_t addr, uint32_t len, uint8_t *buf);

/* Return the number of bytes written on success, -1 on failure. */
int mdadm_write(uint32_t addr, uint32_t len, const uint8_t *buf);

// For mdadm read
void overwrite_to_old(int buf_starting_idx, int temp_buf_starting_idx, int temp_buf_ending_idx, int buf_len, uint8_t *buf, uint8_t *temp_buf);

// For mdadm write
void overwrite_to_new(int buf_starting_idx, int temp_buf_starting_idx, int buf_len, const uint8_t *buf, uint8_t *temp_buf);


#endif
