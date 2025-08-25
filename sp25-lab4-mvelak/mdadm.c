/* Author: Marco Vela-Koentarjo  
   Date: March 24 2025
    */

/***
 *      ______ .___  ___. .______     _______.  ______              ____    __   __  
 *     /      ||   \/   | |   _  \   /       | /      |            |___ \  /_ | /_ | 
 *    |  ,----'|  \  /  | |  |_)  | |   (----`|  ,----'              __) |  | |  | | 
 *    |  |     |  |\/|  | |   ___/   \   \    |  |                  |__ <   | |  | | 
 *    |  `----.|  |  |  | |  |   .----)   |   |  `----.             ___) |  | |  | | 
 *     \______||__|  |__| | _|   |_______/     \______|            |____/   |_|  |_| 
 *                                                                                   
 */


#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "cache.h"
#include "mdadm.h"
#include "util.h"
#include "jbod.h"


int mdadm_mount(void) {
  // If successful in mounting
  if (jbod_operation(JBOD_MOUNT, NULL) == 0) {
    return 1;
  }
  return -1;
}

int mdadm_unmount(void) {
  // If successful in unmounting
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
  int disk_number = addr / JBOD_DISK_SIZE;
  int block_number  = (addr % JBOD_DISK_SIZE) / JBOD_BLOCK_SIZE;
  int temp_buf_starting_idx = addr - (disk_number * JBOD_DISK_SIZE) - (block_number * JBOD_BLOCK_SIZE);
  int buf_starting_idx = 0;
  int temp_buf_ending_idx = JBOD_BLOCK_SIZE;
  
  // Set the I/O position of JBOD
  jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
  jbod_operation(((block_number << 24) | JBOD_SEEK_TO_BLOCK), NULL);

  while (buf_starting_idx < len) {
    // If the block is in our cache it is read into temp_buf and we have to manually increment JBOD I/O, otherwise it is manually read with JBOD
    if ((cache_enabled()) && (cache_lookup(disk_number, block_number, temp_buf) == 1)) {
      // If we passed the final block in a disk move to the next disk
      if (block_number == JBOD_NUM_BLOCKS_PER_DISK-1) {
	disk_number += 1;
	block_number = 0;
	jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
      }
      else {
	block_number += 1;
	jbod_operation(((block_number << 24) | JBOD_SEEK_TO_BLOCK), NULL);
      }
    }
    else {
      jbod_operation(JBOD_READ_BLOCK, temp_buf);
      // Now we add this block to our cache
      cache_insert(disk_number, block_number, temp_buf);
      // If we passed the final block in a disk move to the next disk
      if (block_number == JBOD_NUM_BLOCKS_PER_DISK-1) {
	disk_number += 1;
	block_number = 0;
	jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
      }
      else {
	block_number += 1;
      }
    }
      
    // In the case the remaining amount of space in buffer is less than amount of space in temporary buffer
    if (len - buf_starting_idx < temp_buf_ending_idx - temp_buf_starting_idx + 1) {
      // Adjust size of the temp buffer as needed in this case
      temp_buf_ending_idx = len - buf_starting_idx - 1;
    }
    else {
      temp_buf_ending_idx = JBOD_BLOCK_SIZE - 1;
    }

    overwrite_to_old(buf_starting_idx, temp_buf_starting_idx, temp_buf_ending_idx, len, buf, temp_buf);

    // Update buffer start index
    buf_starting_idx += (temp_buf_ending_idx - temp_buf_starting_idx) + 1;

    // Reset temp_buf bounds
    temp_buf_starting_idx = 0;
  }
  
  return len;
}


// Overwrite old buffer with temporary buffer
void overwrite_to_old(int buf_starting_idx, int temp_buf_starting_idx, int temp_buf_ending_idx, int buf_len, uint8_t *buf, uint8_t *temp_buf) {
  for (int i = 0; i <= temp_buf_ending_idx - temp_buf_starting_idx; i++) {
    buf[buf_starting_idx + i] = temp_buf[temp_buf_starting_idx + i];

    // If the current index in buf is the last one stop
    if (buf_starting_idx + i == buf_len - 1) {
      return;
    }
  }
}


// Overwrite temporary buffer with old buffer
void overwrite_to_new(int buf_starting_idx, int temp_buf_starting_idx, int buf_len, const uint8_t *buf, uint8_t *temp_buf) {
  for (int i = 0; i <= JBOD_BLOCK_SIZE - 1 - temp_buf_starting_idx; i++) {
    temp_buf[temp_buf_starting_idx + i] = buf[buf_starting_idx + i];

    // If the current index in buf is the last one stop
    if (buf_starting_idx + i == buf_len - 1) {
      return;
    }
  }
}


int mdadm_write(uint32_t addr, uint32_t len, const uint8_t *buf) {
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
  int disk_number = addr / JBOD_DISK_SIZE;
  int block_number  = (addr % JBOD_DISK_SIZE) / JBOD_BLOCK_SIZE;
  int temp_buf_starting_idx = addr - (disk_number * JBOD_DISK_SIZE) - (block_number * JBOD_BLOCK_SIZE);
  int buf_starting_idx = 0;
  
  // Set the I/O position of JBOD
  jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
  jbod_operation(((block_number << 24) | JBOD_SEEK_TO_BLOCK), NULL);

  while (buf_starting_idx < len) {
    // If the block is in our cache it is read into temp_buf, otherwise it is manually read with JBOD
    if ((cache_enabled()) && (cache_lookup(disk_number, block_number, temp_buf) == 1)) {
      overwrite_to_new(buf_starting_idx, temp_buf_starting_idx, len, buf, temp_buf);
      jbod_operation(JBOD_WRITE_BLOCK, temp_buf);
      // Now add the update the block in the cache
      cache_update(disk_number, block_number, temp_buf);
      // If we passed the final block in a disk move to the next disk
      if (block_number == JBOD_NUM_BLOCKS_PER_DISK-1) {
	disk_number += 1;
	block_number = 0;
	jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
      }
      else {
	block_number += 1;
      }
    }
    else {
      jbod_operation(JBOD_READ_BLOCK, temp_buf);
      overwrite_to_new(buf_starting_idx, temp_buf_starting_idx, len, buf, temp_buf);
      /* The JBOD read operation we called moved the I/O position to the next block
      so we have to reset the I/O position to the block we originally wanted to write to */
      jbod_operation(((block_number << 24) | JBOD_SEEK_TO_BLOCK), NULL);
      jbod_operation(JBOD_WRITE_BLOCK, temp_buf);
      // Now add the block to the cache
      cache_insert(disk_number, block_number, temp_buf);
      // If we passed the final block in a disk move to the next disk
      if (block_number == JBOD_NUM_BLOCKS_PER_DISK-1) {
	disk_number += 1;
	block_number = 0;
	jbod_operation(((disk_number << 20) | JBOD_SEEK_TO_DISK), NULL);
      }
      else {
	block_number += 1;
      }
    }

    // Update buffer start index
    buf_starting_idx += (JBOD_BLOCK_SIZE - temp_buf_starting_idx);

    // Reset temp_buf bounds
    temp_buf_starting_idx = 0;
  }
  
  return len;
}
/*CWD /home/cmpsc311/Desktop/Assignments/sp25-lab4-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp25-lab4-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp25-lab4-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp25-lab4-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp25-lab4-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp25-lab4-mvelak */
/*CWD /home/cmpsc311/Desktop/Assignments/sp25-lab4-mvelak */
