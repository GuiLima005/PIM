
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <curl/curl.h>
#include <windows.h>
#include <ctype.h>
#include <time.h>
#include <stdint.h>

#define API_URL "http://localhost:5000"
#define TAM 300
#define TAM_JSON 8192
#define TAM_RESPOSTA 20000
#define MAX_TOKENS 10000

/* =====================================================
   ESTRUTURAS
   ===================================================== */

typedef struct {
    char dados[TAM_RESPOSTA];
    size_t tamanho;
} Resposta;

typedef enum {
    JSON_STRING,
    JSON_OBJETO,
    JSON_ARRAY,
    JSON_PRIMITIVO
} TipoJSON;

typedef struct {
    TipoJSON tipo;
    int inicio;
    int fim;
    int proximo;
} Token;

Token tokens[MAX_TOKENS];
int quantidadeTokens = 0;

const char *jsonOriginal = NULL;
const char *jsonAtual = NULL;

int analisarValor(int pai);
void ignorarEspacos(void);

/* =====================================================
   FUNÇÕES AUXILIARES
   ===================================================== */

void limparBuffer(void)
{
    int caractere;

    while ((caractere = getchar()) != '\n' &&
           caractere != EOF) {
    }
}

void removerQuebraLinha(char *texto)
{
    size_t tamanho = strlen(texto);

    if (tamanho > 0 && texto[tamanho - 1] == '\n') {
        texto[tamanho - 1] = '\0';
    }

    tamanho = strlen(texto);

    if (tamanho > 0 && texto[tamanho - 1] == '\r') {
        texto[tamanho - 1] = '\0';
    }
}

/* =====================================================
   VALIDAÇÃO DE TEXTOS
   ===================================================== */

void lerTexto(const char *mensagem, char *destino, int tamanho)
{
    while (1) {
        printf("%s", mensagem);

        if (fgets(destino, tamanho, stdin) == NULL) {
            destino[0] = '\0';
            return;
        }

        if (strchr(destino, '\n') == NULL) {
            limparBuffer();
        }

        removerQuebraLinha(destino);

        if (strlen(destino) == 0) {
            printf("\nEntrada inválida! O campo não pode ficar vazio.\n\n");
            continue;
        }

        return;
    }
}

/* =====================================================
   VALIDAÇÃO DE NÚMEROS INTEIROS
   ===================================================== */

int lerInteiro(const char *mensagem)
{
    char entrada[TAM];
    char *fim;
    long valor;

    while (1) {
        printf("%s", mensagem);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            return -1;
        }

        if (strchr(entrada, '\n') == NULL) {
            limparBuffer();
        }

        removerQuebraLinha(entrada);

        if (entrada[0] == '\0') {
            printf("\nEntrada inválida! Digite um número.\n\n");
            continue;
        }

        valor = strtol(entrada, &fim, 10);

        while (isspace((unsigned char)*fim)) {
            fim++;
        }

        if (fim == entrada ||
            *fim != '\0' ||
            valor < 0 ||
            valor > 2147483647) {

            printf("\nEntrada inválida! Digite um número inteiro válido.\n\n");
            continue;
        }

        return (int)valor;
    }
}

/* =====================================================
   VALIDAÇÃO DE TELEFONE BRASILEIRO
   ===================================================== */

void lerTelefone(const char *mensagem, char *destino, int tamanho)
{
    char entrada[TAM];
    char numeros[20];

    while (1) {
        int quantidade = 0;
        int invalido = 0;

        printf("%s", mensagem);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            destino[0] = '\0';
            return;
        }

        if (strchr(entrada, '\n') == NULL) {
            limparBuffer();
        }

        removerQuebraLinha(entrada);

        if (strlen(entrada) == 0) {
            printf("\nEntrada inválida! Informe o telefone.\n\n");
            continue;
        }

        for (int i = 0; entrada[i] != '\0'; i++) {
            if (isdigit((unsigned char)entrada[i])) {
                if (quantidade < (int)sizeof(numeros) - 1) {
                    numeros[quantidade++] = entrada[i];
                } else {
                    invalido = 1;
                    break;
                }
            } else if (entrada[i] != '(' &&
                       entrada[i] != ')' &&
                       entrada[i] != '-' &&
                       entrada[i] != ' ' &&
                       entrada[i] != '+') {
                invalido = 1;
                break;
            }
        }

        numeros[quantidade] = '\0';

        if (invalido || (quantidade != 10 && quantidade != 11)) {
            printf("\nTelefone inválido! Informe 10 ou 11 dígitos.\n");
            printf("Exemplo celular: (11) 99999-9999\n");
            printf("Exemplo fixo: (11) 3333-3333\n\n");
            continue;
        }

        if (quantidade == 11) {
            snprintf(
                destino,
                tamanho,
                "(%.2s) %.5s-%.4s",
                numeros,
                numeros + 2,
                numeros + 7
            );
        } else {
            snprintf(
                destino,
                tamanho,
                "(%.2s) %.4s-%.4s",
                numeros,
                numeros + 2,
                numeros + 6
            );
        }

        return;
    }
}

/* =====================================================
   VALIDAÇÃO DE E-MAIL
   ===================================================== */

