#include "jogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// IMPLEMENTAÇÃO: LÓGICA E MECÂNICAS DO JOGO
// ============================================================================

// Inicializa os valores base e aloca o vetor de upgrades do jogador
void inicializarJogador(Jogador *j) {
    if (strcmp(j->nome, "admin") == 0) {
        j->moedas = 1000;
    } else {
        j->moedas = 0;
    }

    j->stats.totalCliques = 0;
    j->stats.cliquesManuais = 0;

    if (j->upgrades == NULL) {
        j->upgrades = malloc(sizeof(Upgrade) * NUM_UPGRADES);
    }
    j->upgrades[UPG_PODER] = (Upgrade){"Poder de Clique", 0, 10, 1};
    j->upgrades[UPG_BONUS] = (Upgrade){"Bonus Fixo", 0, 20, 5};
    j->upgrades[UPG_AUTO]  = (Upgrade){"Auto Clique", 0, 50, 1};
}

// Verifica saldo, desconta moedas e sobe o nível/custo do upgrade escolhido
void comprarUpgrade(Jogador *j, int i) {
    Upgrade *u = &j->upgrades[i];
    if (j->moedas >= u->custo) {
        j->moedas -= u->custo;
        u->nivel++;
        u->custo += 5;
    }
}

// Calcula quanto vale cada clique manual com base nos upgrades
int valorClique(Jogador *j) {
    int base = 1 + j->upgrades[UPG_PODER].nivel * j->upgrades[UPG_PODER].efeito;
    int bonus = j->upgrades[UPG_BONUS].nivel * j->upgrades[UPG_BONUS].efeito;
    return base + bonus;
}

// Retorna a quantidade de cliques automáticos executados por segundo
int cliquesPorSegundo(Jogador *j) {
    return j->upgrades[UPG_AUTO].nivel * j->upgrades[UPG_AUTO].efeito;
}

// Retorna o ganho total de moedas passivas por segundo
int moedasPorSegundo(Jogador *j) {
    return cliquesPorSegundo(j) * valorClique(j);
}

// Atualiza a matriz de conquistas com base no total de cliques
void atualizarConquistas(Jogador *j, int conq[2][2]) {
    if (j->stats.totalCliques >= 25)  conq[0][0] = 1;
    if (j->stats.totalCliques >= 50)  conq[0][1] = 1;
    if (j->stats.totalCliques >= 200) conq[1][0] = 1;
    if (j->stats.totalCliques >= 500) conq[1][1] = 1;
}

// ============================================================================
// IMPLEMENTAÇÃO: LISTA ENCADEADA E PERSISTÊNCIA DE SAVES (save.txt)
// ============================================================================

// Lê todos os registros do save.txt e monta a lista encadeada na memória
NoSave* carregarListaSaves(void) {
    FILE *f = fopen(ARQUIVO_SAVE, "r");
    if (f == NULL) return NULL;

    NoSave *cabeca = NULL;
    NoSave *ultimo = NULL;

    char nome[30];
    while (fgets(nome, sizeof(nome), f) != NULL) {
        nome[strcspn(nome, "\r\n")] = '\0';
        if (strlen(nome) == 0) continue;

        NoSave *novo = malloc(sizeof(NoSave));
        if (novo == NULL) break;

        strcpy(novo->nome, nome);
        novo->prox = NULL;

        if (fscanf(f, "%ld %ld %ld", &novo->moedas, &novo->totalCliques, &novo->cliquesManuais) != 3) {
            free(novo);
            break;
        }
        for (int i = 0; i < NUM_UPGRADES; i++) {
            if (fscanf(f, "%d %d", &novo->niveis[i], &novo->custos[i]) != 2) {
                free(novo);
                fclose(f);
                return cabeca;
            }
        }
        if (fscanf(f, "%d %d %d %d", &novo->conq[0][0], &novo->conq[0][1],
                   &novo->conq[1][0], &novo->conq[1][1]) != 4) {
            free(novo);
            break;
        }
        fgetc(f);

        if (cabeca == NULL) {
            cabeca = novo;
            ultimo = novo;
        } else {
            ultimo->prox = novo;
            ultimo = novo;
        }
    }

    fclose(f);
    return cabeca;
}

