/* Author: Marco Vela
   Date: Feb 23 2025
    */

/***
 *      ______ .___  ___. .______     _______.  ______        ____    __   __
 *     /      ||   \/   | |   _  \   /       | /      |      |___ \  /_ | /_ |
 *    |  ,----'|  \  /  | |  |_)  | |   (----`|  ,----'        __) |  | |  | |
 *    |  |     |  |\/|  | |   ___/   \   \    |  |            |__ <   | |  | |
 *    |  `----.|  |  |  | |  |   .----)   |   |  `----.       ___) |  | |  | |
 *     \______||__|  |__| | _|   |_______/     \______|      |____/   |_|  |_|
 *
 */

#include "mdadm.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "jbod.h"
#include "util.h"


// Returns 1 if mount is successful -1 otherwise
int mdadm_mount(void) {
  if (jbod_operation(JBOD_MOUNT, NULL) == 0) {
      return 1;
  }
  return -1;
}


// Returns 1 if unmount is successful -1 otherwise
int mdadm_unmount(void) {
  if (jbod_operation(JBOD_UNMOUNT, NULL) == 0) {
      return 1;
  }
  return -1;
}


int mdadm_read(uint32_t addr, uint32_t len, uint8_t *buf) {
  // Unmounted edge case
  if (jbod_operation(JBOD_MOUNT, NULL) == 0) {
    jbod_operation(JBOD_UNMOUNT, NULL);
    return -1;
  }
  // Address out of range edge case
  else if (addr + len > JBOD_DISK_SIZE * JBOD_NUM_DISKS) {
    return -1;
  }
  // Length out of range edge case
  else if (len > 1024) {
    return -1;
  }
  // Null buffer and non-zero length edge case
  else if ((buf == NULL) && (len > 0)) {
    return -1;
  }

  uint8_t temp_buf[JBOD_BLOCK_SIZE];
  
  // Initialize our starting point, translating from unified address to disk/block form
  uint32_t disk_number = addr / JBOD_DISK_SIZE;
  uint32_t block_number  = (addr % JBOD_DISK_SIZE) / JBOD_BLOCK_SIZE;
  int temp_buf_starting_idx = addr - (disk_number * JBOD_DISK_SIZE) - (block_number * JBOD_BLOCK_SIZE);
  int buf_starting_idx = 0;
  int temp_buf_ending_idx = 255;
  
  // Set the I/O position of JBOD
  jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
  jbod_operation(((block_number << 24) | JBOD_SEEK_TO_BLOCK), NULL);

  while (buf_starting_idx < len) {
    jbod_operation(JBOD_READ_BLOCK, temp_buf);
    block_number += 1;
    
    // In the case the remaining amount of space in buffer is less than amount of space in temporary buffer
    if (len - buf_starting_idx < temp_buf_ending_idx - temp_buf_starting_idx + 1) {
      // Adjust size of the temp buffer as needed in this case
      temp_buf_ending_idx = len - buf_starting_idx - 1;
    }

    overwrite(buf_starting_idx, temp_buf_starting_idx, temp_buf_ending_idx, len, buf, temp_buf);

    // Update buffer start index
    buf_starting_idx += (temp_buf_ending_idx - temp_buf_starting_idx) + 1;

    // Reset temp_buf bounds
    temp_buf_starting_idx = 0;
    temp_buf_ending_idx = 255;
    
    // If we passed the final block in a disk move to the next disk
    if (block_number == JBOD_NUM_BLOCKS_PER_DISK) {
      disk_number += 1;
      block_number = 0;
      jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
    }
  }
    
  return len;
}


// Overwrite old_buf with new_buf
void overwrite(int buf_starting_idx, int temp_buf_starting_idx, int temp_buf_ending_idx, int buf_len, uint8_t *buf, uint8_t *temp_buf) {
  for (int i = 0; i <= temp_buf_ending_idx - temp_buf_starting_idx; i++) {
    buf[buf_starting_idx + i] = temp_buf[temp_buf_starting_idx + i];

    // If the current index in buf is the last one stop
    if (buf_starting_idx + i == buf_len - 1) {
      return;
    }
  }
}
/*CWD /home/cmpsc311/Desktop/Assignments/sp2-lab2-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp2-lab2-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp2-lab2-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp2-lab2-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp2-lab2-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp2-lab2-mvelak */
