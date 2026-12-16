#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "corredor.h"
#include "util.h"

Corredor corredorGlobal; // CORREDOR GLOBAL // deveria ser global?

bool sentidoPodeSerAutorizado(Corredor *corredor, Sentido sentido){
	if(corredor->sentidoAtualCorredor == LIVRE){
		return true;
	}
	if(corredor->sentidoAtualCorredor != sentido){
		return false;
	}
	int indiceOutroSentido = indiceSentidoVetor(-sentido);
	return corredor->qtdAguardando[indiceOutroSentido] == 0 || corredor->autorizacoesRestantesDessaVez > 0 ;
}


// A função serve pra quando o corredor esvaziar, descobrir qual o proximo sentido
void definirProximoSentido(Corredor *corredor, Sentido sentidoQueSaiu){
	int indiceDeQuemSaiu = indiceSentidoVetor(sentidoQueSaiu);
	int indiceDoOutro = indiceSentidoVetor(-sentidoQueSaiu);

	if(corredor->qtdAguardando[indiceDoOutro] > 0){
		// Tem alguém do outro lado: a seta vira para ele
		corredor->sentidoAtualCorredor = (Sentido)(-sentidoQueSaiu);
		corredor->autorizacoesRestantesDessaVez = CAPACIDADE_CORREDOR;
		pthread_cond_signal(&corredor->filaEsperaSentido[indiceDoOutro]);
	}
	else if(corredor->qtdAguardando[indiceDeQuemSaiu] > 0){
		// Ninguém do outro lado, mas tem do mesmo: a seta continua
		corredor->sentidoAtualCorredor = sentidoQueSaiu;
		corredor->autorizacoesRestantesDessaVez = CAPACIDADE_CORREDOR;
		pthread_cond_signal(&corredor->filaEsperaSentido[indiceDeQuemSaiu]);
	}
	else{
		// Ninguém esperando: corredor livre
		corredor->sentidoAtualCorredor = LIVRE;
	}
}

void liberarAcesso(Robo *robo){
	Corredor *corredor = &corredorGlobal;

	sem_post(&corredor->vagasLivres);

	pthread_mutex_lock(&corredor->mutex);

	corredor->qtdRobosAutorizados--;

	if(corredor->qtdRobosAutorizados == 0){
		printf("[SISTEMA] Corredor liberado\n");
		definirProximoSentido(corredor, robo->sentido);
	}

	pthread_mutex_unlock(&corredor->mutex);
}


void sairCorredor(Robo* robo){

	Corredor* corredor = &corredorGlobal;


	printf("Robo %i saindo do corredor.\n", robo -> id);

	pthread_mutex_lock(&corredor->mutex);

	corredor -> qtdRobosNoCorredor --;

	pthread_mutex_unlock(&corredor->mutex);

	
}

void entrarCorredor(Robo* robo) {

	Corredor* corredor = &corredorGlobal;

	while(sem_wait(&(corredor -> vagasLivres)) != 0){
		if(errno != EINTR){
			perror("Erro ao aguardar vaga no corredor");
			exit(EXIT_FAILURE);
		}
	}

	pthread_mutex_lock(&corredor->mutex);

	printf("Robo %i entrando no corredor.\n", robo -> id);

	corredor -> qtdRobosNoCorredor ++;

	pthread_mutex_unlock(&corredor->mutex);
 	exibirEstado();

}

void solicitarAcesso(Robo *robo){
	Corredor *corredor = &corredorGlobal;
	Sentido sentido = robo->sentido;
	int indiceVetor = indiceSentidoVetor(sentido);

	printf("Robo %d aguardando autorização no sentido %s\n", robo->id, sentido == SENTIDO_A_PARA_B ? "A -> B": "B -> A");


	pthread_mutex_lock(&corredor->mutex);

	bool existeFila = corredor->qtdAguardando[indiceVetor] > 0;
	corredor->qtdAguardando[indiceVetor]++;

	bool autorizado = !existeFila && sentidoPodeSerAutorizado(corredor, sentido);


	while (!autorizado){


		pthread_cond_wait(&corredor->filaEsperaSentido[indiceVetor], &corredor->mutex);
		autorizado = sentidoPodeSerAutorizado(corredor, sentido);

	}


	corredor->qtdAguardando[indiceSentidoVetor(robo -> sentido)]--;
	corredor->qtdRobosAutorizados++;

	if(corredor->sentidoAtualCorredor == LIVRE){
		corredor->autorizacoesRestantesDessaVez = 0;
		corredor->sentidoAtualCorredor = sentido;
	}
	if(corredor->autorizacoesRestantesDessaVez > 0){
		corredor->autorizacoesRestantesDessaVez--;
	}

	if(corredor->qtdAguardando[indiceVetor]>0 && sentidoPodeSerAutorizado(corredor, sentido)){
		pthread_cond_signal(&corredor->filaEsperaSentido[indiceVetor]);
	}

	pthread_mutex_unlock(&corredor->mutex);


	
}