int validarEmail(const char *email)
{
    if (email == NULL) {
        return 0;
    }

    int tamanho = (int)strlen(email);

    if (tamanho == 0 || tamanho > 254) {
        return 0;
    }

    const char *arroba = strchr(email, '@');

    if (arroba == NULL || strchr(arroba + 1, '@') != NULL) {
        return 0;
    }

    if (arroba == email || *(arroba + 1) == '\0') {
        return 0;
    }

    int tamanhoUsuario = (int)(arroba - email);

    if (tamanhoUsuario > 64) {
        return 0;
    }

    if (email[0] == '.' || arroba[-1] == '.') {
        return 0;
    }

    for (int i = 0; i < tamanhoUsuario; i++) {
        unsigned char caractere = (unsigned char)email[i];

        if (!(isalnum(caractere) ||
              caractere == '.' ||
              caractere == '_' ||
              caractere == '%' ||
              caractere == '+' ||
              caractere == '-')) {
            return 0;
        }

        if (caractere == '.' && email[i + 1] == '.') {
            return 0;
        }
    }

    const char *ponto = strrchr(arroba + 1, '.');

    if (ponto == NULL ||
        ponto == arroba + 1 ||
        *(ponto + 1) == '\0' ||
        strlen(ponto + 1) < 2) {
        return 0;
    }

    int inicioDominio = 1;

    for (const char *p = arroba + 1; *p != '\0'; p++) {
        unsigned char caractere = (unsigned char)*p;

        if (caractere == '.') {
            if (inicioDominio) {
                return 0;
            }

            inicioDominio = 1;
            continue;
        }

        if (!(isalnum(caractere) || caractere == '-')) {
            return 0;
        }

        if (inicioDominio && caractere == '-') {
            return 0;
        }

        if (caractere == '-' && p[1] == '.') {
            return 0;
        }

        inicioDominio = 0;
    }

    if (inicioDominio) {
        return 0;
    }

    for (const char *p = ponto + 1; *p != '\0'; p++) {
        if (!isalpha((unsigned char)*p)) {
            return 0;
        }
    }

    return 1;
}

void lerEmail(const char *mensagem, char *destino, int tamanho)
{
    while (1) {
        lerTexto(mensagem, destino, tamanho);

        if (validarEmail(destino)) {
            return;
        }

        printf("\nE-mail inválido! Digite um endereço válido.\n");
        printf("Exemplo: usuario@gmail.com\n\n");
    }
}

/* =====================================================
   VALIDAÇÃO DE DATAS
   ===================================================== */

int anoBissexto(int ano)
{
    return (ano % 400 == 0) ||
           (ano % 4 == 0 && ano % 100 != 0);
}

int diasNoMes(int mes, int ano)
{
    int dias[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (mes < 1 || mes > 12) {
        return 0;
    }

    if (mes == 2 && anoBissexto(ano)) {
        return 29;
    }

    return dias[mes - 1];
}

int validarData(int dia, int mes, int ano)
{
    if (ano < 1900 || ano > 2100) {
        return 0;
    }

    if (mes < 1 || mes > 12) {
        return 0;
    }

    if (dia < 1 || dia > diasNoMes(mes, ano)) {
        return 0;
    }

    return 1;
}

void lerData(const char *mensagem, char *destino, int tamanho)
{
    char entrada[TAM];

    int dia, mes, ano;
    int caracteresLidos;

    while (1) {
        printf("%s", mensagem);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            destino[0] = '\0';
            return;
        }

        if (strchr(entrada, '\n') == NULL) {
            limparBuffer();
        }

        removerQuebraLinha(entrada);

        if (strlen(entrada) == 0) {
            printf("\nEntrada inválida! Informe a data.\n\n");
            continue;
        }

        caracteresLidos = 0;

        if (sscanf(
            entrada,
            "%2d/%2d/%4d%n",
            &dia,
            &mes,
            &ano,
            &caracteresLidos
        ) != 3 || entrada[caracteresLidos] != '\0') {
            printf("\nData inválida! Utilize o formato DD/MM/AAAA.\n\n");
            continue;
        }

        if (!validarData(dia, mes, ano)) {
            printf("\nData inexistente ou inválida. Tente novamente.\n\n");
            continue;
        }

        snprintf(
            destino,
            tamanho,
            "%04d-%02d-%02d",
            ano,
            mes,
            dia
        );

        return;
    }
}

/* =====================================================
   VALIDAÇÃO DE DATA E HORA DO AGENDAMENTO
   ===================================================== */

void lerDataHora(const char *mensagem, char *destino, int tamanho)
{
    char entrada[TAM];

    int dia, mes, ano;
    int hora, minuto;
    int caracteresLidos;

    while (1) {
        printf("%s", mensagem);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            destino[0] = '\0';
            return;
        }

        if (strchr(entrada, '\n') == NULL) {
            limparBuffer();
        }

        removerQuebraLinha(entrada);

        if (strlen(entrada) == 0) {
            printf("\nEntrada inválida! Informe a data e o horário.\n\n");
            continue;
        }

        caracteresLidos = 0;

        if (sscanf(
            entrada,
            "%2d/%2d/%4d %2d:%2d%n",
            &dia,
            &mes,
            &ano,
            &hora,
            &minuto,
            &caracteresLidos
        ) != 5 || entrada[caracteresLidos] != '\0') {
            printf("\nFormato inválido! Utilize DD/MM/AAAA HH:MM.\n\n");
            continue;
        }

        if (!validarData(dia, mes, ano) ||
            hora < 0 || hora > 23 ||
            minuto < 0 || minuto > 59) {
            printf("\nData ou horário inválido! Tente novamente.\n\n");
            continue;
        }

        snprintf(
            destino,
            tamanho,
            "%04d-%02d-%02dT%02d:%02d:00",
            ano,
            mes,
            dia,
            hora,
            minuto
        );

        return;
    }
}

/* =====================================================
   FORMATAÇÃO DE DATAS PARA EXIBIÇÃO
   ===================================================== */

void formatarDataExibicao(
    const char *entrada,
    char *saida,
    int tamanho
)
{
    int ano, mes, dia;
    int hora, minuto;

    if (sscanf(
        entrada,
        "%4d-%2d-%2dT%2d:%2d",
        &ano,
        &mes,
        &dia,
        &hora,
        &minuto
    ) == 5) {
        snprintf(
            saida,
            tamanho,
            "%02d/%02d/%04d %02d:%02d",
            dia,
            mes,
            ano,
            hora,
            minuto
        );

        return;
    }

    if (sscanf(
        entrada,
        "%4d-%2d-%2d",
        &ano,
        &mes,
        &dia
    ) == 3) {
        snprintf(
            saida,
            tamanho,
            "%02d/%02d/%04d",
            dia,
            mes,
            ano
        );

        return;
    }

    snprintf(saida, tamanho, "%s", entrada);
}

