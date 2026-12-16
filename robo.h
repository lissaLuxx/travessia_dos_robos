#pragma once

#include <pthread.h>

#include "util.h"

typedef struct {
	int id;
	Sentido sentido;
	long intervaloSolicitarAcesso;
	long tempoCorredor;
	pthread_t thread;
}Robo;

void criarRobo(Robo *robo, int id, unsigned int *valorAleatorio);
void aguardarEntrada(Robo *robo);
void moverRobo(Robo *robo);
void *finalizarRobo(Robo *robo);
void *executarRobo(void *argumento);
