#include <stdio.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <stdbool.h>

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

static Corredor corredorGlobal;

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
	return corredor->qtdAguardando[indiceOutroSentido] == 0 || corredor->autorizacoesRestantesDessaVez > 0;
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

	corredor->qtdAguardando[indiceVetor]--;
	corredor->qtdRobosAutorizados++;

	if(corredor->sentidoAtualCorredor == LIVRE){
		corredor->sentidoAtualCorredor = sentido;
	}
	else if(corredor->autorizacoesRestantesDessaVez > 0){
		corredor->autorizacoesRestantesDessaVez--;
	}

	if(corredor->qtdAguardando[indiceVetor]>0 && sentidoPodeSerAutorizado(corredor, sentido)){
		pthread_cond_signal(&corredor->filaEsperaSentido[indiceVetor]);
	}

	pthread_mutex_unlock(&corredor->mutex);
	sem_wait(&corredor->vagasLivres);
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


void *executarRobo(void *argumento){
	Robo *robo = (Robo*) argumento;
	aguardarEntrada(robo);
	solicitarAcesso(robo);
	return NULL;
}

//fim Parte Marcos

int main (int argc, char * argv[]) {

	int dec = 1;
	int elements = 0;

	if (argc > 1) {

		int tam = strlen(argv[1]);

		for (int i = tam - 1; i > -1; i--) {
			if (argv[1][i] < '0' || argv[1][i] > '9') continue;
			
			elements += (argv[1][i] - '0') * dec;
			dec *= 10;
		}
	

	}

	//Parte Marcos
	printf("Quantidade de Robôs desejados: %d\n", elements);
	unsigned int valorAleatorio = (unsigned int)time(NULL);
	Robo *vetorRobos = calloc(elements, sizeof(Robo));
	if(vetorRobos == NULL){
		printf("Erro ao alocar vetor para os robôs\n");
		return -1;
	}

	if(!iniciarCorredor()){
		printf("Erro ao iniciar o corredor\n");
		free(vetorRobos);
		return -1;
	}

	int qtdRobosCriados = 0;

	for(int i = 0; i < elements; ++i){
		criarRobo(&vetorRobos[i], i+1, &valorAleatorio);
		if(pthread_create(&vetorRobos[i].thread, NULL,executarRobo, &vetorRobos[i]) != 0){
			printf("Erro ao criar a thread do robô: %d\n", i+1);
			break;
		}
		qtdRobosCriados++;
	}

	for(int i = 0; i < qtdRobosCriados; ++i){
		pthread_join(vetorRobos[i].thread, NULL);
	}

	printf("Quantidade de Robôs criados: %d\n", qtdRobosCriados);


	//Fim Parte Marcos

	free(vetorRobos);
	return 0;
}