/* =====================================================
   FORMATAÇÃO DE TELEFONES PARA EXIBIÇÃO
   ===================================================== */

void formatarTelefoneExibicao(
    const char *entrada,
    char *saida,
    int tamanho
)
{
    char numeros[20];
    int quantidade = 0;

    for (int i = 0; entrada[i] != '\0'; i++) {
        if (isdigit((unsigned char)entrada[i]) &&
            quantidade < 19) {
            numeros[quantidade++] = entrada[i];
        }
    }

    numeros[quantidade] = '\0';

    if (quantidade == 11) {
        snprintf(
            saida,
            tamanho,
            "(%.2s) %.5s-%.4s",
            numeros,
            numeros + 2,
            numeros + 7
        );
    }
    else if (quantidade == 10) {
        snprintf(
            saida,
            tamanho,
            "(%.2s) %.4s-%.4s",
            numeros,
            numeros + 2,
            numeros + 6
        );
    }
    else {
        snprintf(saida, tamanho, "%s", entrada);
    }
}

/* =====================================================
   DECODIFICAÇÃO DE CARACTERES UNICODE DO JSON
   ===================================================== */

int valorHexadecimal(char caractere)
{
    if (caractere >= '0' && caractere <= '9') {
        return caractere - '0';
    }

    if (caractere >= 'a' && caractere <= 'f') {
        return caractere - 'a' + 10;
    }

    if (caractere >= 'A' && caractere <= 'F') {
        return caractere - 'A' + 10;
    }

    return -1;
}

unsigned int lerCodigoUnicode(const char *texto)
{
    unsigned int codigo = 0;

    for (int i = 0; i < 4; i++) {
        int valor = valorHexadecimal(texto[i]);

        if (valor < 0) {
            return 0;
        }

        codigo = (codigo << 4) | (unsigned int)valor;
    }

    return codigo;
}

int adicionarUTF8(
    char *destino,
    int posicao,
    int tamanho,
    unsigned int codigo
)
{
    if (codigo <= 0x7F) {
        if (posicao + 1 >= tamanho) return posicao;

        destino[posicao++] = (char)codigo;
    }
    else if (codigo <= 0x7FF) {
        if (posicao + 2 >= tamanho) return posicao;

        destino[posicao++] = (char)(0xC0 | (codigo >> 6));
        destino[posicao++] = (char)(0x80 | (codigo & 0x3F));
    }
    else if (codigo <= 0xFFFF) {
        if (posicao + 3 >= tamanho) return posicao;

        destino[posicao++] = (char)(0xE0 | (codigo >> 12));
        destino[posicao++] = (char)(0x80 | ((codigo >> 6) & 0x3F));
        destino[posicao++] = (char)(0x80 | (codigo & 0x3F));
    }
    else if (codigo <= 0x10FFFF) {
        if (posicao + 4 >= tamanho) return posicao;

        destino[posicao++] = (char)(0xF0 | (codigo >> 18));
        destino[posicao++] = (char)(0x80 | ((codigo >> 12) & 0x3F));
        destino[posicao++] = (char)(0x80 | ((codigo >> 6) & 0x3F));
        destino[posicao++] = (char)(0x80 | (codigo & 0x3F));
    }

    return posicao;
}

/* =====================================================
   ANALISADOR JSON
   ===================================================== */

int criarToken(TipoJSON tipo, int inicio, int fim)
{
    if (quantidadeTokens >= MAX_TOKENS) {
        return -1;
    }

    int indice = quantidadeTokens++;

    tokens[indice].tipo = tipo;
    tokens[indice].inicio = inicio;
    tokens[indice].fim = fim;
    tokens[indice].proximo = indice + 1;

    return indice;
}

void ignorarEspacos(void)
{
    while (*jsonAtual &&
           (*jsonAtual == ' ' ||
            *jsonAtual == '\n' ||
            *jsonAtual == '\r' ||
            *jsonAtual == '\t')) {
        jsonAtual++;
    }
}

int analisarString(int pai)
{
    (void)pai;

    if (*jsonAtual != '"') {
        return -1;
    }

    jsonAtual++;

    int inicio = (int)(jsonAtual - jsonOriginal);

    while (*jsonAtual) {
        if (*jsonAtual == '\\') {
            jsonAtual++;

            if (*jsonAtual) {
                jsonAtual++;
            }
        }
        else if (*jsonAtual == '"') {
            int fim = (int)(jsonAtual - jsonOriginal);

            jsonAtual++;

            return criarToken(JSON_STRING, inicio, fim);
        }
        else {
            jsonAtual++;
        }
    }

    return -1;
}

int analisarObjeto(int pai)
{
    (void)pai;

    if (*jsonAtual != '{') {
        return -1;
    }

    int inicio = (int)(jsonAtual - jsonOriginal);

    jsonAtual++;

    int indice = criarToken(JSON_OBJETO, inicio, inicio);

    if (indice < 0) {
        return -1;
    }

    ignorarEspacos();

    if (*jsonAtual == '}') {
        jsonAtual++;

        tokens[indice].fim = (int)(jsonAtual - jsonOriginal);
        tokens[indice].proximo = quantidadeTokens;

        return indice;
    }

    while (*jsonAtual) {
        ignorarEspacos();

        if (analisarString(indice) < 0) {
            return -1;
        }

        ignorarEspacos();

        if (*jsonAtual != ':') {
            return -1;
        }

        jsonAtual++;

        ignorarEspacos();

        if (analisarValor(indice) < 0) {
            return -1;
        }

        ignorarEspacos();

        if (*jsonAtual == ',') {
            jsonAtual++;
        }
        else if (*jsonAtual == '}') {
            jsonAtual++;

            tokens[indice].fim = (int)(jsonAtual - jsonOriginal);
            tokens[indice].proximo = quantidadeTokens;

            return indice;
        }
        else {
            return -1;
        }
    }

    return -1;
}

