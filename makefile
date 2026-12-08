FLAGS := -Wall


.PHONY: hellomake run

hellomake:
	@gcc $(FLAGS) main.c -o corredor

run:
	@@gcc main.c -o corredor; \
	make && ./corredor

test:
	
