#include <stdio.h>
#include <stdint.h>

#define size_t uint64_t


int main (int argc, char * argv[]) {

	int dec = 1;
	size_t elements = 0;

	if (argc > 1) {

		size_t tam = sizeof(argv[1])/sizeof(argv[1][0]);
		for (int i = tam - 1; i > -1; i--) {
			if (argv[1][i] < '0' || argv[1][i] > '9') continue;
			
			elements += (argv[1][i] - '0') * dec;
			dec *= 10;
		}
	

	}

	printf("%i \n", elements);

	return 0;
}