int analisarArray(int pai)
{
    (void)pai;

    if (*jsonAtual != '[') {
        return -1;
    }

    int inicio = (int)(jsonAtual - jsonOriginal);

    jsonAtual++;

    int indice = criarToken(JSON_ARRAY, inicio, inicio);

    if (indice < 0) {
        return -1;
    }

    ignorarEspacos();

    if (*jsonAtual == ']') {
        jsonAtual++;

        tokens[indice].fim = (int)(jsonAtual - jsonOriginal);
        tokens[indice].proximo = quantidadeTokens;

        return indice;
    }

    while (*jsonAtual) {
        ignorarEspacos();

        if (analisarValor(indice) < 0) {
            return -1;
        }

        ignorarEspacos();

        if (*jsonAtual == ',') {
            jsonAtual++;
        }
        else if (*jsonAtual == ']') {
            jsonAtual++;

            tokens[indice].fim = (int)(jsonAtual - jsonOriginal);
            tokens[indice].proximo = quantidadeTokens;

            return indice;
        }
        else {
            return -1;
        }
    }

    return -1;
}

int analisarPrimitivo(int pai)
{
    (void)pai;

    int inicio = (int)(jsonAtual - jsonOriginal);

    while (*jsonAtual &&
           *jsonAtual != ',' &&
           *jsonAtual != ']' &&
           *jsonAtual != '}' &&
           !isspace((unsigned char)*jsonAtual)) {
        jsonAtual++;
    }

    int fim = (int)(jsonAtual - jsonOriginal);

    if (inicio == fim) {
        return -1;
    }

    return criarToken(JSON_PRIMITIVO, inicio, fim);
}

int analisarValor(int pai)
{
    ignorarEspacos();

    if (*jsonAtual == '{') {
        return analisarObjeto(pai);
    }

    if (*jsonAtual == '[') {
        return analisarArray(pai);
    }

    if (*jsonAtual == '"') {
        return analisarString(pai);
    }

    if (*jsonAtual) {
        return analisarPrimitivo(pai);
    }

    return -1;
}

int interpretarJSON(const char *json)
{
    if (json == NULL) {
        return -1;
    }

    jsonOriginal = json;
    jsonAtual = json;
    quantidadeTokens = 0;

    ignorarEspacos();

    int resultado = analisarValor(-1);

    ignorarEspacos();

    if (resultado < 0 || *jsonAtual != '\0') {
        quantidadeTokens = 0;
        return -1;
    }

    return resultado;
}

/* =====================================================
   FUNÇÕES PARA CONSULTAR O JSON
   ===================================================== */

void copiarToken(int indice, char *destino, int tamanho)
{
    if (indice < 0 ||
        indice >= quantidadeTokens ||
        destino == NULL ||
        tamanho <= 0) {
        return;
    }

    int inicio = tokens[indice].inicio;
    int fim = tokens[indice].fim;
    int posicao = 0;

    destino[0] = '\0';

    if (tokens[indice].tipo != JSON_STRING) {
        int comprimento = fim - inicio;

        if (comprimento < 0) {
            comprimento = 0;
        }

        if (comprimento >= tamanho) {
            comprimento = tamanho - 1;
        }

        memcpy(destino, jsonOriginal + inicio, comprimento);
        destino[comprimento] = '\0';

        return;
    }

    /* Decodifica os escapes JSON, inclusive Unicode. */
    for (int i = inicio; i < fim && posicao < tamanho - 1; i++) {
        unsigned char caractere = (unsigned char)jsonOriginal[i];

        if (caractere != '\\') {
            destino[posicao++] = (char)caractere;
            continue;
        }

        i++;

        if (i >= fim) {
            break;
        }

        char escape = jsonOriginal[i];

        switch (escape) {
            case '"':
                destino[posicao++] = '"';
                break;

            case '\\':
                destino[posicao++] = '\\';
                break;

            case '/':
                destino[posicao++] = '/';
                break;

            case 'b':
                destino[posicao++] = '\b';
                break;

            case 'f':
                destino[posicao++] = '\f';
                break;

            case 'n':
                destino[posicao++] = '\n';
                break;

            case 'r':
                destino[posicao++] = '\r';
                break;

            case 't':
                destino[posicao++] = '\t';
                break;

            case 'u': {
                if (i + 4 >= fim) {
                    break;
                }

                unsigned int codigo = lerCodigoUnicode(
                    jsonOriginal + i + 1
                );

                i += 4;

                /* Trata pares substitutos UTF-16. */
                if (codigo >= 0xD800 && codigo <= 0xDBFF &&
                    i + 6 < fim &&
                    jsonOriginal[i + 1] == '\\' &&
                    jsonOriginal[i + 2] == 'u') {

                    unsigned int baixo = lerCodigoUnicode(
                        jsonOriginal + i + 3
                    );

                    if (baixo >= 0xDC00 && baixo <= 0xDFFF) {
                        codigo = 0x10000 +
                            ((codigo - 0xD800) << 10) +
                            (baixo - 0xDC00);

                        i += 6;
                    }
                }

                posicao = adicionarUTF8(
                    destino,
                    posicao,
                    tamanho,
                    codigo
                );

                break;
            }

            default:
                destino[posicao++] = escape;
                break;
        }
    }

    destino[posicao] = '\0';
}

int obterCampo(int objeto, const char *chave)
{
    if (objeto < 0 ||
        objeto >= quantidadeTokens ||
        tokens[objeto].tipo != JSON_OBJETO) {
        return -1;
    }

    int i = objeto + 1;

    while (i < tokens[objeto].proximo) {
        int valor = i + 1;

        if (valor >= tokens[objeto].proximo) {
            break;
        }

        char nome[TAM];

        copiarToken(i, nome, sizeof(nome));

        if (strcmp(nome, chave) == 0) {
            return valor;
        }

        i = tokens[valor].proximo;
    }

    return -1;
}