// Percorre a lista encadeada e grava todos os nós no arquivo save.txt
int salvarListaSaves(NoSave *cabeca) {
    FILE *f = fopen(ARQUIVO_SAVE, "w");
    if (f == NULL) return 0;

    NoSave *atual = cabeca;
    while (atual != NULL) {
        fprintf(f, "%s\n", atual->nome);
        fprintf(f, "%ld %ld %ld\n", atual->moedas, atual->totalCliques, atual->cliquesManuais);
        for (int i = 0; i < NUM_UPGRADES; i++) {
            fprintf(f, "%d %d ", atual->niveis[i], atual->custos[i]);
        }
        fprintf(f, "\n");
        fprintf(f, "%d %d %d %d\n", atual->conq[0][0], atual->conq[0][1],
                atual->conq[1][0], atual->conq[1][1]);
        atual = atual->prox;
    }

    fclose(f);
    return 1;
}

// Atualiza os dados de um jogador existente na lista ou insere um novo nó
NoSave* inserirOuAtualizarSave(NoSave *cabeca, Jogador *j, int conq[2][2]) {
    NoSave *atual = cabeca;
    NoSave *alvo = NULL;

    while (atual != NULL) {
        if (strcmp(atual->nome, j->nome) == 0) {
            alvo = atual;
            break;
        }
        atual = atual->prox;
    }

    if (alvo == NULL) {
        alvo = malloc(sizeof(NoSave));
        strcpy(alvo->nome, j->nome);
        alvo->prox = cabeca;
        cabeca = alvo;
    }

    alvo->moedas = j->moedas;
    alvo->totalCliques = j->stats.totalCliques;
    alvo->cliquesManuais = j->stats.cliquesManuais;
    for (int i = 0; i < NUM_UPGRADES; i++) {
        alvo->niveis[i] = j->upgrades[i].nivel;
        alvo->custos[i] = j->upgrades[i].custo;
    }
    alvo->conq[0][0] = conq[0][0];
    alvo->conq[0][1] = conq[0][1];
    alvo->conq[1][0] = conq[1][0];
    alvo->conq[1][1] = conq[1][1];

    return cabeca;
}

// Transfere os dados de um nó selecionado para a struct Jogador ativa
void aplicarNoNoJogador(NoSave *no, Jogador *j, int conq[2][2]) {
    strcpy(j->nome, no->nome);
    inicializarJogador(j);

    j->moedas = no->moedas;
    j->stats.totalCliques = no->totalCliques;
    j->stats.cliquesManuais = no->cliquesManuais;

    for (int i = 0; i < NUM_UPGRADES; i++) {
        j->upgrades[i].nivel = no->niveis[i];
        j->upgrades[i].custo = no->custos[i];
    }

    conq[0][0] = no->conq[0][0];
    conq[0][1] = no->conq[0][1];
    conq[1][0] = no->conq[1][0];
    conq[1][1] = no->conq[1][1];
}

// Conta quantos nós existem atualmente na lista encadeada de saves
int contarSaves(NoSave *cabeca) {
    int count = 0;
    while (cabeca != NULL) {
        count++;
        cabeca = cabeca->prox;
    }
    return count;
}

// Busca e retorna o ponteiro para o nó localizado na posição 'indice'
NoSave* obterSavePorIndice(NoSave *cabeca, int indice) {
    int i = 0;
    while (cabeca != NULL) {
        if (i == indice) return cabeca;
        i++;
        cabeca = cabeca->prox;
    }
    return NULL;
}

// Libera toda a memória alocada pelos nós da lista encadeada
void liberarListaSaves(NoSave *cabeca) {
    while (cabeca != NULL) {
        NoSave *temp = cabeca;
        cabeca = cabeca->prox;
        free(temp);
    }
}

// ============================================================================
// IMPLEMENTAÇÃO: RANKING, ORDENAÇÃO E BUSCA (ranking.txt)
// ============================================================================

