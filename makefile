FLAGS := -Wall -pthread
FONTES := main.c robo.c corredor.c util.c
QTD_ROBOS ?= 32


.PHONY: hellomake run exeRobos

hellomake:
	@gcc $(FLAGS) $(FONTES) -o corredor

run: hellomake
	@./corredor $(QTD_ROBOS)

exeRobos: hellomake
	valgrind -q --leak-check=full ./corredor $(QTD_ROBOS)
