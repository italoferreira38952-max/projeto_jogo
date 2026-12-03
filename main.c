#include "raylib.h"
#include <stdlib.h>
#include <string.h>
#include "jogo.h"

int main(void) {
    Jogador jogador;
    memset(&jogador, 0, sizeof(Jogador));

    // Carrega todos os saves existentes do save.txt para a lista encadeada
    NoSave *listaSaves = carregarListaSaves();
    int qtdSaves = contarSaves(listaSaves);

    GameState estadoAtual = ESTADO_MENU;
    int opcaoMenu = 0;         // 0 = Novo Save, 1 = Carregar Save
    int saveSelecionado = 0;   // Índice do nó selecionado na lista
    int letraCount = 0;

    const int largu = 800;
    const int altu = 450;
    InitWindow(largu, altu, "teste-jogo");
    SetExitKey(KEY_NULL); // Desativa saída automática no ESC para poder voltar nos menus
    InitAudioDevice();
    SetTargetFPS(60);

    Texture2D texBotao = LoadTexture("assets/botao.png");
    SetTextureFilter(texBotao, TEXTURE_FILTER_POINT);

    Sound som = LoadSound("assets/clique.wav");
    if (texBotao.id == 0) TraceLog(LOG_WARNING, "NAO ACHOU assets/botao.png (confira pasta e nome)");

    int codepoints[256];
    int nCodepoints = 0;
    for (int i = 32; i < 127; i++) codepoints[nCodepoints++] = i;

    const char *extras = "áàâãéêíóôõúçÁÀÂÃÉÊÍÓÔÕÚÇ";
    for (int i = 0; extras[i] != '\0'; ) {
        int bytes;
        codepoints[nCodepoints++] = GetCodepoint(&extras[i], &bytes);
        i += bytes;
    }

    Font fonte = LoadFontEx("assets/Matcha_Style.ttf", 48, codepoints, nCodepoints);
    SetTextureFilter(fonte.texture, TEXTURE_FILTER_BILINEAR);
    if (fonte.texture.id == GetFontDefault().texture.id)
        TraceLog(LOG_WARNING, "NAO ACHOU assets/Matcha_Style.ttf (usando fonte padrao)");

    const int NUM_FRAMES = 4;
    float larguraFrame = (float)texBotao.width / NUM_FRAMES;

    int conquistas[2][2] = {{0, 0}, {0, 0}};

    float tempoApertado = 0.0f;
    float acumAuto = 0.0f;
    float tempoMsg = 0.0f;
    const char *textoMsg = "";

    Registro ranking[MAX_RANKING];
    int nRanking = 0;
    int mostrarRanking = 0;
    int ordemPorNome = 0;

    int modoBusca = 0;
    char termo[30] = "";
    int termoCount = 0;
    int indiceAchado = -1;
    int comparacoes = 0;
    int buscou = 0;
    int tipoUltimaBusca = 0;

    int sairDoJogo = 0;

    while (!WindowShouldClose() && !sairDoJogo) {
        int x = GetRenderWidth();
        int y = GetRenderHeight();

        Vector2 cbotao = {(float)x * 0.33f, (float)y * 0.55f};
        float raio = (float)y * 0.22f;

        if (estadoAtual == ESTADO_MENU) {
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
                opcaoMenu = (opcaoMenu == 0) ? 1 : 0;
            }
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
                opcaoMenu = (opcaoMenu == 1) ? 0 : 1;
            }

            int confirmar = IsKeyPressed(KEY_ENTER);
            Vector2 mouse = GetMousePosition();
            Vector2 delta = GetMouseDelta();
            int mouseMexeu = (delta.x != 0.0f || delta.y != 0.0f);

            for (int i = 0; i < 2; i++) {
                if (CheckCollisionPointRec(mouse, retanguloOpcaoMenu(i, x))) {
                    if (mouseMexeu) opcaoMenu = i;
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        opcaoMenu = i;
                        confirmar = 1;
                    }
                }
            }

            if (confirmar) {
                if (opcaoMenu == 0) {
                    jogador.nome[0] = '\0';
                    letraCount = 0;
                    memset(conquistas, 0, sizeof(conquistas));
                    estadoAtual = ESTADO_NOVO_SAVE;
                } else {
                    saveSelecionado = 0;
                    estadoAtual = ESTADO_CARREGAR_SAVE;
                }
            }

            if (IsKeyPressed(KEY_ESCAPE)) sairDoJogo = 1;
        }
        else if (estadoAtual == ESTADO_NOVO_SAVE) {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32) && (key <= 125) && (letraCount < 28)) {
                    jogador.nome[letraCount] = (char)key;
                    jogador.nome[letraCount + 1] = '\0';
                    letraCount++;
                }
                key = GetCharPressed();
            }

            if (IsKeyPressed(KEY_BACKSPACE)) {
                letraCount--;
                if (letraCount < 0) letraCount = 0;
                jogador.nome[letraCount] = '\0';
            }

            if (IsKeyPressed(KEY_ENTER) && letraCount > 0) {
                inicializarJogador(&jogador);
                listaSaves = inserirOuAtualizarSave(listaSaves, &jogador, conquistas);
                salvarListaSaves(listaSaves);
                qtdSaves = contarSaves(listaSaves);

                textoMsg = "Novo save criado!";
                tempoMsg = 2.5f;
                estadoAtual = ESTADO_JOGANDO;
            }

            if (IsKeyPressed(KEY_ESCAPE)) {
                estadoAtual = ESTADO_MENU;
            }
        }
        else if (estadoAtual == ESTADO_CARREGAR_SAVE) {
            if (qtdSaves > 0) {
                if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
                    saveSelecionado--;
                    if (saveSelecionado < 0) saveSelecionado = qtdSaves - 1;
                }
                if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
                    saveSelecionado++;
                    if (saveSelecionado >= qtdSaves) saveSelecionado = 0;
                }

                float roda = GetMouseWheelMove();
                if (roda > 0 && saveSelecionado > 0) saveSelecionado--;
                if (roda < 0 && saveSelecionado < qtdSaves - 1) saveSelecionado++;

                int confirmar = IsKeyPressed(KEY_ENTER);
                Vector2 mouse = GetMousePosition();
                Vector2 delta = GetMouseDelta();
                int mouseMexeu = (delta.x != 0.0f || delta.y != 0.0f);
                int inicio = primeiroSaveVisivel(saveSelecionado);

                for (int k = 0; k < SAVES_VISIVEIS; k++) {
                    int idx = inicio + k;
                    if (idx >= qtdSaves) break;
                    if (CheckCollisionPointRec(mouse, retanguloCardSave(k, x))) {
                        if (mouseMexeu) saveSelecionado = idx;
                        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                            saveSelecionado = idx;
                            confirmar = 1;
                        }
                    }
                }

                if (confirmar) {
                    NoSave *noEscolhido = obterSavePorIndice(listaSaves, saveSelecionado);
                    if (noEscolhido != NULL) {
                        aplicarNoNoJogador(noEscolhido, &jogador, conquistas);
                        textoMsg = "Save carregado!";
                        tempoMsg = 2.5f;
                        estadoAtual = ESTADO_JOGANDO;
                    }
                }
            }

            if (estadoAtual == ESTADO_CARREGAR_SAVE) {
                int clicouVoltar = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
                                   CheckCollisionPointRec(GetMousePosition(), retanguloBotaoVoltar());
                if (IsKeyPressed(KEY_ESCAPE) || clicouVoltar) {
                    estadoAtual = ESTADO_MENU;
                }
            }
        }
        else if (estadoAtual == ESTADO_JOGANDO) {
            int cliqueMouse = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
            int acertouBotao = cliqueMouse && CheckCollisionPointCircle(GetMousePosition(), cbotao, raio);

            if (mostrarRanking && modoBusca != 0) {
                int key = GetCharPressed();
                int limite = (modoBusca == 1) ? 28 : 9;
                while (key > 0) {
                    int ok = (modoBusca == 1) ? (key >= 32 && key <= 125) : (key >= '0' && key <= '9');
                    if (ok && termoCount < limite) {
                        termo[termoCount++] = (char)key;
                        termo[termoCount] = '\0';
                    }
                    key = GetCharPressed();
                }
                if (IsKeyPressed(KEY_BACKSPACE) && termoCount > 0) termo[--termoCount] = '\0';

                if (IsKeyPressed(KEY_ENTER) && termoCount > 0) {
                    comparacoes = 0;
                    if (modoBusca == 1) {
                        indiceAchado = buscaLinear(ranking, nRanking, termo, &comparacoes);
                    } else {
                        if (ordemPorNome) {
                            ordemPorNome = 0;
                            ordenarRanking(ranking, nRanking, ordemPorNome);
                        }
                        indiceAchado = buscaBinaria(ranking, nRanking, atol(termo), &comparacoes);
                    }
                    tipoUltimaBusca = modoBusca;
                    buscou = 1;
                    modoBusca = 0;
                }
            }
            else {
                if (IsKeyPressed(KEY_R)) {
                    mostrarRanking = !mostrarRanking;
                    modoBusca = 0; buscou = 0; indiceAchado = -1;
                    if (mostrarRanking) {
                        nRanking = carregarRanking(ranking);
                        if (nRanking < MAX_RANKING) {
                            strcpy(ranking[nRanking].nome, jogador.nome);
                            ranking[nRanking].cliques = jogador.stats.totalCliques;
                            nRanking++;
                        }
                        ordenarRanking(ranking, nRanking, ordemPorNome);
                    }
                }
                if (mostrarRanking) {
                    if (IsKeyPressed(KEY_TAB)) {
                        ordemPorNome = !ordemPorNome;
                        ordenarRanking(ranking, nRanking, ordemPorNome);
                        buscou = 0; indiceAchado = -1;
                    }
                    if (IsKeyPressed(KEY_L) || IsKeyPressed(KEY_B)) {
                        modoBusca = IsKeyPressed(KEY_L) ? 1 : 2;
                        termo[0] = '\0'; termoCount = 0;
                        buscou = 0; indiceAchado = -1;
                        while (GetCharPressed() > 0) {}
                    }
                }
            }

            if (!mostrarRanking && (acertouBotao || IsKeyPressed(KEY_SPACE))) {
                jogador.moedas += valorClique(&jogador);
                jogador.stats.totalCliques++;
                jogador.stats.cliquesManuais++;
                tempoApertado = 0.12f;
                PlaySound(som);
            }
            if (tempoApertado > 0) tempoApertado -= GetFrameTime();

            acumAuto += GetFrameTime();
            if (acumAuto >= 1.0f) {
                acumAuto -= 1.0f;
                jogador.moedas += moedasPorSegundo(&jogador);
                jogador.stats.totalCliques += cliquesPorSegundo(&jogador);
            }

            atualizarConquistas(&jogador, conquistas);

            int cliqueSalvar = cliqueMouse && !mostrarRanking &&
                               CheckCollisionPointRec(GetMousePosition(), retanguloBotaoSalvar(x, y));
            if ((IsKeyPressed(KEY_S) && modoBusca == 0) || cliqueSalvar) {
                listaSaves = inserirOuAtualizarSave(listaSaves, &jogador, conquistas);
                textoMsg = salvarListaSaves(listaSaves) ? "Jogo salvo!" : "Erro ao salvar!";
                qtdSaves = contarSaves(listaSaves);
                tempoMsg = 2.5f;
            }
            if (tempoMsg > 0) tempoMsg -= GetFrameTime();

            if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
            if (IsKeyPressed(KEY_ESCAPE)) sairDoJogo = 1;
        }

        // --- RENDERIZAÇÃO ---
        BeginDrawing();
        ClearBackground(WHITE);

        if (estadoAtual == ESTADO_MENU) {
            desenharMenuInicial(fonte, opcaoMenu, qtdSaves, x, y);
        }
        else if (estadoAtual == ESTADO_NOVO_SAVE) {
            desenharTelaNome(fonte, jogador.nome, letraCount, x, y);
        }
        else if (estadoAtual == ESTADO_CARREGAR_SAVE) {
            desenharListaSaves(fonte, listaSaves, saveSelecionado, x, y);
        }
        else if (estadoAtual == ESTADO_JOGANDO) {
            desenharTelaJogo(&jogador, fonte, texBotao, larguraFrame, cbotao, raio,
                             tempoApertado, conquistas, tempoMsg, textoMsg, mostrarRanking);

            if (mostrarRanking) {
                desenharPainelRanking(fonte, ranking, nRanking, ordemPorNome, modoBusca,
                                      termo, buscou, tipoUltimaBusca, indiceAchado, comparacoes);
            }
        }

        EndDrawing();
    }

    if (estadoAtual == ESTADO_JOGANDO) {
        listaSaves = inserirOuAtualizarSave(listaSaves, &jogador, conquistas);
        salvarListaSaves(listaSaves);
        registrarRanking(&jogador);
        free(jogador.upgrades);
    }

    liberarListaSaves(listaSaves);
    UnloadTexture(texBotao);
    UnloadFont(fonte);
    UnloadSound(som);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}