// Lê as pontuações salvas em ranking.txt para o vetor de registros
int carregarRanking(Registro v[]) {
    FILE *f = fopen(ARQUIVO_RANKING, "r");
    if (f == NULL) return 0;

    int n = 0;
    long cliques;
    char nome[30];
    while (n < MAX_RANKING && fscanf(f, "%ld;%29[^\n]", &cliques, nome) == 2) {
        strcpy(v[n].nome, nome);
        v[n].cliques = cliques;
        n++;
    }
    fclose(f);
    return n;
}

// Adiciona a pontuação da partida atual ao final de ranking.txt
void registrarRanking(Jogador *j) {
    FILE *f = fopen(ARQUIVO_RANKING, "a");
    if (f == NULL) return;
    fprintf(f, "%ld;%s\n", j->stats.totalCliques, j->nome);
    fclose(f);
}

// Ordena o vetor de ranking via Bubble Sort (por cliques ou por nome A-Z)
void ordenarRanking(Registro v[], int n, int porNome) {
    for (int i = 0; i < n - 1; i++) {
        for (int k = 0; k < n - i - 1; k++) {
            int trocar = porNome ? strcmp(v[k].nome, v[k + 1].nome) > 0
                                 : v[k].cliques < v[k + 1].cliques;
            if (trocar) {
                Registro tmp = v[k];
                v[k] = v[k + 1];
                v[k + 1] = tmp;
            }
        }
    }
}

// Realiza busca sequencial pelo nome do jogador no ranking
int buscaLinear(Registro v[], int n, const char *nome, int *comp) {
    for (int i = 0; i < n; i++) {
        (*comp)++;
        if (strcmp(v[i].nome, nome) == 0) return i;
    }
    return -1;
}

// Realiza busca binária por quantidade de cliques (exige ordenação por cliques)
int buscaBinaria(Registro v[], int n, long cliques, int *comp) {
    int ini = 0, fim = n - 1;
    while (ini <= fim) {
        int meio = (ini + fim) / 2;
        (*comp)++;
        if (v[meio].cliques == cliques) return meio;
        if (v[meio].cliques > cliques) ini = meio + 1;
        else fim = meio - 1;
    }
    return -1;
}

// ============================================================================
// IMPLEMENTAÇÃO: INTERFACE GRÁFICA E RENDERIZAÇÃO
// ============================================================================

// Desenha um retângulo arredondado com borda padrão do tema
void desenharCaixa(Rectangle r, Color preenchimento) {
    float borda = 3.0f;
    DrawRectangleRounded(r, 0.25f, 8, COR_NAVY);
    Rectangle interno = {r.x + borda, r.y + borda, r.width - 2 * borda, r.height - 2 * borda};
    DrawRectangleRounded(interno, 0.25f, 8, preenchimento);
}

// Desenha os cartões de upgrades na lateral direita e trata cliques de compra
void desenharUpgrades(Jogador *j, Font fonte, int mouseX, int mouseY, int cliqueMouse) {
    int x = GetRenderWidth();
    int y = GetRenderHeight();

    float larg = x * 0.36f;
    float alt  = y * 0.17f;
    float gap  = y * 0.03f;
    float px   = x * 0.62f;
    float py   = y * 0.27f;

    for (int i = 0; i < NUM_UPGRADES; i++) {
        Upgrade *u = &j->upgrades[i];
        Rectangle caixa = {px, py + i * (alt + gap), larg, alt};

        int hover = CheckCollisionPointRec((Vector2){(float)mouseX, (float)mouseY}, caixa);
        if (hover && cliqueMouse) comprarUpgrade(j, i);

        desenharCaixa(caixa, hover ? COR_CAIXA_HOV : COR_CAIXA);

        Rectangle preco = {caixa.x + caixa.width - larg * 0.30f - 8, caixa.y + alt * 0.20f,
                           larg * 0.30f, alt * 0.60f};
        desenharCaixa(preco, j->moedas >= u->custo ? COR_PRECO_OK : COR_PRECO_NO);

        const char *txtPreco = TextFormat("%d", u->custo);
        Vector2 t = MeasureTextEx(fonte, txtPreco, 20, 1);
        DrawTextEx(fonte, txtPreco,
                   (Vector2){preco.x + (preco.width - t.x) / 2, preco.y + (preco.height - t.y) / 2},
                   20, 1, COR_TEXTO_CLARO);

        DrawTextEx(fonte, u->nome, (Vector2){caixa.x + 10, caixa.y + alt * 0.14f}, 18, 1, COR_TEXTO_CLARO);
        DrawTextEx(fonte, TextFormat("Nivel %d", u->nivel),
                   (Vector2){caixa.x + 10, caixa.y + alt * 0.52f}, 16, 1, COR_TEXTO_SUAVE);
    }
}