int obterCampoAlternativo(int objeto, const char *nomes)
{
    char copia[TAM];

    strncpy(copia, nomes, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char *nome = strtok(copia, "|");

    while (nome != NULL) {
        int resultado = obterCampo(objeto, nome);

        if (resultado >= 0) {
            return resultado;
        }

        nome = strtok(NULL, "|");
    }

    return -1;
}

int localizarArray(int indice)
{
    if (indice < 0 ||
        indice >= quantidadeTokens) {
        return -1;
    }

    if (tokens[indice].tipo == JSON_ARRAY) {
        return indice;
    }

    if (tokens[indice].tipo != JSON_OBJETO) {
        return -1;
    }

    int dados = obterCampo(indice, "data");

    if (dados >= 0) {
        int resultado = localizarArray(dados);

        if (resultado >= 0) {
            return resultado;
        }
    }

    int i = indice + 1;

    while (i < tokens[indice].proximo) {
        int valor = i + 1;

        if (valor >= tokens[indice].proximo) {
            break;
        }

        if (tokens[valor].tipo == JSON_ARRAY) {
            return valor;
        }

        i = tokens[valor].proximo;
    }

    return -1;
}

/* =====================================================
   COMUNICAÇÃO COM A API
   ===================================================== */

size_t receberResposta(
    void *conteudo,
    size_t tamanho,
    size_t quantidade,
    void *usuario
)
{
    size_t total = tamanho * quantidade;

    Resposta *resposta = (Resposta *)usuario;

    if (resposta->tamanho + total >= TAM_RESPOSTA) {
        return 0;
    }

    memcpy(
        resposta->dados + resposta->tamanho,
        conteudo,
        total
    );

    resposta->tamanho += total;
    resposta->dados[resposta->tamanho] = '\0';

    return total;
}

int requisicaoAPI(
    const char *metodo,
    const char *endpoint,
    const char *json,
    Resposta *resposta
)
{
    CURL *curl = curl_easy_init();

    if (!curl) {
        printf("\nErro ao iniciar a comunicação com a API.\n");
        return 0;
    }

    resposta->tamanho = 0;
    resposta->dados[0] = '\0';

    char url[TAM];

    snprintf(
        url,
        sizeof(url),
        "%s%s",
        API_URL,
        endpoint
    );

    struct curl_slist *cabecalhos = NULL;

    cabecalhos = curl_slist_append(
        cabecalhos,
        "Content-Type: application/json; charset=utf-8"
    );

    cabecalhos = curl_slist_append(
        cabecalhos,
        "Accept: application/json"
    );

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, metodo);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, cabecalhos);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, receberResposta);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, resposta);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    if (json != NULL) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json);
        curl_easy_setopt(
            curl,
            CURLOPT_POSTFIELDSIZE,
            (long)strlen(json)
        );
    }

    CURLcode resultado = curl_easy_perform(curl);

    long statusHTTP = 0;

    curl_easy_getinfo(
        curl,
        CURLINFO_RESPONSE_CODE,
        &statusHTTP
    );

    if (resultado != CURLE_OK) {
        printf(
            "\nErro na comunicação: %s\n",
            curl_easy_strerror(resultado)
        );

        curl_slist_free_all(cabecalhos);
        curl_easy_cleanup(curl);

        return 0;
    }

    curl_slist_free_all(cabecalhos);
    curl_easy_cleanup(curl);

    if (statusHTTP < 200 || statusHTTP >= 300) {
        printf("\nA API retornou um erro HTTP: %ld\n", statusHTTP);

        if (resposta->tamanho > 0) {
            printf("%s\n", resposta->dados);
        }

        return 0;
    }

    return 1;
}

/* =====================================================
   MONTAGEM DO JSON
   ===================================================== */

int campoNumerico(const char *chave)
{
    return strcmp(chave, "idPaciente") == 0 ||
           strcmp(chave, "idProfissional") == 0 ||
           strcmp(chave, "idProcedimento") == 0 ||
           strcmp(chave, "idAgendamento") == 0 ||
           strcmp(chave, "duracaoMinutos") == 0;
}

void adicionarJSON(
    char *json,
    size_t tamanho,
    const char *chave,
    const char *valor,
    int *primeiro
)
{
    size_t posicao = strlen(json);

    if (!*primeiro) {
        if (posicao + 1 >= tamanho) {
            return;
        }

        strcat(json, ",");
    }

    *primeiro = 0;
    posicao = strlen(json);

    if (campoNumerico(chave)) {
        char *fim;
        long numero = strtol(valor, &fim, 10);

        if (*valor == '\0' || *fim != '\0' || numero <= 0) {
            printf("\nValor numérico inválido para o campo %s.\n", chave);
            return;
        }

        snprintf(
            json + posicao,
            tamanho - posicao,
            "\"%s\":%ld",
            chave,
            numero
        );

        return;
    }

    snprintf(
        json + posicao,
        tamanho - posicao,
        "\"%s\":\"",
        chave
    );

    for (int i = 0; valor[i] != '\0'; i++) {
        unsigned char caractere = (unsigned char)valor[i];

        posicao = strlen(json);

        if (posicao + 3 >= tamanho) {
            return;
        }

        if (caractere == '"' || caractere == '\\') {
            json[posicao] = '\\';
            json[posicao + 1] = (char)caractere;
            json[posicao + 2] = '\0';
        }
        else if (caractere == '\n') {
            strcat(json, "\\n");
        }
        else if (caractere == '\r') {
            strcat(json, "\\r");
        }
        else if (caractere == '\t') {
            strcat(json, "\\t");
        }
        else if (caractere >= 32) {
            json[posicao] = (char)caractere;
            json[posicao + 1] = '\0';
        }
    }

    strcat(json, "\"");
}

