#pragma once

#define TEMPO_MINIMO 0
#define TEMPO_MAXIMO 1000000 //microsegundos = 1 segundo

typedef enum{
	SENTIDO_A_PARA_B = 1,
	LIVRE = 0,
	SENTIDO_B_PARA_A = -1,
}Sentido;

long geradorTempoAleatorio(unsigned int *valorAleatorio);
int indiceSentidoVetor(Sentido sentido);