// Renderiza a tela inicial com as opções de Novo Save ou Carregar Save
void desenharMenuInicial(Font fonte, int opcaoSelecionada, int qtdSaves, int larg, int alt) {
    DrawRectangle(0, 0, larg, alt, COR_FUNDO);

    const char *titulo = "CLICKER GAME";
    DrawTextEx(fonte, titulo,
               (Vector2){(float)(larg / 2 - MeasureTextEx(fonte, titulo, 42, 1).x / 2), 65},
               42, 1, COR_NAVY);

    const char *opcoes[2] = {
        "Criar Novo Save",
        TextFormat("Carregar Save Existente (%d)", qtdSaves)
    };

    for (int i = 0; i < 2; i++) {
        Rectangle caixa = {(float)(larg / 2 - 210), (float)(160 + i * 85), 420, 62};
        Color corFundo = (opcaoSelecionada == i) ? COR_CAIXA_HOV : COR_CAIXA;
        if (i == 1 && qtdSaves == 0) corFundo = COR_PRECO_NO;

        desenharCaixa(caixa, corFundo);

        Vector2 tamTxt = MeasureTextEx(fonte, opcoes[i], 24, 1);
        DrawTextEx(fonte, opcoes[i],
                   (Vector2){caixa.x + (caixa.width - tamTxt.x) / 2, caixa.y + (caixa.height - tamTxt.y) / 2},
                   24, 1, COR_TEXTO_CLARO);
    }

    const char *instrucao = "Use SETAS (Cima/Baixo) e ENTER para confirmar";
    DrawTextEx(fonte, instrucao,
               (Vector2){(float)(larg / 2 - MeasureTextEx(fonte, instrucao, 18, 1).x / 2), (float)(alt - 45)},
               18, 1, COR_NAVY);
}

// Renderiza a tela de entrada de texto para criação de um novo jogador
void desenharTelaNome(Font fonte, const char *nome, int letraCount, int larg, int alt) {
    DrawRectangle(0, 0, larg, alt, COR_FUNDO);

    DrawTextEx(fonte, "NOVO SAVE",
               (Vector2){(float)(larg / 2 - MeasureTextEx(fonte, "NOVO SAVE", 34, 1).x / 2), 80},
               34, 1, COR_NAVY);
    DrawTextEx(fonte, "Digite o nome do jogador e pressione ENTER:",
               (Vector2){(float)(larg / 2 - MeasureTextEx(fonte, "Digite o nome do jogador e pressione ENTER:", 20, 1).x / 2), 140},
               20, 1, COR_NAVY);

    Rectangle caixaTexto = {(float)(larg / 2 - 200), 195, 400, 52};
    desenharCaixa(caixaTexto, WHITE);
    DrawTextEx(fonte, nome, (Vector2){caixaTexto.x + 15, caixaTexto.y + 13}, 24, 1, COR_NAVY);

    if (letraCount == 0) {
        DrawTextEx(fonte, "O nome nao pode estar vazio!",
                   (Vector2){(float)(larg / 2 - MeasureTextEx(fonte, "O nome nao pode estar vazio!", 18, 1).x / 2), 265},
                   18, 1, RED);
    }

    DrawTextEx(fonte, "ESC: voltar ao menu", (Vector2){20, (float)(alt - 34)}, 18, 1, COR_NAVY);
}

