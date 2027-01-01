#include<stdint.h>
#include<stdio.h>

#include "alloc.h"

/* Static heap size of 1KB = 1024 bytes */
static _Alignas(max_align_t) unsigned char heap[1024];
/* The first header block on the heap */
static block_t* head = NULL;

/* We need to round up the bytes to properly align
 * it to the strictest alignment for our machine
 * For example 16 bytes on x86
 *
 * _Alignof() gives us the required alignment
 * which is typically a multiple of 4, 8 or 16
 * which the CPU can retrieve in one go and work
 * with efficiently, but if we didn't align it
 * properly, the CPU has to access the bytes 
 * multiple times to get all required bytes, which
 * is slow, inefficient and in some stricter CPUS,
 * CPU might even refuse it and give hardware level
 * error
 */
static size_t rounded_up(size_t size) {
	size_t align = _Alignof(max_align_t);
	/* Here, say we got 16 in align,
	 * and say the size user gave is 5,
	 * so size + align - 1 becomes 20 (5+16-1)
	 * and doing 20 / 16 gives us 1,
	 * but we want it to round up to multiple of
	 * 16 higher than size, so we multiply by align (16)
	 * so.. size 5 gives us 16 (right)
	 *
	 * similarly, we are doing - 1 to account for size
	 * already being multiple of 16, 
	 * for example we got 16 as size
	 * so our calculation would have had become (16+16)/16*16
	 * resulting in 32 (32/16=2, 2*16=32),
	 * which is obviously a wrong answer.
	 *
	 * But you might wonder like.. wont subtracting 1 affect
	 * other numbers.. NO
	 *
	 * say we got 17 as size (we want 32 because it's the 
	 * multiple of 16 higher than 17)
	 * so 17+16-1 = 32, 32/16=2, 2*16 = 32
	 * which is exactly as we want
	 *
	 * similarly, if we got 31 (we want 32),
	 * 31+16-1=48, 48/16=2, 2*16=32 (exactly what we want)
	 * */
	return (size + align - 1) / align * align;
}

void *my_alloc(size_t size) {
	size = rounded_up(size);
	/* We dont want to allocate 0 bytes or bytes
	 * bigger than our heap itself
	 */ 
	if (size==0 || size > sizeof(heap)) return NULL;
	size_t header = rounded_up(sizeof(block_t));

	/* If head==NULL, we haven't allocated anything yet,
	 * so we mark entire heap as a giant free block
	 */ 
	if (head==NULL) {
		head = (block_t*)heap;		
		/* size field of any header only holds the size of
		 * the data, excluding the size of the header
		 * itself, because size of header doesn't change
		 * so we dont need to store it anywhere
		 */ 
		head->size = sizeof(head) - header;
		/* Since there can't be any more blocks after this
		 * because it already covers the whole heap
		 * we mark next as NULL to indicate there aren't
		 * any blocks (or nothing) left to allocate to
		 */ 
		head->next = NULL; 
		/* We haven't allocated anything on this block
		 * yet, so mark it free
		 */ 
		head->is_free = true; 
	}

	/* Keep reading the next blocks until we get a NULL
	 * block, meaning we haven't reached end of heap
	 */ 
	for (block_t* blk = head; blk != NULL; blk = blk->next){
		/* This block is not NULL, so we check if it's
		 * free or not and also whether or not the its size
		 * is enough for us to store the current required 
		 * bytes, if either doesn't meet,
		 * we check next block
		 *
		 * And the reason we only check the block's size
		 * and not also the header because this block
		 * already has a header and we are just trying
		 * to see if the data fits here;
		 * we can just update info of the header without
		 * having to reallocate it
		 */ 
		if (!blk->is_free || blk->size < size) continue;

		/* The block's size is greater than our requested
		 * size, so we can subtract requested size from
		 * block's size and see if the remaining
		 * space is enough for our header.
		 *
		 * If this check succeeds, we are ready to split
		 * this block and put our header + requested size
		 * onto the split part and mark the remaining
		 * area as next block on this block's header
		 */ 
		if (blk->size - size > header) {
			/* Mark the rest (place after header+size)
			 * as the remaining place or a free block
			 *
			 * We must treak this block as a pointer
			 * and move it by header+size bytes
			 * and treat the remaining room as a
			 * block_t block
			 */ 
			block_t *rem = (block_t*)((unsigned char*)blk+header+size);

			/* We will take the current requested size 
			 * + size of our header, so the space
			 * remaining after these is the size of
			 * the remaining space
			 */ 
			rem->size = blk->size - size - header;
			/* We have split the block and */
			rem->is_free = true;
			rem->next = blk->next;

			/* The size of our current allocated (after
			 * splitting ) block is the requested size
			 * 
			 * Once again.. we dont need to store the 
			 * size of the header because it already
			 * been acounted for
			 */ 
			blk->size=size;
			/* The next block is whatever remains after
			 * we split this block
			 */ 
			blk->next=rem;
		}
		/* We know that this block was free and the size
		 * was also enough, so we mark this block as
		 * allocated (not free)
		 */ 
		blk->is_free = false;

		/* We allocated this block, so our data is
		 * at position of the starting of this
		 * block+its header
		 *
		 * We return pointer to the allocated data,
		 * not its header because we dont want users
		 * to write to the header of this block
		 * which they will if we gave them pointer
		 * to this header instead of their allocated
		 * space
		 */ 
		return (unsigned char*)blk+header;

	}
	/* If we didn't return from the loop;
	 * that means we couldn't find any block to allocate
	 * data to
	 */ 
	return NULL;
}

void my_free(void *ptr) {		
	size_t header = rounded_up(sizeof(block_t));

	/* We aren't gonna continue if
	 * user has given a null pointer
	 */ 
	if (ptr == NULL) return;

	block_t *block = (block_t*)((unsigned char*)ptr-header);

	/* We are not gonna attempt to free if 
	 * we dont even have any blocks allocated
	 * yet
	 * Or if the block is already free
	 */ 
	if (head == NULL || block->is_free) return;
	
	/* Mark this block free */
	block->is_free = true;

	/* Now loop through to see if any 2 consecutive
	 * blocks are free, if they are;
	 * make the first free block's size include that of 
	 * the second block and its header,
	 * and mark the next block as the block which was
	 * previously the next of the next block
	 *
	 * So now, if block 1 and 2 were both free,
	 * block 1's size = block 2's size + its header
	 * block 1's next = block 2's next
	 *
	 * This way we merged those 2 blocks ig?
	 */ 
	for (block_t* blk = head; blk != NULL; blk = blk->next) {
		/* Merge only if 2 consecutive blocks are
		 * free
		 */
		block_t *next = blk->next;
		
		if ((blk->is_free) && (next != NULL) && (next->is_free)) {
			/* Make its size span one header and size 
			 * of next block
			 */ 
			blk->size += (header + next->size);	

			/* Now make the next of current block,
			 * the next of the another block,
			 * this way, we have now overwritten
			 * the next block and merged it with
			 * our current block
			 */ 
			blk->next = next->next;
		}
	}

	/* We have finished freeing and merging (in ideal scenario)
	 * so exit the function now
	 */ 
	return;
}

/* To inspect the heap */
void heap_dump(void) {
	for (block_t *b = head; b != NULL; b = b->next) {
		printf("Block at %p, size=%zu, free=%d, next=%p\n\n",
			(void*)b, b->size, b->is_free, (void*)b->next
		);
	}

	return;
}
