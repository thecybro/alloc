#ifndef ALLOC_H
#define ALLOC_H

#include<stddef.h>
#include<stdbool.h>

/* The size here only indicates the size of
 * data this header block holds, it doesn't
 * say anything about the size of this header
 * itself, so we can use size freely to see
 * if any data fits, and update other fields on 
 * the header (this block) to know more about
 * this block
 */ 
typedef struct Block {
	size_t size;
	struct Block *next;
	bool is_free;
} block_t;

void *my_alloc(size_t size);
void my_free(void *ptr);
void heap_dump(void); 

#endif
