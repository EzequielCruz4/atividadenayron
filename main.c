#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_USUARIOS 20000
#define TAM_NOME 150

// Estruturas
typedef struct {
    int id;
    char nome[TAM_NOME];
} Usuario;

typedef struct No {
    int idAmigo;
    struct No* proximo;
} No;

// Variáveis Globais
Usuario usuarios[MAX_USUARIOS];
int numUsuarios = 0;

// --- Funções Auxiliares ---

// Remove quebra de linha (\n) do final das strings
void limparString(char *str) {
    size_t len = strlen(str);
    if (len > 0 && (str[len-1] == '\n' || str[len-1] == '\r')) {
        str[len-1] = '\0';
    }
}

void carregarUsuarios(const char* nomeArquivo) {
    FILE* file = fopen(nomeArquivo, "r");
    if (!file) {
        printf("ERRO CRITICO: Nao foi possivel abrir o arquivo '%s'.\n", nomeArquivo);
        printf("Verifique se o arquivo esta na mesma pasta do executavel.\n");
        exit(1);
    }

    char linha[1024];
    fgets(linha, sizeof(linha), file); // Pula cabeçalho

    while (fgets(linha, sizeof(linha), file)) {
        char* token = strtok(linha, ",");
        if (token != NULL) {
            int id = atoi(token);
            token = strtok(NULL, ",");
            if (token != NULL) {
                if (id < MAX_USUARIOS && id >= 0) {
                    usuarios[id].id = id;
                    strncpy(usuarios[id].nome, token, TAM_NOME);
                    limparString(usuarios[id].nome);
                    if (id > numUsuarios) numUsuarios = id;
                }
            }
        }
    }
    fclose(file);
    printf(">>> [OK] Usuarios carregados. Maior ID: %d\n", numUsuarios);
}

// --- Implementação 1: Matriz ---
void processarViaMatriz(const char* nomeArquivoAmizades) {
    printf("\n--- [1] Iniciando MATRIZ DE ADJACENCIA ---\n");

    // Alocação CORRETA: Ponteiro de Ponteiro (**)
    unsigned char **matriz = (unsigned char **)malloc((numUsuarios + 1) * sizeof(unsigned char *));
    if (matriz == NULL) { printf("Erro: Memoria insuficiente para Matriz.\n"); return; }

    for (int i = 0; i <= numUsuarios; i++) {
        matriz[i] = (unsigned char *)calloc((numUsuarios + 1), sizeof(unsigned char));
        if (matriz[i] == NULL) { printf("Erro: Memoria insuficiente linha %d.\n", i); return; }
    }

    FILE* file = fopen(nomeArquivoAmizades, "r");
    if (!file) { printf("Erro ao abrir '%s'.\n", nomeArquivoAmizades); return; }

    char linha[1024];
    fgets(linha, sizeof(linha), file); // Pula cabeçalho

    int u = -1, v = -1;
    // O fscanf retorna o número de itens lidos corretamente. Deve ser 2 (u e v).
    while (fscanf(file, "%d,%d", &u, &v) == 2) {
        // Verifica se os IDs estão dentro do limite para evitar SEGMENTATION FAULT
        if (u >= 0 && v >= 0 && u <= numUsuarios && v <= numUsuarios) {
            matriz[u][v] = 1;
            matriz[v][u] = 1;
        }
    }
    fclose(file);

    // Analise
    int maxAmigos = -1;
    int idMaisPopular = -1;

    for (int i = 1; i <= numUsuarios; i++) {
        int contagem = 0;
        for (int j = 1; j <= numUsuarios; j++) {
            if (matriz[i][j] == 1) contagem++;
        }
        if (contagem > maxAmigos) {
            maxAmigos = contagem;
            idMaisPopular = i;
        }
    }

    printf("Usuario mais popular (Matriz): %s (ID %d) com %d amigos.\n",
           usuarios[idMaisPopular].nome, idMaisPopular, maxAmigos);

    // Libera memória
    for (int i = 0; i <= numUsuarios; i++) free(matriz[i]);
    free(matriz);
}

// --- Implementação 2: Lista ---
void processarViaLista(const char* nomeArquivoAmizades) {
    printf("\n--- [2] Iniciando LISTA DE ADJACENCIA ---\n");

    No** listaAdj = (No**)malloc((numUsuarios + 1) * sizeof(No*));
    for(int i=0; i<=numUsuarios; i++) listaAdj[i] = NULL;

    FILE* file = fopen(nomeArquivoAmizades, "r");
    if (!file) { printf("Erro ao abrir '%s'.\n", nomeArquivoAmizades); return; }

    char linha[1024];
    fgets(linha, sizeof(linha), file);

    int u = -1, v = -1;
    while (fscanf(file, "%d,%d", &u, &v) == 2) {
        if (u >= 0 && v >= 0 && u <= numUsuarios && v <= numUsuarios) {
            No* novo1 = (No*)malloc(sizeof(No));
            novo1->idAmigo = v;
            novo1->proximo = listaAdj[u];
            listaAdj[u] = novo1;

            No* novo2 = (No*)malloc(sizeof(No));
            novo2->idAmigo = u;
            novo2->proximo = listaAdj[v];
            listaAdj[v] = novo2;
        }
    }
    fclose(file);

    int maxAmigos = -1;
    int idMaisPopular = -1;

    for (int i = 1; i <= numUsuarios; i++) {
        int contagem = 0;
        No* atual = listaAdj[i];
        while (atual != NULL) {
            contagem++;
            atual = atual->proximo;
        }
        if (contagem > maxAmigos) {
            maxAmigos = contagem;
            idMaisPopular = i;
        }
    }

    printf("Usuario mais popular (Lista):  %s (ID %d) com %d amigos.\n",
           usuarios[idMaisPopular].nome, idMaisPopular, maxAmigos);

    // Libera memória (básico)
    for (int i = 0; i <= numUsuarios; i++) {
        No* atual = listaAdj[i];
        while(atual) {
            No* temp = atual;
            atual = atual->proximo;
            free(temp);
        }
    }
    free(listaAdj);
}

int main() {
    // Certifique-se que estes nomes são EXATAMENTE iguais aos arquivos na pasta
    const char* arqUsuarios = "usuários rede social.txt";
    const char* arqAmizades = "amizades rede social.txt";

    clock_t t_ini, t_fim;

    // 1. Carregar
    t_ini = clock();
    carregarUsuarios(arqUsuarios);
    t_fim = clock();
    printf("Tempo leitura metadados: %.4f ms\n", ((double)(t_fim - t_ini) / CLOCKS_PER_SEC) * 1000);

    // 2. Matriz
    t_ini = clock();
    processarViaMatriz(arqAmizades);
    t_fim = clock();
    double tempoMatriz = ((double)(t_fim - t_ini) / CLOCKS_PER_SEC);
    printf("Tempo (Matriz): %.4f s\n", tempoMatriz);

    // 3. Lista
    t_ini = clock();
    processarViaLista(arqAmizades);
    t_fim = clock();
    double tempoLista = ((double)(t_fim - t_ini) / CLOCKS_PER_SEC);
    printf("Tempo (Lista):  %.4f s\n", tempoLista);

    printf("\n------------------------------------------------\n");
    printf("RESULTADO: A Lista foi %.2fx mais rapida.\n", tempoMatriz/tempoLista);

    return 0;
}