void montarJSON(
    char *json,
    const char *chaves[],
    const char *mensagens[],
    int quantidade
)
{
    json[0] = '\0';
    strcat(json, "{");

    int primeiro = 1;

    for (int i = 0; i < quantidade; i++) {
        char valor[TAM];

        if (campoNumerico(chaves[i])) {
            int numero;

            do {
                numero = lerInteiro(mensagens[i]);

                if (numero <= 0) {
                    printf("\nInforme um número maior que zero.\n\n");
                }

                if (strcmp(chaves[i], "duracaoMinutos") == 0 &&
                    numero > 99) {
                    printf("\nA duração deve estar entre 1 e 99 minutos.\n\n");
                    numero = 0;
                }

            } while (numero <= 0);

            snprintf(valor, sizeof(valor), "%d", numero);
        }
        else if (strcmp(chaves[i], "telefone") == 0) {
            lerTelefone(mensagens[i], valor, sizeof(valor));
        }
        else if (strcmp(chaves[i], "email") == 0) {
            lerEmail(mensagens[i], valor, sizeof(valor));
        }
        else if (strcmp(chaves[i], "dataNascimento") == 0) {
            lerData(mensagens[i], valor, sizeof(valor));
        }
        else if (strcmp(chaves[i], "dataHora") == 0) {
            lerDataHora(mensagens[i], valor, sizeof(valor));
        }
        else {
            lerTexto(mensagens[i], valor, sizeof(valor));
        }

        adicionarJSON(
            json,
            TAM_JSON,
            chaves[i],
            valor,
            &primeiro
        );
    }

    strcat(json, "}");
}

/* =====================================================
   FORMATAÇÃO DAS LISTAGENS
   ===================================================== */

void imprimirCabecalho(const char *titulo)
{
    printf("\n");
    printf("================================================\n");
    printf("\n");
    printf("             SISTEMA ODONTOCOMPANY\n");
    printf("\n");
    printf("================================================\n");
    printf("\n");
    printf("              LISTA DE %s\n", titulo);
    printf("\n");
    printf("================================================\n");
}

void imprimirCampo(
    int registro,
    const char *nomes,
    const char *rotulo
)
{
    int campo = obterCampoAlternativo(registro, nomes);

    char valor[TAM];
    char formatado[TAM];

    if (campo >= 0) {
        copiarToken(campo, valor, sizeof(valor));
    }
    else {
        strcpy(valor, "Não informado");
    }

    if (strcmp(rotulo, "Telefone") == 0) {
        formatarTelefoneExibicao(
            valor,
            formatado,
            sizeof(formatado)
        );

        strcpy(valor, formatado);
    }

    if (strcmp(rotulo, "Data de nascimento") == 0 ||
        strcmp(rotulo, "Data e hora") == 0 ||
        strcmp(rotulo, "Data do registro") == 0) {

        formatarDataExibicao(
            valor,
            formatado,
            sizeof(formatado)
        );

        strcpy(valor, formatado);
    }

    printf("%s: %s\n", rotulo, valor);
}

void listarFormatado(
    const char *endpoint,
    const char *titulo,
    const char *campos[][2],
    int quantidadeCampos
)
{
    Resposta resposta;

    if (!requisicaoAPI("GET", endpoint, NULL, &resposta)) {
        return;
    }

    int raiz = interpretarJSON(resposta.dados);

    if (raiz < 0) {
        printf("\nErro ao interpretar os dados recebidos da API.\n");
        return;
    }

    int array = localizarArray(raiz);

    if (array < 0) {
        imprimirCabecalho(titulo);
        printf("\nNenhum registro encontrado.\n");
        return;
    }

    imprimirCabecalho(titulo);

    int contador = 0;
    int i = array + 1;

    while (i < tokens[array].proximo) {
        int registro = i;

        contador++;

        printf("\n");
        printf("              %s %02d\n", titulo, contador);
        printf("\n");

        imprimirCampo(registro, campos[0][0], "ID");

        for (int j = 1; j < quantidadeCampos; j++) {
            imprimirCampo(
                registro,
                campos[j][0],
                campos[j][1]
            );
        }

        printf("\n");
        printf("================================================\n");

        i = tokens[registro].proximo;
    }

    if (contador == 0) {
        printf("\nNenhum registro encontrado.\n");
    }
}

/* =====================================================
   CADASTRO, ATUALIZAÇÃO E EXCLUSÃO
   ===================================================== */

void cadastrarOuAtualizar(
    const char *endpoint,
    const char *operacao,
    const char *chaves[],
    const char *mensagens[],
    int quantidade
)
{
    char json[TAM_JSON];
    char rota[TAM];

    int id = 0;

    if (strcmp(operacao, "PUT") == 0) {
        id = lerInteiro("\nDigite o ID do registro: ");

        if (id <= 0) {
            printf("\nID inválido.\n");
            return;
        }
    }

    montarJSON(
        json,
        chaves,
        mensagens,
        quantidade
    );

    if (strcmp(operacao, "POST") == 0) {
        snprintf(rota, sizeof(rota), "%s", endpoint);
    }
    else {
        snprintf(
            rota,
            sizeof(rota),
            "%s/%d",
            endpoint,
            id
        );
    }

    Resposta resposta;

    if (requisicaoAPI(
        operacao,
        rota,
        json,
        &resposta
    )) {
        if (strcmp(operacao, "POST") == 0) {
            printf("\nRegistro cadastrado com sucesso!\n");
        }
        else {
            printf("\nRegistro atualizado com sucesso!\n");
        }
    }
}

void excluirRegistro(const char *endpoint)
{
    int id = lerInteiro(
        "\nDigite o ID do registro que deseja excluir: "
    );

    if (id <= 0) {
        printf("\nID inválido.\n");
        return;
    }

    char rota[TAM];

    snprintf(
        rota,
        sizeof(rota),
        "%s/%d",
        endpoint,
        id
    );

    Resposta resposta;

    if (requisicaoAPI(
        "DELETE",
        rota,
        NULL,
        &resposta
    )) {
        printf("\nRegistro excluído com sucesso!\n");
    }
}

/* =====================================================
   MÓDULO DE PACIENTES
   ===================================================== */