bool iniciarCorredor(){
	Corredor *corredor = &corredorGlobal;
	corredor->sentidoAtualCorredor = LIVRE;
	corredor->qtdRobosAutorizados = 0;
	corredor->qtdRobosNoCorredor = 0;
	corredor->autorizacoesRestantesDessaVez = 0;

	if(pthread_mutex_init(&corredor->mutex, NULL) != 0){
		return false;
	}
	if(sem_init(&corredor->vagasLivres, 0, CAPACIDADE_CORREDOR) != 0){
		pthread_mutex_destroy(&corredor->mutex);
		return false;
	}
	for(int i = 0; i<2; ++i){
		corredor->qtdAguardando[i] = 0;
		if(pthread_cond_init(&corredor->filaEsperaSentido[i], NULL)!=0){
			for(int j = 0; j<i; ++j){
				pthread_cond_destroy(&corredor->filaEsperaSentido[j]);
			}
			sem_destroy(&corredor->vagasLivres);
			pthread_mutex_destroy(&corredor->mutex);
			return false;
		}
	}

	return true;
}

static sem_t semaforoEstado;
int robosConcluidos = 0;

bool iniciarControleEstado(void){
    robosConcluidos = 0;
    if(sem_init(&semaforoEstado, 0, 1)!=0){
        perror("Erro ao iniciar o semaforo de estado");
        return false;
    }

    return true;
}

bool finalizarControleEstado(void){
    if(sem_destroy(&semaforoEstado)!=0){
        perror("Erro ao liberar o semaforo de estado");
        return false;
    }

    return true;
}

bool aguardarControleEstado(void){
    while(sem_wait(&semaforoEstado)!=0){
        if(errno != EINTR){
            perror("Erro ao aguardar o semaforo de estado");
            return false;
        }
    }

    return true;
}

void liberarControleEstado(void){
    if(sem_post(&semaforoEstado)!=0){
        perror("Erro ao liberar o semaforo de estado");
    }
}

void imprimirEstado(int concluidos){
    Corredor *corredor = &corredorGlobal;

    pthread_mutex_lock(&corredor->mutex);

    Sentido sentido = corredor->sentidoAtualCorredor;
    int noCorredor = corredor->qtdRobosNoCorredor;
    int autorizados = corredor->qtdRobosAutorizados;
    int aguardandoAB = corredor->qtdAguardando[0];
    int aguardandoBA = corredor->qtdAguardando[1];

    pthread_mutex_unlock(&corredor->mutex);

    const char *nomeSentido =
        sentido == SENTIDO_A_PARA_B ? "A -> B" :
        sentido == SENTIDO_B_PARA_A ? "B -> A" :
        "Livre";

	flockfile(stdout);
    printf("\n--- Estado do corredor ---\n");
    printf("Sentido atual: %s\n", nomeSentido);
    printf("Robos no corredor: %d/%d\n", noCorredor, CAPACIDADE_CORREDOR);
    printf("Robos autorizados (inclui os aguardando vaga): %d\n", autorizados);
    printf("Aguardando A -> B: %d\n", aguardandoAB);
    printf("Aguardando B -> A: %d\n", aguardandoBA);
    printf("Robos concluidos: %d\n", concluidos);
    printf("--------------------------\n");
    funlockfile(stdout);
    
}

void exibirEstado(void){
    if(!aguardarControleEstado()){
        return;
    }

    imprimirEstado(robosConcluidos);
    liberarControleEstado();
}
