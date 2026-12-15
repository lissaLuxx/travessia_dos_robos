#include "robo.h"
#include <errno.h>
#include <limits.h>

int main(int argc, char *argv[]) {
	if (argc != 2) {
		fprintf(stderr, "Uso: %s <quantidade-de-robos>\n", argv[0]);
		return EXIT_FAILURE;
	}

	char *fim;
	errno = 0;
	long quantidade = strtol(argv[1], &fim, 10);
	if (errno == ERANGE || fim == argv[1] || *fim != '\0' ||
	    quantidade <= 0 || quantidade > INT_MAX) {
		fprintf(stderr, "Quantidade de robos invalida: %s\n", argv[1]);
		return EXIT_FAILURE;
	}
	int elements = (int)quantidade;

	//Parte Marcos
	printf("Quantidade de Robôs desejados: %d\n", elements);
	unsigned int valorAleatorio = (unsigned int)time(NULL);
	Robo *vetorRobos = calloc((size_t)elements, sizeof(*vetorRobos));
	if(vetorRobos == NULL){
		fprintf(stderr, "Erro ao alocar vetor para os robos\n");
		return EXIT_FAILURE;
	}

	if(!iniciarControleEstado()){
		free(vetorRobos);
		return EXIT_FAILURE;
	}

	if(!iniciarCorredor()){
		fprintf(stderr, "Erro ao iniciar o corredor\n");
		finalizarControleEstado();
		free(vetorRobos);
		return EXIT_FAILURE;
	}

	int qtdRobosCriados = 0;
	int status = EXIT_SUCCESS;

	for(int i = 0; i < elements; ++i){
		criarRobo(&vetorRobos[i], i+1, &valorAleatorio);
		int erro = pthread_create(&vetorRobos[i].thread, NULL,executarRobo, &vetorRobos[i]);
		if(erro != 0){
			fprintf(stderr, "Erro ao criar a thread do robo %d: %s\n",
			        i + 1, strerror(erro));
			status = EXIT_FAILURE;
			break;
		}
		qtdRobosCriados++;
	}

	bool todasThreadsFinalizadas = true;
	for(int i = 0; i < qtdRobosCriados; ++i){
		int erro = pthread_join(vetorRobos[i].thread, NULL);
		if(erro != 0){
			fprintf(stderr, "Erro ao aguardar a thread do robo %d: %s\n",
			        i + 1, strerror(erro));
			status = EXIT_FAILURE;
			todasThreadsFinalizadas = false;
		}
	}

	printf("Quantidade de Robôs criados: %d\n", qtdRobosCriados);
	if(todasThreadsFinalizadas){
		exibirEstado();
		for(int i = 0; i < 2; ++i){
			if(pthread_cond_destroy(&corredorGlobal.filaEsperaSentido[i]) != 0){
				fprintf(stderr, "Erro ao liberar a fila de espera %d\n", i);
				status = EXIT_FAILURE;
			}
		}
		if(sem_destroy(&corredorGlobal.vagasLivres) != 0){
			perror("Erro ao liberar o semaforo de vagas");
			status = EXIT_FAILURE;
		}
		if(pthread_mutex_destroy(&corredorGlobal.mutex) != 0){
			fprintf(stderr, "Erro ao liberar o mutex do corredor\n");
			status = EXIT_FAILURE;
		}
		if(!finalizarControleEstado()){
			status = EXIT_FAILURE;
		}
	}


	//Fim Parte Marcos

	// Robos não inicializados em corredor? 	
	// Parte Elise




	free(vetorRobos);
	return status;
}