// Renderiza a lista navegável de saves carregados da lista encadeada
void desenharListaSaves(Font fonte, NoSave *cabeca, int indiceSelecionado, int larg, int alt) {
    DrawRectangle(0, 0, larg, alt, COR_FUNDO);

    DrawTextEx(fonte, "SELECIONE UM SAVE",
               (Vector2){(float)(larg / 2 - MeasureTextEx(fonte, "SELECIONE UM SAVE", 32, 1).x / 2), 30},
               32, 1, COR_NAVY);

    int inicio = (indiceSelecionado >= 4) ? indiceSelecionado - 3 : 0;
    NoSave *atual = cabeca;
    int idx = 0;

    while (atual != NULL && idx < inicio) {
        atual = atual->prox;
        idx++;
    }

    int exibidos = 0;
    while (atual != NULL && exibidos < 4) {
        Rectangle card = {(float)(larg / 2 - 260), (float)(85 + exibidos * 75), 520, 62};
        int selecionado = (idx == indiceSelecionado);

        desenharCaixa(card, selecionado ? COR_PRECO_OK : COR_CAIXA);

        DrawTextEx(fonte, atual->nome, (Vector2){card.x + 18, card.y + 10}, 22, 1, COR_TEXTO_CLARO);
        DrawTextEx(fonte, TextFormat("Moedas: %ld  |  Cliques: %ld", atual->moedas, atual->totalCliques),
                   (Vector2){card.x + 18, card.y + 36}, 16, 1, COR_TEXTO_SUAVE);

        atual = atual->prox;
        idx++;
        exibidos++;
    }

    DrawTextEx(fonte, "SETAS: navegar  |  ENTER: carregar  |  ESC: voltar",
               (Vector2){(float)(larg / 2 - MeasureTextEx(fonte, "SETAS: navegar  |  ENTER: carregar  |  ESC: voltar", 18, 1).x / 2), (float)(alt - 34)},
               18, 1, COR_NAVY);
}

// Renderiza toda a tela principal da partida (botão, status, conquistas e upgrades)
void desenharTelaJogo(Jogador *j, Font fonte, Texture2D texBotao, float larguraFrame,
                      Vector2 cbotao, float raio, float tempoApertado,
                      int conquistas[2][2], float tempoMsg, const char *textoMsg,
                      int mostrarRanking) {
    int x = GetRenderWidth();
    int y = GetRenderHeight();

    DrawRectangle(0, 0, x, y, COR_FUNDO);

    int segurando = (IsMouseButtonDown(MOUSE_LEFT_BUTTON) &&
                     CheckCollisionPointCircle(GetMousePosition(), cbotao, raio))
                    || IsKeyDown(KEY_SPACE);
    int hover = CheckCollisionPointCircle(GetMousePosition(), cbotao, raio);
    int frame = (segurando || tempoApertado > 0) ? 2 : (hover ? 1 : 0);

    float tam = raio * 2.13f;
    DrawTexturePro(texBotao,
                   (Rectangle){frame * larguraFrame, 0, larguraFrame, (float)texBotao.height},
                   (Rectangle){cbotao.x, cbotao.y, tam, tam},
                   (Vector2){tam / 2, tam / 2}, 0.0f, WHITE);

    DrawTextEx(fonte, TextFormat("%s - Moedas: %ld", j->nome, j->moedas),
               (Vector2){20, 20}, 30, 1, COR_NAVY);
    DrawTextEx(fonte, TextFormat("Cliques totais: %ld", j->stats.totalCliques),
               (Vector2){20, 58}, 22, 1, COR_NAVY);
    DrawTextEx(fonte, TextFormat("Cliques manuais: %ld", j->stats.cliquesManuais),
               (Vector2){20, 84}, 22, 1, COR_NAVY);
    DrawTextEx(fonte, TextFormat("Por segundo: %d", moedasPorSegundo(j)),
               (Vector2){20, 110}, 22, 1, COR_NAVY);

    desenharUpgrades(j, fonte, GetMouseX(), GetMouseY(),
                     IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !mostrarRanking);

    int cx = (int)(x * 0.75f);
    DrawTextEx(fonte, "Conquistas:", (Vector2){(float)cx, 8}, 22, 1, COR_NAVY);
    for (int l = 0; l < 2; l++) {
        for (int c = 0; c < 2; c++) {
            DrawRectangle(cx + c * 30, 34 + l * 30, 25, 25, conquistas[l][c] ? GOLD : COR_CONQ_OFF);
            DrawRectangleLines(cx + c * 30, 34 + l * 30, 25, 25, COR_NAVY);
        }
    }

    if (tempoMsg > 0)
        DrawTextEx(fonte, textoMsg, (Vector2){20, 140}, 22, 1, COR_NAVY);

    DrawTextEx(fonte, "ESPAÇO clica | S salva | R ranking | ESC sai",
               (Vector2){20, (float)(y - 34)}, 22, 1, COR_NAVY);
}

