#pragma once


#include <stdio.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <stdbool.h>
#include <errno.h>

//Parte Marcos

#define TEMPO_MINIMO 0
#define TEMPO_MAXIMO 1000000 //microsegundos = 1 segundo
#define CAPACIDADE_CORREDOR 3
#define LIMITE_AUTORIZADOS_POR_SENTIDO 6



typedef enum{
	SENTIDO_A_PARA_B = 1,
	LIVRE = 0,
	SENTIDO_B_PARA_A = -1,
}Sentido;

typedef struct {
	int id;
	Sentido sentido;
	long intervaloSolicitarAcesso;
	long tempoCorredor;
	pthread_t thread;
}Robo;

typedef struct{
	pthread_mutex_t mutex; //para ver se tá liberado no sentido do robo
	pthread_cond_t filaEsperaSentido[2]; //0 = Sentido A para B e 1 = Sentido B para A
	sem_t vagasLivres;

	Sentido sentidoAtualCorredor;
	int qtdRobosAutorizados;
	int qtdRobosNoCorredor;
	int qtdAguardando[2];
	int autorizacoesRestantesDessaVez; //Acho que precisa para evitar o starvation, mas pode tirar se nao precisar. É para ter um limite. Tipo, podem ser autorizados no máximo 6 de um sentido em sequência e depois troca o sentido.

}Corredor;

static Corredor corredorGlobal; // CORREDOR GLOBAL // deveria ser global?

void exibirEstado(void);

long geradorTempoAleatorio(unsigned int *valorAleatorio){
	return TEMPO_MINIMO + rand_r(valorAleatorio) % (TEMPO_MAXIMO - TEMPO_MINIMO + 1);
}

void criarRobo(Robo *robo, int id, unsigned int *valorAleatorio){
	robo->id = id;
	robo->sentido = rand_r(valorAleatorio) % 2 == 0 ? SENTIDO_A_PARA_B : SENTIDO_B_PARA_A;
	robo->intervaloSolicitarAcesso = geradorTempoAleatorio(valorAleatorio);
	robo->tempoCorredor = geradorTempoAleatorio(valorAleatorio); 
}

void aguardarEntrada(Robo *robo){
	usleep(robo->intervaloSolicitarAcesso);
}

int indiceSentidoVetor(Sentido sentido){
	return sentido == SENTIDO_A_PARA_B ? 0 : 1;
}

bool sentidoPodeSerAutorizado(Corredor *corredor, Sentido sentido){
	if(corredor->sentidoAtualCorredor == LIVRE){
		return true;
	}
	if(corredor->sentidoAtualCorredor != sentido){
		return false;
	}
	int indiceOutroSentido = indiceSentidoVetor(-sentido);
	// Ninguem do outro sentido ta esperando para entra ou ainda tem autorizacoes restantes dessa vez (o limite maximo de 6 que tá lá em cima no define)
	return corredor->qtdAguardando[indiceOutroSentido] == 0 || corredor->autorizacoesRestantesDessaVez > 0 ;
}


//gustavo

// A função serve pra quando o corredor esvaziar, descobrir qual o proximo sentido
void definirProximoSentido(Corredor *corredor, Sentido sentidoQueSaiu){
	int indiceDeQuemSaiu = indiceSentidoVetor(sentidoQueSaiu);
	int indiceDoOutro = indiceSentidoVetor(-sentidoQueSaiu);

	if(corredor->qtdAguardando[indiceDoOutro] > 0){
		// Tem alguém do outro lado: a seta vira para ele
		corredor->sentidoAtualCorredor = (Sentido)(-sentidoQueSaiu);
		corredor->autorizacoesRestantesDessaVez = LIMITE_AUTORIZADOS_POR_SENTIDO;
		pthread_cond_signal(&corredor->filaEsperaSentido[indiceDoOutro]);
	}
	else if(corredor->qtdAguardando[indiceDeQuemSaiu] > 0){
		// Ninguém do outro lado, mas tem do mesmo: a seta continua
		corredor->sentidoAtualCorredor = sentidoQueSaiu;
		corredor->autorizacoesRestantesDessaVez = LIMITE_AUTORIZADOS_POR_SENTIDO;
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

//fim gustavo

//TODO: adicionar headers e arquivos de funcao

void sairCorredor(Robo* robo){

	Corredor* corredor = &corredorGlobal;


	printf("Robo %i saindo do corredor.\n", robo -> id);

	pthread_mutex_lock(&corredor->mutex);

	corredor -> qtdRobosNoCorredor --;

	pthread_mutex_unlock(&corredor->mutex);

	liberarAcesso(robo);
}

void moverRobo(Robo *robo){
	usleep(robo->tempoCorredor);
}

void entrarCorredor(Robo* robo) {

	Corredor* corredor = &corredorGlobal;

	sem_wait(&(corredor -> vagasLivres));

	pthread_mutex_lock(&corredor->mutex);

	printf("Robo %i entrando no corredor.\n", robo -> id);



	corredor -> qtdRobosNoCorredor ++;

	pthread_mutex_unlock(&corredor->mutex);
 exibirEstado();


	moverRobo(robo);

	sairCorredor(robo);	
}
// Elise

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
		corredor->sentidoAtualCorredor = sentido;
	}
	if(corredor->autorizacoesRestantesDessaVez > 0){
		corredor->autorizacoesRestantesDessaVez--;
	}

	if(corredor->qtdAguardando[indiceVetor]>0 && sentidoPodeSerAutorizado(corredor, sentido)){
		pthread_cond_signal(&corredor->filaEsperaSentido[indiceVetor]);
	}

	//	sem_wait(&corredor->vagasLivres);


	pthread_mutex_unlock(&corredor->mutex);


	entrarCorredor(robo);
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
		return false;
	}
	for(int i = 0; i<2; ++i){
		corredor->qtdAguardando[i] = 0;
		if(pthread_cond_init(&corredor->filaEsperaSentido[i], NULL)!=0){
			return false;
		}
	}

	return true;
}

// Parte Pedro
static sem_t semaforoEstado;
static int robosConcluidos = 0;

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

static bool aguardarControleEstado(void){
    while(sem_wait(&semaforoEstado)!=0){
        if(errno != EINTR){
            perror("Erro ao aguardar o semaforo de estado");
            return false;
        }
    }

    return true;
}

static void liberarControleEstado(void){
    if(sem_post(&semaforoEstado)!=0){
        perror("Erro ao liberar o semaforo de estado");
    }
}

static void imprimirEstado(int concluidos){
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

void finalizarRobo(Robo *robo){
    if(!aguardarControleEstado()){
        return;
    }

    robosConcluidos++;
    printf("Robo %d concluiu a travessia.\n", robo->id);
    imprimirEstado(robosConcluidos);
    liberarControleEstado();
}

void *executarRobo(void *argumento){
    Robo *robo = (Robo *)argumento;

    printf("Robo %d criado.\n", robo->id);

    aguardarEntrada(robo);
    solicitarAcesso(robo);
    finalizarRobo(robo);

    return NULL;
}

//fim Parte Marcos

// Parte Elise

/*
   void entrarCorredor(Robo* robo) {

   Corredor* corredor = &corredorGlobal;

   sem_wait(&(corredor -> vagasLivres));
   pthread_mutex_lock(&(corredor -> mutex));

   corredor -> sentidoAtualCorredor = robo -> sentido;
   corredor -> qtdRobosNoCorredor ++; 

   pthread_mutex_unlock(&(corredor -> mutex));	

   }
   */