void menuPacientes(void)
{
    const char *campos[][2] = {
        {"idPaciente|id_paciente|id", "ID"},
        {"nome", "Nome"},
        {"cpf", "CPF"},
        {"telefone", "Telefone"},
        {"email", "E-mail"},
        {"dataNascimento|data_nascimento", "Data de nascimento"},
        {"endereco", "Endereço"}
    };

    const char *chaves[] = {
        "nome",
        "cpf",
        "telefone",
        "email",
        "dataNascimento",
        "endereco"
    };

    const char *mensagens[] = {
        "Nome: ",
        "CPF: ",
        "Telefone (DDD + número): ",
        "E-mail: ",
        "Data de nascimento (DD/MM/AAAA): ",
        "Endereço: "
    };

    int opcao;

    do {
        printf("\n");
        printf("========================================\n");
        printf("             PACIENTES\n");
        printf("========================================\n");
        printf("1 - Listar pacientes\n");
        printf("2 - Cadastrar paciente\n");
        printf("3 - Atualizar paciente\n");
        printf("4 - Excluir paciente\n");
        printf("0 - Voltar\n");
        printf("========================================\n");

        opcao = lerInteiro("Escolha uma opção: ");

        switch (opcao) {
            case 1:
                listarFormatado(
                    "/pacientes",
                    "PACIENTES",
                    campos,
                    7
                );
                break;

            case 2:
                cadastrarOuAtualizar(
                    "/pacientes",
                    "POST",
                    chaves,
                    mensagens,
                    6
                );
                break;

            case 3:
                cadastrarOuAtualizar(
                    "/pacientes",
                    "PUT",
                    chaves,
                    mensagens,
                    6
                );
                break;

            case 4:
                excluirRegistro("/pacientes");
                break;

            case 0:
                break;

            default:
                printf("\nOpção inválida.\n");
        }

    } while (opcao != 0);
}

/* =====================================================
   MÓDULO DE PROFISSIONAIS
   ===================================================== */

void menuProfissionais(void)
{
    const char *campos[][2] = {
        {"idProfissional|id_profissional|id", "ID"},
        {"nome", "Nome"},
        {"especialidade", "Especialidade"},
        {"telefone", "Telefone"},
        {"email", "E-mail"}
    };

    const char *chaves[] = {
        "nome",
        "especialidade",
        "telefone",
        "email"
    };

    const char *mensagens[] = {
        "Nome: ",
        "Especialidade: ",
        "Telefone (DDD + número): ",
        "E-mail: "
    };

    int opcao;

    do {
        printf("\n");
        printf("========================================\n");
        printf("            PROFISSIONAIS\n");
        printf("========================================\n");
        printf("1 - Listar profissionais\n");
        printf("2 - Cadastrar profissional\n");
        printf("3 - Atualizar profissional\n");
        printf("4 - Excluir profissional\n");
        printf("0 - Voltar\n");
        printf("========================================\n");

        opcao = lerInteiro("Escolha uma opção: ");

        switch (opcao) {
            case 1:
                listarFormatado(
                    "/profissionais",
                    "PROFISSIONAIS",
                    campos,
                    5
                );
                break;

            case 2:
                cadastrarOuAtualizar(
                    "/profissionais",
                    "POST",
                    chaves,
                    mensagens,
                    4
                );
                break;

            case 3:
                cadastrarOuAtualizar(
                    "/profissionais",
                    "PUT",
                    chaves,
                    mensagens,
                    4
                );
                break;

            case 4:
                excluirRegistro("/profissionais");
                break;

            case 0:
                break;

            default:
                printf("\nOpção inválida.\n");
        }

    } while (opcao != 0);
}

/* =====================================================
   MÓDULO DE PROCEDIMENTOS
   ===================================================== */

void menuProcedimentos(void)
{
    const char *campos[][2] = {
        {"idProcedimento|id_procedimento|id", "ID"},
        {"nome", "Nome"},
        {"descricao", "Descrição"},
        {"duracaoMinutos|duracao_minutos", "Duração em minutos"}
    };

    const char *chaves[] = {
        "nome",
        "descricao",
        "duracaoMinutos"
    };

    const char *mensagens[] = {
        "Nome do procedimento: ",
        "Descrição: ",
        "Duração em minutos: "
    };

    int opcao;

    do {
        printf("\n");
        printf("========================================\n");
        printf("            PROCEDIMENTOS\n");
        printf("========================================\n");
        printf("1 - Listar procedimentos\n");
        printf("2 - Cadastrar procedimento\n");
        printf("3 - Atualizar procedimento\n");
        printf("4 - Excluir procedimento\n");
        printf("0 - Voltar\n");
        printf("========================================\n");

        opcao = lerInteiro("Escolha uma opção: ");

        switch (opcao) {
            case 1:
                listarFormatado(
                    "/procedimentos",
                    "PROCEDIMENTOS",
                    campos,
                    4
                );
                break;

            case 2:
                cadastrarOuAtualizar(
                    "/procedimentos",
                    "POST",
                    chaves,
                    mensagens,
                    3
                );
                break;

            case 3:
                cadastrarOuAtualizar(
                    "/procedimentos",
                    "PUT",
                    chaves,
                    mensagens,
                    3
                );
                break;

            case 4:
                excluirRegistro("/procedimentos");
                break;

            case 0:
                break;

            default:
                printf("\nOpção inválida.\n");
        }

    } while (opcao != 0);
}

/* =====================================================
   MÓDULO DE AGENDAMENTOS
   ===================================================== */

