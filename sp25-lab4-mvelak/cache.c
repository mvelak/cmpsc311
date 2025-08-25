#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "cache.h"


static cache_entry_t *cache = NULL;
static int cache_size = 0;
static int clock = 0;
static int num_queries = 0;
static int num_hits = 0;


int cache_create(int num_entries) {
  // Failure if we have an existing cache
  if (cache != NULL) {
    return -1;
  }
  // Invalid parameters
  else if ((num_entries > 4096) || (num_entries < 2)) {
    return -1;
  }

  cache_size = num_entries;
  cache = (cache_entry_t *) malloc(sizeof(cache_entry_t) * cache_size);
  
  // All the cache entries should be invalid initially
  for (int i=0; i<cache_size; i++) {
    (cache+i)->valid = false;
  }
  
  return 1;
}


int cache_destroy(void) {
  // Failure if there is no cache to destroy
  if (cache == NULL) {
    return -1;
  }
  
  free(cache);
  cache = NULL;
  cache_size = 0;
  
  return 1;
}


int cache_lookup(int disk_num, int block_num, uint8_t *buf) {
  // Pointers can't be null otherwise risk of seg fault
  if (cache == NULL || buf == NULL) {
    return -1;
  }
  // Disk and block numbers must be valid
  if (disk_num > 16 || disk_num < 0 || block_num > 256 || block_num < 0) {
    return -1;
  }
  // Cache cannot be empty
  if (cache->valid == false){
    return -1;
  }

  clock += 1;
  num_queries += 1;

  // Iterate through the cache until we find the requested block to read
  for (int i=0; i<cache_size; i++) {
    // When we find the requested block copy it into our buffer parameter and update access time for the block
    if (((cache+i)->valid) && ((cache+i)->disk_num == disk_num) && ((cache+i)->block_num == block_num)) {
      memcpy(buf, (cache+i)->block, JBOD_BLOCK_SIZE);
      (cache+i)->access_time = clock;
      num_hits += 1;
      return 1;
    }    
  }

  // Failure if the requested block couldn't be found
  return -1;
}

void cache_update(int disk_num, int block_num, const uint8_t *buf) {
  // Pointers can't be null otherwise risk of seg fault
  if (cache == NULL || buf == NULL) {
    return;
  }
  // Disk and block numbers must be valid
  if (disk_num > 16 || disk_num < 0 || block_num > 256 || block_num < 0) {
    return;
  }
  // Cache cannot be empty
  if (cache->valid == false){
    return;
  }

  clock += 1;

  // Iterate through the cache until we find the requested block to update
  for (int i=0; i<cache_size; i++) {
    if (((cache+i)->valid) && ((cache+i)->disk_num == disk_num) && ((cache+i)->block_num == block_num)) {
      memcpy((cache+i)->block, buf, JBOD_BLOCK_SIZE);
      (cache+i)->access_time = clock;
    } 
  }
}


int cache_insert(int disk_num, int block_num, const uint8_t *buf) {
  // Pointers can't be null otherwise risk of seg fault
  if (cache == NULL || buf == NULL) {
    return -1;
  }
  // Disk and block numbers must be valid
  if (disk_num > 16 || disk_num < 0 || block_num > 256 || block_num < 0) {
    return -1;
  }
  
  clock += 1;

  int lru_idx = 0;
  int lru_access_time = cache->access_time;

  // Iterate and find the LRU block, or first invalid block if the cache has not been filled yet
  for (int i=0; i<cache_size; i++) {
    // Unfilled cache case, can insert without checking rest of array
    if ((cache+i)->valid == false) {
      // All fields need to be set since the struct is initially filled with garbage data
      (cache+i)->valid = true;
      (cache+i)->disk_num = disk_num;
      (cache+i)->block_num = block_num;
      memcpy((cache+i)->block, buf, JBOD_BLOCK_SIZE);
      (cache+i)->access_time = clock;
      return 1;
    }

    // Inserting an existing entry should fail
    if (((cache+i)->valid == true) && ((cache+i)->disk_num == disk_num) && (cache+i)->block_num == block_num) {
      return -1;
    } 

    // LRU case, where we update the LRU index
    if ((cache+i)->access_time < lru_access_time) {
      lru_idx = i;
      lru_access_time = (cache+i)->access_time;
    } 
  }

  // Replace LRU block with the new block
  (cache+lru_idx)->disk_num = disk_num;
  (cache+lru_idx)->block_num = block_num;
  memcpy((cache+lru_idx)->block, buf, JBOD_BLOCK_SIZE);
  (cache+lru_idx)->access_time = clock;
  
  return 1;
}


bool cache_enabled(void) {
  if (cache_size > 2) {
    return true;
  }
  return false;
}


void cache_print_hit_rate(void) {
  fprintf(stderr, "Hit rate: %5.1f%%\n", 100 * (float) num_hits / num_queries);
}