// Renderiza o painel sobreposto de ranking e os resultados das buscas
void desenharPainelRanking(Font fonte, Registro ranking[], int nRanking, int ordemPorNome,
                           int modoBusca, const char *termo, int buscou,
                           int tipoUltimaBusca, int indiceAchado, int comparacoes) {
    int x = GetRenderWidth();
    int y = GetRenderHeight();

    Rectangle painel = {x * 0.15f, y * 0.08f, x * 0.70f, y * 0.84f};
    desenharCaixa(painel, COR_CAIXA);
    DrawTextEx(fonte, "RANKING", (Vector2){painel.x + 20, painel.y + 12}, 30, 1, COR_TEXTO_CLARO);
    DrawTextEx(fonte, ordemPorNome ? "Ordem: nome (A-Z)  |  TAB muda" : "Ordem: cliques (maior primeiro)  |  TAB muda",
               (Vector2){painel.x + 20, painel.y + 48}, 18, 1, COR_TEXTO_SUAVE);

    int inicio = (indiceAchado >= 6) ? indiceAchado - 5 : 0;
    int mostrar = (nRanking - inicio) < 6 ? (nRanking - inicio) : 6;
    for (int k = 0; k < mostrar; k++) {
        int i = inicio + k;
        float ly = painel.y + 80 + k * 28;
        if (i == indiceAchado)
            DrawRectangle((int)painel.x + 10, (int)ly - 3, (int)painel.width - 20, 28, COR_PRECO_OK);
        DrawTextEx(fonte, TextFormat("%d.", i + 1), (Vector2){painel.x + 20, ly}, 22, 1, COR_TEXTO_CLARO);
        DrawTextEx(fonte, ranking[i].nome, (Vector2){painel.x + 60, ly}, 22, 1, COR_TEXTO_CLARO);
        DrawTextEx(fonte, TextFormat("%ld", ranking[i].cliques),
                   (Vector2){painel.x + painel.width - 140, ly}, 22, 1, COR_TEXTO_CLARO);
    }

    DrawTextEx(fonte, "L: busca linear (nome)   B: busca binária (cliques)",
               (Vector2){painel.x + 20, painel.y + painel.height - 78}, 18, 1, COR_TEXTO_SUAVE);
    if (modoBusca != 0) {
        DrawTextEx(fonte, TextFormat("%s: %s_   (ENTER busca)", modoBusca == 1 ? "Nome" : "Cliques", termo),
                   (Vector2){painel.x + 20, painel.y + painel.height - 52}, 20, 1, COR_TEXTO_CLARO);
    } else if (buscou) {
        const char *tipo = (tipoUltimaBusca == 1) ? "Linear" : "Binária";
        const char *res = (indiceAchado >= 0)
            ? TextFormat("%s: achou na posição %d (%d comparações)", tipo, indiceAchado + 1, comparacoes)
            : TextFormat("%s: não encontrado (%d comparações)", tipo, comparacoes);
        DrawTextEx(fonte, res, (Vector2){painel.x + 20, painel.y + painel.height - 52}, 20, 1, GOLD);
    }
    DrawTextEx(fonte, "R fecha", (Vector2){painel.x + 20, painel.y + painel.height - 26}, 18, 1, COR_TEXTO_SUAVE);
}