void menuAgendamentos(void)
{
    const char *campos[][2] = {
        {"idAgendamento|id_agendamento|id", "ID"},
        {"idPaciente|id_paciente", "ID do paciente"},
        {"idProfissional|id_profissional", "ID do profissional"},
        {"idProcedimento|id_procedimento", "ID do procedimento"},
        {"dataHora|data_hora", "Data e hora"},
        {"status", "Status"}
    };

    const char *chaves[] = {
        "idPaciente",
        "idProfissional",
        "idProcedimento",
        "dataHora"
    };

    const char *mensagens[] = {
        "ID do paciente: ",
        "ID do profissional: ",
        "ID do procedimento: ",
        "Data e hora (DD/MM/AAAA HH:MM): "
    };

    int opcao;

    do {
        printf("\n");
        printf("========================================\n");
        printf("             AGENDAMENTOS\n");
        printf("========================================\n");
        printf("1 - Listar agendamentos\n");
        printf("2 - Cadastrar agendamento\n");
        printf("3 - Atualizar agendamento\n");
        printf("4 - Cancelar agendamento\n");
        printf("5 - Alterar status do agendamento\n");
        printf("0 - Voltar\n");
        printf("========================================\n");

        opcao = lerInteiro("Escolha uma opção: ");

        switch (opcao) {
            case 1:
                listarFormatado(
                    "/agendamentos",
                    "AGENDAMENTOS",
                    campos,
                    6
                );
                break;

            case 2:
                cadastrarOuAtualizar(
                    "/agendamentos",
                    "POST",
                    chaves,
                    mensagens,
                    4
                );
                break;

            case 3:
                cadastrarOuAtualizar(
                    "/agendamentos",
                    "PUT",
                    chaves,
                    mensagens,
                    4
                );
                break;

            case 4:
                excluirRegistro("/agendamentos");
                break;

            case 5: {
                int id = lerInteiro(
                    "\nDigite o ID do agendamento: "
                );

                if (id <= 0) {
                    printf("\nID inválido.\n");
                    break;
                }

                char rota[TAM];
                char json[TAM_JSON];
                char status[TAM];

                snprintf(
                    rota,
                    sizeof(rota),
                    "/agendamentos/%d/status",
                    id
                );

                printf("\nNovo status:\n");
                printf("1 - Confirmado\n");
                printf("2 - Realizado\n");

                int escolha = lerInteiro("Escolha: ");

                if (escolha == 1) {
                    strcpy(status, "Confirmado");
                }
                else if (escolha == 2) {
                    strcpy(status, "Realizado");
                }
                else {
                    printf("\nOpção de status inválida.\n");
                    break;
                }

                json[0] = '\0';

                int primeiro = 1;

                strcat(json, "{");

                adicionarJSON(
                    json,
                    sizeof(json),
                    "status",
                    status,
                    &primeiro
                );

                strcat(json, "}");

                Resposta resposta;

                if (requisicaoAPI(
                    "PUT",
                    rota,
                    json,
                    &resposta
                )) {
                    printf("\nStatus atualizado com sucesso!\n");
                }

                break;
            }

            case 0:
                break;

            default:
                printf("\nOpção inválida.\n");
        }

    } while (opcao != 0);
}

/* =====================================================
   MÓDULO DE HISTÓRICO
   ===================================================== */

void menuHistorico(void)
{
    const char *campos[][2] = {
        {"idHistorico|id_historico|id", "ID"},
        {"idPaciente|id_paciente", "ID do paciente"},
        {"idAgendamento|id_agendamento", "ID do agendamento"},
        {"descricao", "Descrição"},
        {"dataRegistro|data_registro", "Data do registro"}
    };

    const char *chaves[] = {
        "idPaciente",
        "idAgendamento",
        "descricao"
    };

    const char *mensagens[] = {
        "ID do paciente: ",
        "ID do agendamento: ",
        "Descrição: "
    };

    int opcao;

    do {
        printf("\n");
        printf("========================================\n");
        printf("               HISTÓRICO\n");
        printf("========================================\n");
        printf("1 - Listar histórico\n");
        printf("2 - Cadastrar histórico\n");
        printf("3 - Atualizar histórico\n");
        printf("4 - Excluir histórico\n");
        printf("0 - Voltar\n");
        printf("========================================\n");

        opcao = lerInteiro("Escolha uma opção: ");

        switch (opcao) {
            case 1:
                listarFormatado(
                    "/historico",
                    "HISTÓRICO",
                    campos,
                    5
                );
                break;

            case 2:
                cadastrarOuAtualizar(
                    "/historico",
                    "POST",
                    chaves,
                    mensagens,
                    3
                );
                break;

            case 3:
                cadastrarOuAtualizar(
                    "/historico",
                    "PUT",
                    chaves,
                    mensagens,
                    3
                );
                break;

            case 4:
                excluirRegistro("/historico");
                break;

            case 0:
                break;

            default:
                printf("\nOpção inválida.\n");
        }

    } while (opcao != 0);
}

/* =====================================================
   MENU PRINCIPAL
   ===================================================== */

int main(void)
{
    /* Configura a entrada e a saída do terminal para UTF-8. */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    /* Configura a biblioteca C para utilizar UTF-8. */
    setlocale(LC_ALL, ".UTF8");

    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
        printf("Erro ao inicializar a biblioteca CURL.\n");
        return 1;
    }

    int opcao;

    do {
        printf("\n");
        printf("================================================\n");
        printf("\n");
        printf("             SISTEMA ODONTOCOMPANY\n");
        printf("\n");
        printf("================================================\n");
        printf("\n");
        printf("1 - Pacientes\n");
        printf("2 - Profissionais\n");
        printf("3 - Procedimentos\n");
        printf("4 - Agendamentos\n");
        printf("5 - Histórico\n");
        printf("0 - Sair\n");
        printf("\n");
        printf("================================================\n");

        opcao = lerInteiro("Escolha uma opção: ");

        switch (opcao) {
            case 1:
                menuPacientes();
                break;

            case 2:
                menuProfissionais();
                break;

            case 3:
                menuProcedimentos();
                break;

            case 4:
                menuAgendamentos();
                break;

            case 5:
                menuHistorico();
                break;

            case 0:
                printf("\nEncerrando o Sistema OdontoCompany...\n");
                break;

            default:
                printf("\nOpção inválida. Tente novamente.\n");
        }

    } while (opcao != 0);

    curl_global_cleanup();

    return 0;
}
