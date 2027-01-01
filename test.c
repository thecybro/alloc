/* A simple test for the allocator */
#include<assert.h>
#include<string.h>
#include<stdio.h>
#include "alloc.h"

int main(void) {
    printf("Starting..\n");
    unsigned char *a = my_alloc(5);
	unsigned char *b = my_alloc(16);	
	unsigned char *c = my_alloc(32);

	printf("Test1\n");
	assert(a != NULL && b != NULL && c != NULL);	
	assert(a != b && a != c && b != c);

	printf("Setting memory..\n");
	memset(a, 1, 5);
	memset(b, 2, 16);
	memset(c, 3, 16);

	printf("Test2\n");
	assert(a[0] == 1 && a[4] == 1);

	printf("Test3\n");
	assert(my_alloc(5000) == NULL);

	printf("Freeing now..\n");
	my_free(a);
	printf("a done\n");
	my_free(b);
	printf("b done\n");
	my_free(c);
	printf("c done\n");

	printf("Now heap dumping..\n");
	heap_dump();	

	return 0;
}
