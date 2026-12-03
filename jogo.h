#ifndef JOGO_H
#define JOGO_H

#include "raylib.h"

// ============================================================================
// CONSTANTES, ENUMS E PALETA DE CORES
// ============================================================================

#define COR_FUNDO       (Color){202, 215, 241, 255}
#define COR_NAVY        (Color){27, 38, 105, 255}
#define COR_CAIXA       (Color){68, 80, 124, 255}
#define COR_CAIXA_HOV   (Color){88, 101, 150, 255}
#define COR_PRECO_OK    (Color){105, 170, 130, 255}
#define COR_PRECO_NO    (Color){60, 72, 98, 255}
#define COR_TEXTO_CLARO (Color){235, 240, 255, 255}
#define COR_TEXTO_SUAVE (Color){190, 200, 230, 255}
#define COR_CONQ_OFF    (Color){150, 165, 205, 255}

#define ARQUIVO_SAVE "save.txt"
#define ARQUIVO_RANKING "ranking.txt"
#define MAX_RANKING 100
#define SAVES_VISIVEIS 4

typedef enum {
    ESTADO_MENU = 0,
    ESTADO_NOVO_SAVE,
    ESTADO_CARREGAR_SAVE,
    ESTADO_JOGANDO
} GameState;

typedef enum { UPG_PODER = 0, UPG_BONUS, UPG_AUTO, NUM_UPGRADES } TipoUpgrade;

// ============================================================================
// ESTRUTURAS DE DADOS (JOGO, LISTA DE SAVES E RANKING)
// ============================================================================

typedef struct {
    char nome[30];
    int nivel;
    int custo;
    int efeito;
} Upgrade;

typedef struct {
    long totalCliques;
    long cliquesManuais;
} Estatisticas;

typedef struct {
    char nome[30];
    long moedas;
    Estatisticas stats;
    Upgrade *upgrades;
} Jogador;

// Nó da lista encadeada de saves
typedef struct NoSave {
    char nome[30];
    long moedas;
    long totalCliques;
    long cliquesManuais;
    int niveis[NUM_UPGRADES];
    int custos[NUM_UPGRADES];
    int conq[2][2];
    struct NoSave *prox;
} NoSave;

typedef struct {
    char nome[30];
    long cliques;
} Registro;

// ============================================================================
// FUNÇÕES DE LÓGICA E MECÂNICAS DO JOGO
// ============================================================================

// Inicializa os valores base e aloca o vetor de upgrades do jogador
void inicializarJogador(Jogador *j);

// Verifica saldo, desconta moedas e sobe o nível/custo do upgrade escolhido
void comprarUpgrade(Jogador *j, int i);

// Calcula quanto vale cada clique manual com base nos upgrades
int valorClique(Jogador *j);

// Retorna a quantidade de cliques automáticos executados por segundo
int cliquesPorSegundo(Jogador *j);

// Retorna o ganho total de moedas passivas por segundo
int moedasPorSegundo(Jogador *j);

// Atualiza a matriz de conquistas com base no total de cliques
void atualizarConquistas(Jogador *j, int conq[2][2]);

// ============================================================================
// FUNÇÕES DE LISTA ENCADEADA E PERSISTÊNCIA DE SAVES (save.txt)
// ============================================================================

// Lê todos os registros do save.txt e monta a lista encadeada na memória
NoSave* carregarListaSaves(void);

// Percorre a lista encadeada e grava todos os nós no arquivo save.txt
int salvarListaSaves(NoSave *cabeca);

// Atualiza os dados de um jogador existente na lista ou insere um novo nó
NoSave* inserirOuAtualizarSave(NoSave *cabeca, Jogador *j, int conq[2][2]);

// Transfere os dados de um nó selecionado para a struct Jogador ativa
void aplicarNoNoJogador(NoSave *no, Jogador *j, int conq[2][2]);

// Conta quantos nós existem atualmente na lista encadeada de saves
int contarSaves(NoSave *cabeca);

// Busca e retorna o ponteiro para o nó localizado na posição 'indice'
NoSave* obterSavePorIndice(NoSave *cabeca, int indice);

// Libera toda a memória alocada pelos nós da lista encadeada
void liberarListaSaves(NoSave *cabeca);

// ============================================================================
// FUNÇÕES DE RANKING, ORDENAÇÃO E BUSCA (ranking.txt)
// ============================================================================

// Lê as pontuações salvas em ranking.txt para o vetor de registros
int carregarRanking(Registro v[]);

// Adiciona a pontuação da partida atual ao final de ranking.txt
void registrarRanking(Jogador *j);

// Ordena o vetor de ranking via Bubble Sort (por cliques ou por nome A-Z)
void ordenarRanking(Registro v[], int n, int porNome);

// Realiza busca sequencial pelo nome do jogador no ranking
int buscaLinear(Registro v[], int n, const char *nome, int *comp);

// Realiza busca binária por quantidade de cliques (exige ordenação por cliques)
int buscaBinaria(Registro v[], int n, long cliques, int *comp);

// ============================================================================
// FUNÇÕES DE INTERFACE GRÁFICA E RENDERIZAÇÃO
// ============================================================================

// Desenha um retângulo arredondado com borda padrão do tema
void desenharCaixa(Rectangle r, Color preenchimento);

Rectangle retanguloOpcaoMenu(int i, int larg);

Rectangle retanguloCardSave(int posicao, int larg);

Rectangle retanguloBotaoVoltar(void);

Rectangle retanguloBotaoSalvar(int larg, int alt);

int primeiroSaveVisivel(int indiceSelecionado);

// Desenha os cartões de upgrades na lateral direita e trata cliques de compra
void desenharUpgrades(Jogador *j, Font fonte, int mouseX, int mouseY, int cliqueMouse);

// Renderiza a tela inicial com os botões de Novo Save e Carregar Save
void desenharMenuInicial(Font fonte, int opcaoSelecionada, int qtdSaves, int larg, int alt);

// Renderiza a tela de entrada de texto para criação de um novo jogador
void desenharTelaNome(Font fonte, const char *nome, int letraCount, int larg, int alt);

// Renderiza a lista navegável de saves carregados da lista encadeada
void desenharListaSaves(Font fonte, NoSave *cabeca, int indiceSelecionado, int larg, int alt);

// Renderiza toda a tela principal da partida (botão, status, conquistas e upgrades)
void desenharTelaJogo(Jogador *j, Font fonte, Texture2D texBotao, float larguraFrame,
                      Vector2 cbotao, float raio, float tempoApertado,
                      int conquistas[2][2], float tempoMsg, const char *textoMsg,
                      int mostrarRanking);

// Renderiza o painel sobreposto de ranking e os resultados das buscas
void desenharPainelRanking(Font fonte, Registro ranking[], int nRanking, int ordemPorNome,
                           int modoBusca, const char *termo, int buscou,
                           int tipoUltimaBusca, int indiceAchado, int comparacoes);

#endif