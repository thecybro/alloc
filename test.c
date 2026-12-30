/* A simple test for the allocator */
#include<assert.h>
#include<string.h>
#include "alloc.h"

int main() {
	unsigned char *a = my_alloc(5);
	unsigned char *b = my_alloc(16);
	
	assert(a != NULL && b != NULL && a != b);
	
	memset(a, 1, 16);
	memset(b, 2, 16);

	assert(a[0] == 1 && a[4] == 1);

	assert(my_alloc(5000) == NULL);

	return 0;
}
