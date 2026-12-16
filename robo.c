#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#include "robo.h"
#include "util.h"
#include "corredor.h"

void criarRobo(Robo *robo, int id, unsigned int *valorAleatorio){
	robo->id = id;
	robo->sentido = rand_r(valorAleatorio) % 2 == 0 ? SENTIDO_A_PARA_B : SENTIDO_B_PARA_A;
	robo->intervaloSolicitarAcesso = geradorTempoAleatorio(valorAleatorio);
	robo->tempoCorredor = geradorTempoAleatorio(valorAleatorio); 
}

void aguardarEntrada(Robo *robo){
	usleep(robo->intervaloSolicitarAcesso);
}

void moverRobo(Robo *robo){
	usleep(robo->tempoCorredor);
}

void *finalizarRobo(Robo *robo){
    if(!aguardarControleEstado()){
        pthread_exit(NULL);
    }

    robosConcluidos++;
    printf("Robo %d concluiu a travessia.\n", robo->id);
    imprimirEstado(robosConcluidos);
    liberarControleEstado();
	
    pthread_exit(NULL);
    return NULL;
}

void *executarRobo(void *argumento){
    Robo *robo = (Robo *)argumento;

    printf("Robo %d criado.\n", robo->id);

    aguardarEntrada(robo);
    solicitarAcesso(robo);
	entrarCorredor(robo);
	moverRobo(robo);
	sairCorredor(robo);	
	liberarAcesso(robo);
    finalizarRobo(robo);
    return NULL;
}
