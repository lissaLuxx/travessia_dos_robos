


.PHONY: hellomake run

hellomake:
	@gcc main.c -o corredor

run:
	@@gcc main.c -o corredor; \
	make && ./corredor

test:
	
