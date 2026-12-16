#include <stdlib.h>

#include "util.h"

long geradorTempoAleatorio(unsigned int *valorAleatorio){
	return TEMPO_MINIMO + rand_r(valorAleatorio) % (TEMPO_MAXIMO - TEMPO_MINIMO + 1);
}

int indiceSentidoVetor(Sentido sentido){
	return sentido == SENTIDO_A_PARA_B ? 0 : 1;
}
