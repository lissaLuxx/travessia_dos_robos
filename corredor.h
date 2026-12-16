#pragma once

#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>

#include "robo.h"

#define CAPACIDADE_CORREDOR 3

typedef struct{
	pthread_mutex_t mutex; //para ver se tá liberado no sentido do robo
	pthread_cond_t filaEsperaSentido[2]; //0 = Sentido A para B e 1 = Sentido B para A
	sem_t vagasLivres;

	Sentido sentidoAtualCorredor;
	int qtdRobosAutorizados;
	int qtdRobosNoCorredor;
	int qtdAguardando[2];
	int autorizacoesRestantesDessaVez;

}Corredor;

extern Corredor corredorGlobal;
extern int robosConcluidos;

bool iniciarCorredor(void);
bool sentidoPodeSerAutorizado(Corredor *corredor, Sentido sentido);
void definirProximoSentido(Corredor *corredor, Sentido sentidoQueSaiu);
void solicitarAcesso(Robo *robo);
void entrarCorredor(Robo* robo);
void sairCorredor(Robo* robo);
void liberarAcesso(Robo *robo);
bool iniciarControleEstado(void);
bool finalizarControleEstado(void);
bool aguardarControleEstado(void);
void liberarControleEstado(void);
void imprimirEstado(int concluidos);
void exibirEstado(void);
