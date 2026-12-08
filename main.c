#include "robo.h"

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

	// Robos não inicializados em corredor? 	
	// Parte Elise




	free(vetorRobos);
	return 0;
}
