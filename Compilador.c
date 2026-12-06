#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdarg.h>

/*
##########################################################
    ANALISADOR LÉXICO
##########################################################
*/

typedef enum {
    FUNCTION,
    MAIN,
    LET,
    INT,
    FLOAT,
    CHAR,
    IF,
    ELSE,
    WHILE,
    PRINTLN,
    RETURN,
    LBRACKET,
    RBRACKET,
    LBRACE,
    RBRACE,
    ARROW,
    COLON,
    SEMICOLON,
    COMMA,
    ASSIGN,
    EQ,
    NE,
    GT,
    GE,
    LT,
    LE,
    PLUS,
    MINUS,
    MULT,
    DIV,
    ID,
    INT_CONST,
    FLOAT_CONST,
    CHAR_LITERAL,
    FMT_STRING,
    End_Of_File,
    ERROR
} TokenType;

// Token

typedef struct {
    TokenType type;
    char lexeme[128];
    int line;
} Token;

static int line = 1;

// Identificador de palavra reservada

TokenType identificadorToken(const char* str) {
    if (strcmp(str, "fn") == 0) return FUNCTION;
    if (strcmp(str, "main") == 0) return MAIN;
    if (strcmp(str, "let") == 0) return LET;
    if (strcmp(str, "int") == 0) return INT;
    if (strcmp(str, "float") == 0) return FLOAT;
    if (strcmp(str, "char") == 0) return CHAR;
    if (strcmp(str, "if") == 0) return IF;
    if (strcmp(str, "else") == 0) return ELSE;
    if (strcmp(str, "while") == 0) return WHILE;
    if (strcmp(str, "println") == 0) return PRINTLN;
    if (strcmp(str, "return") == 0) return RETURN;

    return ID;
}

// Função cria token

Token makeToken(TokenType type, const char* lexeme) {
    Token token;
    
    token.type = type;
    strncpy(token.lexeme, lexeme, sizeof(token.lexeme) - 1);
    token.line = line;
    return token;
}

Token lerIdenficador(FILE *file, int first) {
    char lexema[128];
    int c;
    int i = 0;

    lexema[i++] = (char)first;

    while ((c = fgetc(file)) != EOF && (isalnum(c) || c == '_')) {
        if (i < sizeof(lexema) - 1) { // Evitar estouro de buffer
            lexema[i++] = (char)c;
        }
    }

    lexema[i] = '\0';

    // Lookahead
    if(c != EOF) {
        ungetc(c, file);
    }

    TokenType type = identificadorToken(lexema);
    return makeToken(type, lexema);
}

Token lerNumero(FILE *file, int first) {
    char lexema[128];
    int c;
    int i = 0;
    int pontoDecimal = 0;

    lexema[i++] = (char)first;

    while ((c = fgetc(file)) != EOF && (isdigit(c) || c == '.')) {

        if (c == '.') {
            if (pontoDecimal) {
                break;
            }
            pontoDecimal = 1;
        }
        if (i < sizeof(lexema) - 1) {
            lexema[i++] = (char)c;
        }
    }

    lexema[i] = '\0';

    if(isalpha(c)) {
            do {
                c = fgetc(file);
            } while (c == ' ' || c == '\t' || c == '\r');
            ungetc(c, file);
            return makeToken(ERROR, "Número seguido de letra");
        }


    if(lexema[i - 1] == '.') {
        ungetc(c, file);
        return makeToken(ERROR, "Número com ponto decimal no final");
    }


    if(c != EOF) {
        ungetc(c, file);
    }

    TokenType type = pontoDecimal ? FLOAT_CONST : INT_CONST;
    return makeToken(type, lexema);
}

Token lerString(FILE *file){
    char lexema[128];
    int c;
    int i = 0;

    while ((c = fgetc(file)) != EOF && c != '"') {

        if(c == '\n') {
            line++;
            return makeToken(ERROR, "String não fechada");
        }

        if (i < sizeof(lexema) - 1) {
            lexema[i++] = (char)c;
        }
    }

    lexema[i] = '\0';

    c = fgetc(file);

    if(c != EOF) {
        ungetc(c, file);
    }

    return makeToken(FMT_STRING, lexema);
}

Token lerChar(FILE *file){
    char lexema[128];
    int c;
    int i = 0;

    c = fgetc(file);
    if(c == '\n' || c == EOF) {
        line++;
        return makeToken(ERROR, "Char não fechado");
    }

    if (c == '\'') {
        fgetc(file); // Consumir o '
        return makeToken(CHAR_LITERAL, "");
    }

    lexema[i++] = (char)c;

    // Consumir o '
    if((c = fgetc(file)) != '\'') {
        if(c == '\n') {
            line++;
            return makeToken(ERROR, "Char não fechado");
        }
        ungetc(c, file);
        return makeToken(ERROR, "Char não fechado");
    }

    c = fgetc(file);
    if(c != EOF) {
        ungetc(c, file);
    }

    lexema[i] = '\0';
    return makeToken(CHAR_LITERAL, lexema);
}

Token errorToken(char lexema) {
    fprintf(stderr, "Erro léxico na linha %d: token inválido '%c'\n", line, lexema);
    return makeToken(ERROR, &lexema);
}

Token nextToken(FILE *file) {
    int c;
    int next = 0;

    while ((c = fgetc(file)) != EOF) {
        
        if(c == ' ' || c == '\t' || c == '\r') {
            continue;
        }
        
        if (c == '\n') {
            line++;
            continue;
        }

        if (isalpha(c)) {
            return lerIdenficador(file, c);
        }

        if (isdigit(c)) {
            return lerNumero(file, c);
        }

        if (c == '"') {
            return lerString(file);
        }

        if (c == '\''){
            return lerChar(file);
        }

        switch (c){
            case '{':
                return makeToken(LBRACE, "{");
            case '}':
                return makeToken(RBRACE, "}");
            case '(':
                return makeToken(LBRACKET, "(");
            case ')':
                return makeToken(RBRACKET, ")");
            case '-':
                next = fgetc(file);
                if (next == '>') {
                    return makeToken(ARROW, "->");
                } else {
                    if(next != EOF) {
                        ungetc(next, file);
                    }
                    return makeToken(MINUS, "-");
                }
            case ':':
                return makeToken(COLON, ":");
            case ';':
                return makeToken(SEMICOLON, ";");
            case ',':
                return makeToken(COMMA, ",");
            case '=':
                next = fgetc(file);
                if (next == '=') {
                    return makeToken(EQ, "==");
                } else {
                    if(next != EOF) {
                        ungetc(next, file);
                    }
                    return makeToken(ASSIGN, "=");
                }
            case '!':
                next = fgetc(file);
                if (next == '=') {
                    return makeToken(NE, "!=");
                } else {
                    if(next != EOF) {
                        ungetc(next, file);
                    }
                    return errorToken('!');
                }
            case '>':
                next = fgetc(file);
                if (next == '=') {
                    return makeToken(GE, ">=");
                } else {
                    if(next != EOF) {
                        ungetc(next, file);
                    }
                    return makeToken(GT, ">");
                }
            case '<':
                next = fgetc(file);
                if (next == '=') {
                    return makeToken(LE, "<=");
                } else {
                    if(next != EOF) {
                        ungetc(next, file);
                    }
                    return makeToken(LT, "<");
                }
            case '+':
                return makeToken(PLUS, "+");
            case '*':
                return makeToken(MULT, "*");
            case '/':
                return makeToken(DIV, "/");
            default:
                return errorToken((char)c);
        }
        
    }

    return makeToken(End_Of_File, "");
}

const char* nomeToken(TokenType t) {
    switch (t) {
        case FUNCTION: return "FUNCTION";
        case MAIN: return "MAIN";
        case LET: return "LET";
        case INT: return "INT";
        case FLOAT: return "FLOAT";
        case CHAR: return "CHAR";
        case IF: return "IF";
        case ELSE: return "ELSE";
        case WHILE: return "WHILE";
        case PRINTLN: return "PRINTLN";
        case RETURN: return "RETURN";
        case LBRACKET: return "LBRACKET";
        case RBRACKET: return "RBRACKET";
        case LBRACE: return "LBRACE";
        case RBRACE: return "RBRACE";
        case ARROW: return "ARROW";
        case COLON: return "COLON";
        case SEMICOLON: return "SEMICOLON";
        case COMMA: return "COMMA";
        case ASSIGN: return "ASSIGN";
        case EQ: return "EQ";
        case NE: return "NE";
        case GT: return "GT";
        case GE: return "GE";
        case LT: return "LT";
        case LE: return "LE";
        case PLUS: return "PLUS";
        case MINUS: return "MINUS";
        case MULT: return "MULT";
        case DIV: return "DIV";
        case ID: return "ID";
        case INT_CONST: return "INT_CONST";
        case FLOAT_CONST: return "FLOAT_CONST";
        case CHAR_LITERAL: return "CHAR_LITERAL";
        case FMT_STRING: return "FMT_STRING";
        case ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

// Escreve um token do vetor no arquivo de saída (saida_tokens.txt).
// No primeiro token (indice 0) escreve também o cabeçalho.
void escreverToken(FILE *arquivo, int indice, Token *token) {
    if (arquivo == NULL) {
        return;
    }
    if (indice == 0) {
        fprintf(arquivo, "%-7s %-6s %-14s %s\n", "indice", "linha", "tipo", "lexema");
    }
    fprintf(arquivo, "%-7d %-6d %-14s %s\n", indice, token->line, nomeToken(token->type), token->lexeme);
}

/*
##########################################################
    TABELA DE SÍMBOLOS
##########################################################
*/

// Tipos de erro de declaração/uso de identificadores.
// A mensagem de cada um é gerada dentro de erroDeclaracao (seção da análise semântica).
typedef enum {
    ERRO_JA_DECLARADA,            // variável já declarada
    ERRO_NAO_DECLARADA,           // variável não declarada
    ERRO_DECLARADA_COMO_FUNCAO,   // variável já declarada como função
    ERRO_FUNCAO_REDEFINIDA,       // função definida mais de uma vez
    ERRO_FUNCAO_NAO_DEFINIDA,     // função chamada antes de ser definida
    ERRO_VARIAVEL_CHAMADA         // variável não pode ser chamada como função
} ErroDeclaracao;

// Definida na seção da análise semântica
void erroDeclaracao(Token *token, ErroDeclaracao tipo);

typedef enum {
    DATA_ERROR = -1,
    DATA_INT,
    DATA_FLOAT,
    DATA_CHAR,
    DATA_VOID
}DataTypes;

DataTypes tipoDoToken(TokenType t){
    switch(t){
        case INT:
        case INT_CONST:
            return DATA_INT;
        case FLOAT:
        case FLOAT_CONST:
            return DATA_FLOAT;
        case CHAR:
        case CHAR_LITERAL:
            return DATA_CHAR;
        default:
            return DATA_ERROR;
    }
}
 
#define MAX_ARGS 32
 
typedef struct FunctionRegister {
    char name[128];                  
    int line;                        
    int num_args;
    char args[MAX_ARGS][128];        // lexema de cada argumento
    struct FunctionRegister *prox;   // próxima chamada da mesma tabela
} FunctionRegister;
 
typedef struct Simbolo {
    char name[128];                  // chave (lexema)
    DataTypes datatype;
    int is_param;
    int pos_param;                   // -1 para variável local
    FunctionRegister **call_refs;    // ponteiros para as chamadas desta função (NULL se não houver)
    int num_refs;
    int is_func;                     // 1 = função, 0 = variável/parâmetro
    struct Simbolo *prox;
} Simbolo;
 
typedef struct TabelaSimbolos {
    char nomeFuncao[128];
    DataTypes ret_type;              // DATA_VOID se não tiver "-> Type"
    Simbolo *simbolos;               
    FunctionRegister *chamadas;      // Ordem em que aparecem
    struct TabelaSimbolos *prox;     // tabela da próxima função
} TabelaSimbolos;

static TabelaSimbolos *listaTabelas = NULL;   
static TabelaSimbolos *tabelaAtual = NULL;    
 
// Cria a tabela de uma nova função e coloca na lista de tabelas.
TabelaSimbolos *abrirEscopo(const char *nomeFuncao){
    TabelaSimbolos *nova = malloc(sizeof(TabelaSimbolos));
    if(nova == NULL) {
        fprintf(stderr, "Erro: memória insuficiente para criar a tabela de símbolos\n");
        exit(1);
    }
 
    strncpy(nova->nomeFuncao, nomeFuncao, sizeof(nova->nomeFuncao) - 1);
    nova->nomeFuncao[sizeof(nova->nomeFuncao) - 1] = '\0';
    nova->ret_type = DATA_VOID;
    nova->simbolos = NULL;
    nova->chamadas = NULL;
    nova->prox = NULL;
 
    if(listaTabelas == NULL) {
        listaTabelas = nova;
    }else{
        TabelaSimbolos *t = listaTabelas;
        while(t->prox != NULL) {
            t = t->prox;
        }
        t->prox = nova;
    }
 
    tabelaAtual = nova;
    return nova;
}
 
// Fechar tabela
void fecharEscopo(void){
    tabelaAtual = NULL;
}

TabelaSimbolos *buscarTabela(const char *nomeFuncao){
    TabelaSimbolos *t = listaTabelas;
    while(t != NULL) {
        if(strcmp(t->nomeFuncao, nomeFuncao) == 0) {
            return t;
        }
        t = t->prox;
    }
    return NULL;
}
 
// Buscar simbolo na tabela
Simbolo *buscarSimbolo(TabelaSimbolos *tabela, const char *name){
    if(tabela == NULL) {
        return NULL;
    }
 
    Simbolo *s = tabela->simbolos;
    while(s != NULL) {
        if(strcmp(s->name, name) == 0) {
            return s;
        }
        s = s->prox;
    }
    return NULL;
}
 
// Inserir simbolo na tabela atual
Simbolo *inserir(TabelaSimbolos *tabela, const char *name, DataTypes datatype, int is_param, int pos_param){
    if(buscarSimbolo(tabela, name) != NULL) {
        return NULL;
    }
 
    Simbolo *novo = malloc(sizeof(Simbolo));
    if(novo == NULL) {
        fprintf(stderr, "Erro: memória insuficiente para inserir na tabela de símbolos\n");
        exit(1);
    }


    strncpy(novo->name, name, sizeof(novo->name) - 1);
    novo->name[sizeof(novo->name) - 1] = '\0';
    novo->datatype = datatype;
    novo->is_param = is_param;
    novo->pos_param = pos_param;
    novo->call_refs = NULL;
    novo->num_refs = 0;
    novo->is_func = 0;
    novo->prox = NULL;
 
    if(tabela->simbolos == NULL) {
        tabela->simbolos = novo;
    }else{
        Simbolo *s = tabela->simbolos;
        while(s->prox != NULL) {
            s = s->prox;
        }
        s->prox = novo;
    }
    return novo;
}

// Insere na tabela atual; acusa redeclaração
Simbolo *declararSimbolo(Token *id, DataTypes tipo, int is_param, int pos_param){
    Simbolo *existente = buscarSimbolo(tabelaAtual, id->lexeme);
    if(existente != NULL) {
        erroDeclaracao(id, existente->is_func ? ERRO_DECLARADA_COMO_FUNCAO : ERRO_JA_DECLARADA);
    }
    return inserir(tabelaAtual, id->lexeme, tipo, is_param, pos_param);
}

// FunctionRegister

FunctionRegister *registrarChamada(TabelaSimbolos *tabela, Token *nomeChamada){
    FunctionRegister *reg = malloc(sizeof(FunctionRegister));
    if(reg == NULL) {
        fprintf(stderr, "Erro: memória insuficiente para registrar a chamada\n");
        exit(1);
    }
    strncpy(reg->name, nomeChamada->lexeme, sizeof(reg->name) - 1);
    reg->name[sizeof(reg->name) - 1] = '\0';
    reg->line = nomeChamada->line;
    reg->num_args = 0;
    reg->prox = NULL;

    // Adiciona no final
    if(tabela->chamadas == NULL) {
        tabela->chamadas = reg;
    }else{
        FunctionRegister *r = tabela->chamadas;
        while(r->prox != NULL) {
            r = r->prox;
        }
        r->prox = reg;
    }

    // Adiciona chamada na tabela de símbolos da função atual
    Simbolo *s = buscarSimbolo(tabela, nomeChamada->lexeme);
    if(s == NULL) {
        TabelaSimbolos *chamada = buscarTabela(nomeChamada->lexeme);
        if(chamada == NULL) {
            erroDeclaracao(nomeChamada, ERRO_FUNCAO_NAO_DEFINIDA);
        }
        s = inserir(tabela, nomeChamada->lexeme, chamada->ret_type, 0, -1);
        s->is_func = 1;
    }else if(!s->is_func) {
        erroDeclaracao(nomeChamada, ERRO_VARIAVEL_CHAMADA);
    }

    // call_refs aponta para o registro
    FunctionRegister **refs = realloc(s->call_refs, (s->num_refs + 1) * sizeof(FunctionRegister *));
    if(refs == NULL) {
        fprintf(stderr, "Erro: memória insuficiente para registrar a chamada\n");
        exit(1);
    }
    s->call_refs = refs;
    s->call_refs[s->num_refs] = reg;
    s->num_refs++;

    return reg;
}

void adicionarArgumento(FunctionRegister *reg, Token *arg){
    strncpy(reg->args[reg->num_args], arg->lexeme, sizeof(reg->args[0]) - 1);
    reg->args[reg->num_args][sizeof(reg->args[0]) - 1] = '\0';
    reg->num_args++;
}

void inserirPrint(void){
    if(buscarSimbolo(tabelaAtual, "println") == NULL) {
        Simbolo *p = inserir(tabelaAtual, "println", DATA_VOID, 0, -1);
        p->is_func = 1;
    }
}

// Armazenar tabelas no arquivo de saída

const char *nomeDataType(DataTypes d){
    switch(d){
        case DATA_INT: return "int";
        case DATA_FLOAT: return "float";
        case DATA_CHAR: return "char";
        case DATA_VOID: return "void";
        default: return "error";
    }
}

int numeroDaChamada(TabelaSimbolos *tabela, FunctionRegister *reg){
    int n = 1;
    FunctionRegister *r = tabela->chamadas;
    while(r != NULL && r != reg) {
        r = r->prox;
        n++;
    }
    return n;
}

void imprimirTabelas(FILE *arquivo){
    TabelaSimbolos *t = listaTabelas;
    while(t != NULL) {
        fprintf(arquivo, "==================================================================\n");
        fprintf(arquivo, "Tabela de símbolos da função: %s\n", t->nomeFuncao);
        fprintf(arquivo, "ret_type(%s) = %s\n", t->nomeFuncao, nomeDataType(t->ret_type));
        fprintf(arquivo, "------------------------------------------------------------------\n");
        fprintf(arquivo, "%-12s %-12s %-9s %-9s %-10s %s\n",
                "chave", "name", "datatype", "is_param", "pos_param", "call_refs");

        Simbolo *s = t->simbolos;
        if(s == NULL) {
            fprintf(arquivo, "(tabela vazia)\n");
        }
        while(s != NULL) {
            fprintf(arquivo, "%-12s %-12s %-9s %-9s %-10d ",
                    s->name, s->name, nomeDataType(s->datatype),
                    s->is_param ? "true" : "false", s->pos_param);
            if(s->num_refs == 0) {
                fprintf(arquivo, "NULL\n");
            }else{
                // cada referência aponta para um FunctionRegister da lista abaixo
                for(int i = 0; i < s->num_refs; i++) {
                    fprintf(arquivo, "%sFunctionRegister #%d", i > 0 ? ", " : "", numeroDaChamada(t, s->call_refs[i]));
                }
                fprintf(arquivo, "\n");
            }
            s = s->prox;
        }

        fprintf(arquivo, "\nFunctionRegister das chamadas feitas em %s:\n", t->nomeFuncao);
        if(t->chamadas == NULL) {
            fprintf(arquivo, "  (nenhuma chamada)\n");
        }
        int n = 1;
        FunctionRegister *r = t->chamadas;
        while(r != NULL) {
            fprintf(arquivo, "  #%d  name = %s | num_args = %d | args = [", n, r->name, r->num_args);
            for(int i = 0; i < r->num_args; i++) {
                fprintf(arquivo, "%s%s", i > 0 ? ", " : "", r->args[i]);
            }
            fprintf(arquivo, "]\n");
            r = r->prox;
            n++;
        }
        fprintf(arquivo, "\n");
        t = t->prox;
    }
}

// Free em todas as tabelas
void liberarTabelas(void){
    TabelaSimbolos *t = listaTabelas;
    while(t != NULL) {
        Simbolo *s = t->simbolos;
        while(s != NULL) {
            Simbolo *proxSimbolo = s->prox;
            free(s->call_refs);   // só o vetor de ponteiros: os registros são liberados abaixo
            free(s);
            s = proxSimbolo;
        }

        FunctionRegister *r = t->chamadas;
        while(r != NULL) {
            FunctionRegister *proxRegistro = r->prox;
            free(r);
            r = proxRegistro;
        }

        TabelaSimbolos *proxTabela = t->prox;
        free(t);
        t = proxTabela;
    }
    listaTabelas = NULL;
    tabelaAtual = NULL;
}

/*
##########################################################
    ÁRVORE DE SINTAXE ABSTRATA (ASA)
##########################################################
*/

// Tipos de nós.
typedef enum {
    NODE_FUNCTION,      
    NODE_RELOP,         
    NODE_ARITOP,        
    NODE_ASSIGN,        
    NODE_IF,            
    NODE_WHILE,         
    NODE_PRINT,         
    NODE_RETURN,        
    NODE_CALL,          
    NODE_BLOCO,         
    NODE_ID,            
    NODE_INTCONST,      
    NODE_FLOATCONST,    
    NODE_CHARCONST      
} NodeType;

typedef struct Astnode {
    NodeType node_type;          
    struct Astnode **children;   
    int num_children;            
    DataTypes data_type;         
    char *op;                    
    Token *token;  // token origem do nó
    Simbolo *simbolo;  // Para o IdNode (Analise semantica na ASA)
} Astnode;

// Lista para armazenar a ASA de cada função
typedef struct EntradaAst {
    char nome[128];
    Astnode *raiz;  // FunctionNode 
    struct EntradaAst *prox;
} EntradaAst;

static EntradaAst *ast_global = NULL;

// Cria um nó (sem filhos)
Astnode *novoNo(NodeType tipo, Token *token){
    Astnode *no = malloc(sizeof(Astnode));
    if(no == NULL) {
        fprintf(stderr, "Erro: memória insuficiente para criar um nó da ASA\n");
        exit(1);
    }

    no->node_type = tipo;
    no->children = NULL;
    no->num_children = 0;
    no->data_type = DATA_ERROR;   // ainda não determinado
    no->op = NULL;
    no->token = token;
    no->simbolo = NULL;
    return no;
}

// Cria IdNode já ligado ao símbolo da tabela atual.
Astnode *novoNoId(Token *id){
    Astnode *no = novoNo(NODE_ID, id);
    no->simbolo = buscarSimbolo(tabelaAtual, id->lexeme);
    return no;
}

// Coloca o filho no fim do vetor
void adicionarFilho(Astnode *pai, Astnode *filho){
    Astnode **filhos = realloc(pai->children, (pai->num_children + 1) * sizeof(Astnode *));
    if(filhos == NULL) {
        fprintf(stderr, "Erro: memória insuficiente para criar um nó da ASA\n");
        exit(1);
    }
    pai->children = filhos;
    pai->children[pai->num_children] = filho;
    pai->num_children++;
}

// Cria Nó folha para constante
Astnode *novoNoConstante(Token *token){
    NodeType tipo = NODE_INTCONST;
    if(token->type == FLOAT_CONST) {
        tipo = NODE_FLOATCONST;
    }else if(token->type == CHAR_LITERAL) {
        tipo = NODE_CHARCONST;
    }

    Astnode *no = novoNo(tipo, token);
    no->data_type = tipoDoToken(token->type);
    return no;
}

// Cria Nó RelOp ou AritOp
Astnode *novoNoOperacao(NodeType tipo, Token *operador, Astnode *esq, Astnode *dir){
    Astnode *no = novoNo(tipo, operador);
    no->op = operador->lexeme;
    adicionarFilho(no, esq);
    adicionarFilho(no, dir);
    return no;
}

// Armazena a ASA de uma função na lista
void inserirAst(const char *nome, Astnode *nofn){
    EntradaAst *nova = malloc(sizeof(EntradaAst));
    if(nova == NULL) {
        fprintf(stderr, "Erro: memória insuficiente para guardar a ASA\n");
        exit(1);
    }

    strncpy(nova->nome, nome, sizeof(nova->nome) - 1);
    nova->nome[sizeof(nova->nome) - 1] = '\0';
    nova->raiz = nofn;
    nova->prox = NULL;

    if(ast_global == NULL) {
        ast_global = nova;
    }else{
        EntradaAst *e = ast_global;
        while(e->prox != NULL) {
            e = e->prox;
        }
        e->prox = nova;
    }
}

// Renomeações para arquivo de saida
const char *nomeNo(NodeType t){
    switch(t){
        case NODE_FUNCTION: return "FunctionNode";
        case NODE_RELOP: return "RelOp";
        case NODE_ARITOP: return "AritOp";
        case NODE_ASSIGN: return "AssignNode";
        case NODE_IF: return "IfNode";
        case NODE_WHILE: return "WhileNode";
        case NODE_PRINT: return "PrintNode";
        case NODE_RETURN: return "ReturnNode";
        case NODE_CALL: return "CallNode";
        case NODE_BLOCO: return "Bloco";
        case NODE_ID: return "IdNode";
        case NODE_INTCONST: return "IntconstNode";
        case NODE_FLOATCONST: return "FloatconstNode";
        case NODE_CHARCONST: return "CharconstNode";
        default: return "UNKNOWN";
    }
}

// Imprimir nó para o arquivo
void imprimirNo(FILE *arquivo, Astnode *no, int nivel){
    for(int i = 0; i < nivel; i++) {
        fprintf(arquivo, "    ");
    }
    fprintf(arquivo, "%s", nomeNo(no->node_type));

    // Atributo de cada tipo de nó
    switch(no->node_type){
        case NODE_RELOP:
        case NODE_ARITOP:
            fprintf(arquivo, " (op: %s)", no->op);
            break;
        case NODE_FUNCTION:
        case NODE_CALL:
        case NODE_ID:
        case NODE_INTCONST:
        case NODE_FLOATCONST:
            fprintf(arquivo, " (%s)", no->token->lexeme);
            break;
        case NODE_CHARCONST:
            fprintf(arquivo, " ('%s')", no->token->lexeme);
            break;
        case NODE_PRINT:
            fprintf(arquivo, " (\"%s\")", no->token->lexeme);
            break;
        default:
            break;
    }

    // O tipo aparece quando já foi determinado
    if(no->data_type != DATA_ERROR) {
        fprintf(arquivo, " [tipo: %s]", nomeDataType(no->data_type));
    }
    fprintf(arquivo, "\n");

    for(int i = 0; i < no->num_children; i++) {
        imprimirNo(arquivo, no->children[i], nivel + 1);
    }
}

// Imprime as ASAs
void imprimirAsts(FILE *arquivo){
    EntradaAst *e = ast_global;
    while(e != NULL) {
        fprintf(arquivo, "==================================================================\n");
        fprintf(arquivo, "ASA da função: %s\n", e->nome);
        fprintf(arquivo, "------------------------------------------------------------------\n");
        imprimirNo(arquivo, e->raiz, 0);
        fprintf(arquivo, "\n");
        e = e->prox;
    }
}

// Free em todas as ASAs
void liberarNo(Astnode *no){
    for(int i = 0; i < no->num_children; i++) {
        liberarNo(no->children[i]);
    }
    free(no->children);
    free(no);
}

void liberarAsts(void){
    EntradaAst *e = ast_global;
    while(e != NULL) {
        EntradaAst *proxEntrada = e->prox;
        liberarNo(e->raiz);
        free(e);
        e = proxEntrada;
    }
    ast_global = NULL;
}

/*
##########################################################
    ANALISADOR SINTÁTICO + ASA + TABELA DE SÍMBOLOS
##########################################################
*/

static Token *tokens = NULL;      // vetor de tokens
static int totalTokens = 0;       // quantidade de tokens no vetor
static int atual = 0;             // token atual
 
static FILE *saidaErros = NULL;   // arquivo onde o erro sintático é gravado
 

void iniciarParser(Token *vetor, int total, FILE *arquivoErros) {
    tokens = vetor;
    totalTokens = total;
    atual = 0;
    saidaErros = arquivoErros;
}
 

Token *tokenAtual(void) {
    return &tokens[atual];
}
 
Token *proximoToken(void) {
    if (tokens[atual].type != End_Of_File && atual < totalTokens - 1) {
        atual++;
    }
    return &tokens[atual];
}
 

void erroSintatico(const char *esperado) {
    Token *t = tokenAtual();
    char mensagem[512];
 
    if (t->type == End_Of_File) {
        snprintf(mensagem, sizeof(mensagem),
                 "Erro sintático na linha %d: esperado %s, mas o arquivo terminou",
                 t->line, esperado);
    } else {
        snprintf(mensagem, sizeof(mensagem),
                 "Erro sintático na linha %d: esperado %s, mas encontrado %s '%s'",
                 t->line, esperado, nomeToken(t->type), t->lexeme);
    }
 
    if (saidaErros) {
        fprintf(saidaErros, "%s\n", mensagem);
        fclose(saidaErros);
    }
    fprintf(stderr, "%s\nCompilação interrompida.\n", mensagem);
    exit(1);
}

Token *casar(TokenType esperado) {
    Token *t = tokenAtual();
 
    if (t->type != esperado) {
        erroSintatico(nomeToken(esperado));
    }
 
    proximoToken();
    return t;
}

// Descida Recursiva

// Registro da chamada 
static FunctionRegister *registroAtual = NULL;

// Declaração das funções produções

void programa(void);
void funcaoseq(void);
void funcao(void);
Token *nomefuncao(void);
void listaparams(void);
void listaparams2(int pos);
DataTypes tiporetornofuncao(void);
Astnode *bloco(void);
void sequencia(Astnode *nobloco);
void declaracao(void);
Simbolo *varlist(void);
void varlist2(void);
DataTypes type(void);
Astnode *comando(void);
Astnode *atribuicaoouchamada(Astnode *idnode);
Astnode *comandose(void);
Astnode *comandosenao(Astnode *noif);
Astnode *expr(void);
Astnode *expropc(Astnode *esq);
Token *opigual(void);
Astnode *rel(void);
Astnode *relopc(Astnode *esq);
Token *oprel(void);
Astnode *adicao(void);
Astnode *adicaoopc(Astnode *esq);
Token *opadicao(void);
Astnode *termo(void);
Astnode *termoopc(Astnode *esq);
Token *opmult(void);
Astnode *fator(void);
Astnode *chamadafuncao(Token *nome);
void listaargs(Astnode *pai);
void listaargs2(Astnode *pai);
Astnode *arg(void);

// Mensagens de erro para reuso
#define ESPERADO_EXPR "ID, INT_CONST, FLOAT_CONST, CHAR_LITERAL ou LBRACKET"
#define ESPERADO_ARG  "ID, INT_CONST, FLOAT_CONST ou CHAR_LITERAL"

// Conjunto First(Comando) = { ID, IF, LBRACE, WHILE, PRINTLN, RETURN }
// Para reuso
int firstComando(void){
    TokenType t = tokenAtual()->type;
    return t == ID || t == IF || t == LBRACE || t == WHILE || t == PRINTLN || t == RETURN;
}

// Conjunto First(Expr) = First(Rel) = First(Adicao) = First(Termo) = First(Fator)
//             = { ID, INT_CONST, FLOAT_CONST, CHAR_LITERAL, LBRACKET }
// Para reuso
int firstExpr(void){
    TokenType t = tokenAtual()->type;
    return t == ID || t == INT_CONST || t == FLOAT_CONST || t == CHAR_LITERAL || t == LBRACKET;
}

// Conjunto First(Arg) = { ID, INT_CONST, FLOAT_CONST, CHAR_LITERAL }
// Para reuso
int firstArg(void){
    TokenType t = tokenAtual()->type;
    return t == ID || t == INT_CONST || t == FLOAT_CONST || t == CHAR_LITERAL;
}

// Programa → Funcao FuncaoSeq
void programa(void){
    ast_global = NULL;   // Lista que guarda a ASA
    if(tokenAtual()->type == FUNCTION) {
        funcao();
        funcaoseq();
    }else{
        erroSintatico("FUNCTION");
    }
    if(tokenAtual()->type != End_Of_File) {
        erroSintatico("FUNCTION ou fim do arquivo");
    }
}

// Funcao → fn NomeFuncao ( ListaParams ) TipoRetornoFuncao Bloco
void funcao(void){
    casar(FUNCTION);
    Token *nome = NULL;
    if(tokenAtual()->type == ID || tokenAtual()->type == MAIN){
        nome = nomefuncao();   // abre o escopo (tabela de símbolos) 
    }else{
        erroSintatico("ID ou MAIN");
    }
    Astnode *nofn = novoNo(NODE_FUNCTION, nome);   // nó raiz da função
    casar(LBRACKET);
    if(tokenAtual()->type == ID) {
        listaparams();
    }
    casar(RBRACKET);
    if(tokenAtual()->type == ARROW) {
        tabelaAtual->ret_type = tiporetornofuncao();  
    }
    Astnode *nobloco = NULL;
    if(tokenAtual()->type == LBRACE) {
        nobloco = bloco();
    }else{
        erroSintatico("LBRACE");
    }
    adicionarFilho(nofn, nobloco);
    inserirAst(nome->lexeme, nofn);
    // Fim do escopo (fecha tabela de símbolos)
    fecharEscopo();
}

// ListaParams → ID : Type ListaParams2 | ε   
void listaparams(void){
    Token *id = casar(ID);
    casar(COLON);
    DataTypes tipo = DATA_ERROR;
    if(tokenAtual()->type == INT || tokenAtual()->type == FLOAT || tokenAtual()->type == CHAR) {
        tipo = type();
    }else{
        erroSintatico("INT, FLOAT ou CHAR");
    }
    declararSimbolo(id, tipo, 1, 0);   // primeiro pos_param = 0
    if(tokenAtual()->type == COMMA) {
        listaparams2(1);
    }
}

// ListaParams2 → , ID : Type ListaParams2 | ε
void listaparams2(int pos){
    casar(COMMA);
    Token *id = casar(ID);
    casar(COLON);
    DataTypes tipo = DATA_ERROR;
    if(tokenAtual()->type == INT || tokenAtual()->type == FLOAT || tokenAtual()->type == CHAR) {
        tipo = type();
    }else{
        erroSintatico("INT, FLOAT ou CHAR");
    }
    // Atualizar a posição do parametro
    declararSimbolo(id, tipo, 1, pos);
    if(tokenAtual()->type == COMMA) {
        listaparams2(pos + 1);
    }
}

// Type → int | float | char
DataTypes type(void){
    Token *t = casar(tokenAtual()->type);
    return tipoDoToken(t->type);   
}

// NomeFuncao → ID | MAIN
// Abre o escopo da função (cria a tabela)
Token *nomefuncao(void){
    Token *nome = NULL;
    if(tokenAtual()->type == ID) {
        nome = casar(ID);
    }else if(tokenAtual()->type == MAIN) {
        nome = casar(MAIN);
    }else{
        erroSintatico("ID ou MAIN");
    }
    if(buscarTabela(nome->lexeme) != NULL) {
        erroDeclaracao(nome, ERRO_FUNCAO_REDEFINIDA);
    }
    abrirEscopo(nome->lexeme);
    return nome;
}

// FuncaoSeq → Funcao FuncaoSeq | ε
void funcaoseq(void){
    if(tokenAtual()->type == FUNCTION) {
        funcao();
        funcaoseq();
    }
}

// TipoRetornoFuncao → -> Type | ε   
// Devolve o tipo de retorno da função
DataTypes tiporetornofuncao(void){
    casar(ARROW);
    if(tokenAtual()->type == INT || tokenAtual()->type == FLOAT || tokenAtual()->type == CHAR) {
        return type();
    }else{
        erroSintatico("INT, FLOAT ou CHAR");
    }
    return DATA_ERROR;
}

// Bloco → { Sequencia }
Astnode *bloco(void){
    Token *abre = casar(LBRACE);
    Astnode *nobloco = novoNo(NODE_BLOCO, abre);
    sequencia(nobloco);
    if(tokenAtual()->type == RBRACE) {
        casar(RBRACE);
    }else{
        erroSintatico("LET, ID, IF, LBRACE, WHILE, PRINTLN, RETURN ou RBRACE");
    }
    return nobloco;
}

// Sequencia → Declaracao Sequencia | Comando Sequencia | ε
void sequencia(Astnode *nobloco){
    if(tokenAtual()->type == LET) {
        declaracao();   
        sequencia(nobloco);
    }else if(firstComando()) {
        Astnode *no = comando();
        adicionarFilho(nobloco, no);
        sequencia(nobloco);
    }
}

// Declaracao → let VarList : Type ;
void declaracao(void){
    Simbolo *primeira = NULL;
    casar(LET);
    if(tokenAtual()->type == ID) {
        primeira = varlist();
    }else{
        erroSintatico("ID");
    }
    casar(COLON);
    DataTypes tipo = DATA_ERROR;
    if(tokenAtual()->type == INT || tokenAtual()->type == FLOAT || tokenAtual()->type == CHAR) {
        tipo = type();
    }else{
        erroSintatico("INT, FLOAT ou CHAR");
    }

    // Preencher o tipo nas variaveis da lista
    Simbolo *s = primeira;
    while(s != NULL) {
        s->datatype = tipo;
        s = s->prox;
    }

    casar(SEMICOLON);
}

// VarList → ID VarList2
// Devolve o símbolo da primeira variável da lista.
Simbolo *varlist(void){
    Token *id = casar(ID);
    Simbolo *primeira = declararSimbolo(id, DATA_ERROR, 0, -1);
    if(tokenAtual()->type == COMMA) {
        varlist2();
    }
    return primeira;
}

// VarList2 → , ID VarList2 | ε
void varlist2(void){
    casar(COMMA);
    Token *id = casar(ID);
    declararSimbolo(id, DATA_ERROR, 0, -1);
    if(tokenAtual()->type == COMMA) {
        varlist2();
    }
}

// Comando → ID AtribuicaoOuChamada
//         | ComandoSe
//         | while Expr Bloco
//         | println ( FMT_STRING , ListaArgs ) ;
//         | return Expr ;
Astnode *comando(void){
    if(tokenAtual()->type == ID) {
        Token *id = casar(ID);
        Astnode *idnode = novoNoId(id);
        if(tokenAtual()->type == ASSIGN || tokenAtual()->type == LBRACKET) {
            return atribuicaoouchamada(idnode);
        }else{
            erroSintatico("ASSIGN ou LBRACKET");
        }
    }else if(tokenAtual()->type == IF || tokenAtual()->type == LBRACE) {
        return comandose();
    }else if(tokenAtual()->type == WHILE) {
        Token *tk = casar(WHILE);
        Astnode *noexpr = NULL;
        Astnode *nobloco = NULL;
        if(firstExpr()) {
            noexpr = expr();
        }else{
            erroSintatico(ESPERADO_EXPR);
        }
        if(tokenAtual()->type == LBRACE) {
            nobloco = bloco();
        }else{
            erroSintatico("LBRACE");
        }
        Astnode *nowhile = novoNo(NODE_WHILE, tk);
        adicionarFilho(nowhile, noexpr);
        adicionarFilho(nowhile, nobloco);
        return nowhile;
    }else if(tokenAtual()->type == PRINTLN) {
        casar(PRINTLN);
        inserirPrint();   // entra na tabela 
        casar(LBRACKET);
        Token *fmt = casar(FMT_STRING);
        Astnode *noprint = novoNo(NODE_PRINT, fmt);   // a string de formatação fica no nó
        casar(COMMA);
        if(firstArg()) {
            listaargs(noprint);
        }
        casar(RBRACKET);
        casar(SEMICOLON);
        return noprint;
    }else if(tokenAtual()->type == RETURN) {
        Token *tk = casar(RETURN);
        Astnode *noexpr = NULL;
        if(firstExpr()) {
            noexpr = expr();
        }else{
            erroSintatico(ESPERADO_EXPR);
        }
        casar(SEMICOLON);
        Astnode *no = novoNo(NODE_RETURN, tk);
        adicionarFilho(no, noexpr);
        return no;
    }else{
        erroSintatico("ID, IF, LBRACE, WHILE, PRINTLN ou RETURN");
    }
    return NULL;
}

// AtribuicaoOuChamada → = Expr ; | ( ListaArgs ) ;
Astnode *atribuicaoouchamada(Astnode *idnode){
    if(tokenAtual()->type == ASSIGN) {
        Token *tk = casar(ASSIGN);
        Astnode *noexpr = NULL;
        if(firstExpr()) {
            noexpr = expr();
        }else{
            erroSintatico(ESPERADO_EXPR);
        }
        casar(SEMICOLON);
        Astnode *noassign = novoNo(NODE_ASSIGN, tk);
        adicionarFilho(noassign, idnode);
        adicionarFilho(noassign, noexpr);
        return noassign;
    }else if(tokenAtual()->type == LBRACKET) {
        // Chamada de função: o ID era o nome de uma função, então o nó vira um CallNode
        idnode->node_type = NODE_CALL;
        registroAtual = registrarChamada(tabelaAtual, idnode->token);
        casar(LBRACKET);
        if(firstArg()) {
            listaargs(idnode);
        }
        casar(RBRACKET);
        registroAtual = NULL;   // fim da lista de argumentos desta chamada
        casar(SEMICOLON);
        return idnode;
    }else{
        erroSintatico("ASSIGN ou LBRACKET");
    }
    return NULL;
}

// ComandoSe → if Expr Bloco ComandoSenao | Bloco
Astnode *comandose(void){
    if(tokenAtual()->type == IF) {
        Token *tk = casar(IF);
        Astnode *noexpr = NULL;
        Astnode *nobloco = NULL;
        if(firstExpr()) {
            noexpr = expr();
        }else{
            erroSintatico(ESPERADO_EXPR);
        }
        if(tokenAtual()->type == LBRACE) {
            nobloco = bloco();
        }else{
            erroSintatico("LBRACE");
        }
        Astnode *noif = novoNo(NODE_IF, tk);
        adicionarFilho(noif, noexpr);
        adicionarFilho(noif, nobloco);
        if(tokenAtual()->type == ELSE) {
            return comandosenao(noif);
        }
        return noif;
    }else if(tokenAtual()->type == LBRACE) {
        return bloco();
    }else{
        erroSintatico("IF ou LBRACE");
    }
    return NULL;
}

// ComandoSenao → else ComandoSe | ε
Astnode *comandosenao(Astnode *noif){
    casar(ELSE);
    if(tokenAtual()->type == IF || tokenAtual()->type == LBRACE) {
        Astnode *no = comandose();
        adicionarFilho(noif, no);   // terceiro filho do IfNode: a parte falsa
    }else{
        erroSintatico("IF ou LBRACE");
    }
    return noif;
}

// Expr → Rel ExprOpc
Astnode *expr(void){
    Astnode *esq = rel();
    if(tokenAtual()->type == EQ || tokenAtual()->type == NE) {
        return expropc(esq);
    }
    return esq;
}

// ExprOpc → OpIgual Rel ExprOpc | ε
// Os operandos 'esq' e 'dir' são números ou outra expressão
Astnode *expropc(Astnode *esq){
    Token *operador = opigual();
    Astnode *dir = NULL;
    if(firstExpr()) {
        dir = rel();
    }else{
        erroSintatico(ESPERADO_EXPR);
    }
    Astnode *no = novoNoOperacao(NODE_RELOP, operador, esq, dir);
    if(tokenAtual()->type == EQ || tokenAtual()->type == NE) {
        return expropc(no);
    }
    return no;
}

// OpIgual → == | !=
// Devolve o token do operador
Token *opigual(void){
    if(tokenAtual()->type == EQ || tokenAtual()->type == NE) {
        return casar(tokenAtual()->type);
    }else{
        erroSintatico("EQ ou NE");
    }
    return NULL;
}

// Rel → Adicao RelOpc
Astnode *rel(void){
    Astnode *esq = adicao();
    if(tokenAtual()->type == LT || tokenAtual()->type == LE || tokenAtual()->type == GT || tokenAtual()->type == GE) {
        return relopc(esq);
    }
    return esq;
}

// RelOpc → OpRel Adicao RelOpc | ε
// 'esq' e 'dir' são números ou outras expressões
Astnode *relopc(Astnode *esq){
    Token *operador = oprel();
    Astnode *dir = NULL;
    if(firstExpr()) {
        dir = adicao();
    }else{
        erroSintatico(ESPERADO_EXPR);
    }
    Astnode *no = novoNoOperacao(NODE_RELOP, operador, esq, dir);
    if(tokenAtual()->type == LT || tokenAtual()->type == LE || tokenAtual()->type == GT || tokenAtual()->type == GE) {
        return relopc(no);
    }
    return no;
}

// OpRel → < | <= | > | >=
// Devolve o token do operador
Token *oprel(void){
    if(tokenAtual()->type == LT || tokenAtual()->type == LE || tokenAtual()->type == GT || tokenAtual()->type == GE) {
        return casar(tokenAtual()->type);
    }else{
        erroSintatico("LT, LE, GT ou GE");
    }
    return NULL;
}

// Adicao → Termo AdicaoOpc
Astnode *adicao(void){
    Astnode *esq = termo();
    if(tokenAtual()->type == PLUS || tokenAtual()->type == MINUS) {
        return adicaoopc(esq);
    }
    return esq;
}

// AdicaoOpc → OpAdicao Termo AdicaoOpc | ε
// Os operandos 'esq' e 'dir' são números ou outras operações
Astnode *adicaoopc(Astnode *esq){
    Token *operador = opadicao();
    Astnode *dir = NULL;
    if(firstExpr()) {
        dir = termo();
    }else{
        erroSintatico(ESPERADO_EXPR);
    }
    Astnode *no = novoNoOperacao(NODE_ARITOP, operador, esq, dir);
    if(tokenAtual()->type == PLUS || tokenAtual()->type == MINUS) {
        return adicaoopc(no);
    }
    return no;
}

// OpAdicao → + | -
// Devolve o token do operador
Token *opadicao(void){
    if(tokenAtual()->type == PLUS || tokenAtual()->type == MINUS) {
        return casar(tokenAtual()->type);
    }else{
        erroSintatico("PLUS ou MINUS");
    }
    return NULL;
}

// Termo → Fator TermoOpc
Astnode *termo(void){
    Astnode *esq = fator();
    if(tokenAtual()->type == MULT || tokenAtual()->type == DIV) {
        return termoopc(esq);
    }
    return esq;
}

// TermoOpc → OpMult Fator TermoOpc | ε
// 'esq' e 'dir' são números ou outras operações
Astnode *termoopc(Astnode *esq){
    Token *operador = opmult();
    Astnode *dir = NULL;
    if(firstExpr()) {
        dir = fator();
    }else{
        erroSintatico(ESPERADO_EXPR);
    }
    Astnode *no = novoNoOperacao(NODE_ARITOP, operador, esq, dir);
    if(tokenAtual()->type == MULT || tokenAtual()->type == DIV) {
        return termoopc(no);
    }
    return no;
}

// OpMult → * | /
// Devolve o token do operador
Token *opmult(void){
    if(tokenAtual()->type == MULT || tokenAtual()->type == DIV) {
        return casar(tokenAtual()->type);
    }else{
        erroSintatico("MULT ou DIV");
    }
    return NULL;
}

// Fator → ID ChamadaFuncao | INT_CONST | FLOAT_CONST | CHAR_LITERAL | ( Expr )
Astnode *fator(void){
    if(tokenAtual()->type == ID) {
        Token *id = casar(ID);
        if(tokenAtual()->type == LBRACKET) {
            return chamadafuncao(id);
        }
        return novoNoId(id);
    }else if(tokenAtual()->type == INT_CONST) {
        return novoNoConstante(casar(INT_CONST));
    }else if(tokenAtual()->type == FLOAT_CONST) {
        return novoNoConstante(casar(FLOAT_CONST));
    }else if(tokenAtual()->type == CHAR_LITERAL) {
        return novoNoConstante(casar(CHAR_LITERAL));
    }else if(tokenAtual()->type == LBRACKET) {
        casar(LBRACKET);
        Astnode *noexpr = NULL;
        if(firstExpr()) {
            noexpr = expr();
        }else{
            erroSintatico(ESPERADO_EXPR);
        }
        casar(RBRACKET);
        return noexpr;
    }else{
        erroSintatico(ESPERADO_EXPR);
    }
    return NULL;
}

// ChamadaFuncao → ( ListaArgs ) | ε
Astnode *chamadafuncao(Token *nome){
    FunctionRegister *anterior = registroAtual;
    registroAtual = registrarChamada(tabelaAtual, nome);
    Astnode *nocall = novoNo(NODE_CALL, nome);
    casar(LBRACKET);
    if(firstArg()) {
        listaargs(nocall);
    }
    casar(RBRACKET);
    registroAtual = anterior;   // terminou a lista de argumentos desta chamada
    return nocall;
}

// ListaArgs → Arg ListaArgs2 | ε
// 'pai' é o nó que recebe os argumentos como filhos (CallNode ou PrintNode)
void listaargs(Astnode *pai){
    adicionarFilho(pai, arg());
    if(tokenAtual()->type == COMMA) {
        listaargs2(pai);
    }
}

// ListaArgs2 → , Arg ListaArgs2 | ε
void listaargs2(Astnode *pai){
    casar(COMMA);
    if(firstArg()) {
        adicionarFilho(pai, arg());
    }else{
        erroSintatico(ESPERADO_ARG);
    }
    if(tokenAtual()->type == COMMA) {
        listaargs2(pai);
    }
}

// Arg → ID ChamadaFuncao | INT_CONST | FLOAT_CONST | CHAR_LITERAL
Astnode *arg(void){
    Token *t = tokenAtual();   // Lexema vai pro FunctionRegister
    Astnode *no = NULL;
    if(tokenAtual()->type == ID) {
        casar(ID);
        if(tokenAtual()->type == LBRACKET) {
            no = chamadafuncao(t);
        }else{
            no = novoNoId(t);
        }
    }else if(tokenAtual()->type == INT_CONST) {
        no = novoNoConstante(casar(INT_CONST));
    }else if(tokenAtual()->type == FLOAT_CONST) {
        no = novoNoConstante(casar(FLOAT_CONST));
    }else if(tokenAtual()->type == CHAR_LITERAL) {
        no = novoNoConstante(casar(CHAR_LITERAL));
    }else{
        erroSintatico(ESPERADO_ARG);
    }
    // Para o caso do println do funcitinRegister
    if(registroAtual != NULL) {
        adicionarArgumento(registroAtual, t);
    }
    return no;
}

/*
##########################################################
    ANALISE SEMÂNTICA
##########################################################
*/

/*
    No parser é verificado redeclaração de variável e função, 
     função chamada antes de ser definida e variável chamada como função
    
    Na ASA é verificado compatiblidade de tipos, variável não declarada e
     função usada como variável
*/

// Tipos de erro de compatibilidade.
typedef enum {
    ERRO_OPERANDOS,        // Para AritOp/RelOp
    ERRO_ATRIBUICAO,       // Para AssignNode
    ERRO_CONDICAO,         // Para IfNode/WhileNode
    ERRO_RETORNO,          // Para ReturnNode (Tipo diferente)
    ERRO_RETORNO_VOID,     // Para ReturnNode (função void)
    ERRO_NUM_ARGUMENTOS,   // Para CallNode (Quantidade de argumentos diferente)
    ERRO_ARGUMENTO,        // Para CallNode (Tipo diferente)
    ERRO_PRINT_VOID        // Para PrintNode
} ErroTipo;

// Função da ASA atual
static TabelaSimbolos *funcaoAtual = NULL;

// Grava o erro no arquivo de saída e encerra a compilação
static void encerrarComErroSemantico(const char *texto){
    FILE *arquivo = fopen("saida_erros_semanticos.txt", "w");
    if(arquivo) {
        fprintf(arquivo, "%s\n", texto);
        fclose(arquivo);
    }
    fprintf(stderr, "%s\nCompilação interrompida.\n", texto);
    exit(1);
}

// Erros de declaração/redeclaração e uso de identificadores
void erroDeclaracao(Token *token, ErroDeclaracao tipo){
    const char *mensagem;
    switch(tipo){
        case ERRO_JA_DECLARADA:
            mensagem = "variável já declarada"; 
            break;
        case ERRO_NAO_DECLARADA:
            mensagem = "variável não declarada"; 
            break;
        case ERRO_DECLARADA_COMO_FUNCAO:
            mensagem = "variável já declarada como função"; 
            break;
        case ERRO_FUNCAO_REDEFINIDA:
            mensagem = "função definida mais de uma vez"; 
            break;
        case ERRO_FUNCAO_NAO_DEFINIDA:
            mensagem = "função chamada antes de ser definida"; 
            break;
        case ERRO_VARIAVEL_CHAMADA:
            mensagem = "variável não pode ser chamada como função"; 
            break;
        default:
            mensagem = "erro de declaração"; 
            break;
    }

    char texto[512];
    snprintf(texto, sizeof(texto), "Erro semântico na linha %d: %s: '%s'",
             token->line, mensagem, token->lexeme);
    encerrarComErroSemantico(texto);
}

// Verificação de tipo
int compatibilidadeDeTipos(DataTypes a, DataTypes b){
    return a == b && a != DATA_ERROR && a != DATA_VOID;
}

// Quantidade de parâmetros de uma função
int contarParametros(TabelaSimbolos *t){
    int n = 0;
    for(Simbolo *s = t->simbolos; s != NULL; s = s->prox) {
        if(s->is_param) {
            n++;
        }
    }
    return n;
}

// Parâmetro na posição 'pos' (0 = primeiro)
Simbolo *buscarParametro(TabelaSimbolos *t, int pos){
    for(Simbolo *s = t->simbolos; s != NULL; s = s->prox) {
        if(s->is_param && s->pos_param == pos) {
            return s;
        }
    }
    return NULL;
}

// Erros de compatibilidade de tipos.
void erroTipos(Astnode *no, ErroTipo tipo, DataTypes esperado, DataTypes encontrado){
    char mensagem[384];
    const char *lexema = no->token->lexeme;

    switch(tipo){
        case ERRO_OPERANDOS:
            snprintf(mensagem, sizeof(mensagem), "operandos incompatíveis em '%s' (%s e %s)",
                     lexema, nomeDataType(esperado), nomeDataType(encontrado));
            break;
        case ERRO_ATRIBUICAO:
            snprintf(mensagem, sizeof(mensagem), "atribuição incompatível: '%s' é %s, mas a expressão é %s",
                     no->children[0]->token->lexeme, nomeDataType(esperado), nomeDataType(encontrado));
            break;
        case ERRO_CONDICAO:
            snprintf(mensagem, sizeof(mensagem), "a condição do '%s' deve ser %s, mas é %s",
                     lexema, nomeDataType(esperado), nomeDataType(encontrado));
            break;
        case ERRO_RETORNO:
            snprintf(mensagem, sizeof(mensagem), "retorno incompatível: a função '%s' retorna %s, mas a expressão é %s",
                     funcaoAtual->nomeFuncao, nomeDataType(esperado), nomeDataType(encontrado));
            break;
        case ERRO_RETORNO_VOID:
            snprintf(mensagem, sizeof(mensagem), "a função '%s' não tem tipo de retorno (void) e não pode retornar valor",
                     funcaoAtual->nomeFuncao);
            break;
        case ERRO_NUM_ARGUMENTOS:
            snprintf(mensagem, sizeof(mensagem), "a função '%s' espera %d argumento(s), mas recebeu %d",
                     lexema, contarParametros(buscarTabela(lexema)), no->num_children);
            break;
        case ERRO_ARGUMENTO:
            snprintf(mensagem, sizeof(mensagem), "argumento '%s' incompatível com o parâmetro (esperado %s, recebido %s)",
                     lexema, nomeDataType(esperado), nomeDataType(encontrado));
            break;
        case ERRO_PRINT_VOID:
            snprintf(mensagem, sizeof(mensagem), "argumento '%s' do println não tem valor (void)", lexema);
            break;
        default:
            snprintf(mensagem, sizeof(mensagem), "tipos incompatíveis");
            break;
    }

    char texto[512];
    snprintf(texto, sizeof(texto), "Erro semântico na linha %d: %s", no->token->line, mensagem);
    encerrarComErroSemantico(texto);
}

// Caminhamento na ASA para verificação de tipos, compatibilidade de tipos e redeclaração
DataTypes verificarNo(Astnode *no){
    switch(no->node_type){
        case NODE_FUNCTION:
            funcaoAtual = buscarTabela(no->token->lexeme);
            verificarNo(no->children[0]);
            break;

        case NODE_BLOCO:
            for(int i = 0; i < no->num_children; i++) {
                verificarNo(no->children[i]);
            }
            break;

        case NODE_INTCONST:
        case NODE_FLOATCONST:
        case NODE_CHARCONST:
            break;   // já tipados na construção da ASA

        case NODE_ID:
            if(no->simbolo == NULL) {
                erroDeclaracao(no->token, ERRO_NAO_DECLARADA);
            }
            if(no->simbolo->is_func) {
                erroDeclaracao(no->token, ERRO_DECLARADA_COMO_FUNCAO);
            }
            no->data_type = no->simbolo->datatype;
            break;

        case NODE_ARITOP: {
            DataTypes esq = verificarNo(no->children[0]);
            DataTypes dir = verificarNo(no->children[1]);
            if(!compatibilidadeDeTipos(esq, dir)) {
                erroTipos(no, ERRO_OPERANDOS, esq, dir);
            }
            no->data_type = esq;
            break;
        }

        case NODE_RELOP: {
            DataTypes esq = verificarNo(no->children[0]);
            DataTypes dir = verificarNo(no->children[1]);
            if(!compatibilidadeDeTipos(esq, dir)) {
                erroTipos(no, ERRO_OPERANDOS, esq, dir);
            }
            no->data_type = DATA_INT;
            break;
        }

        case NODE_ASSIGN: {
            DataTypes var = verificarNo(no->children[0]);
            DataTypes exp = verificarNo(no->children[1]);
            if(!compatibilidadeDeTipos(var, exp)) {
                erroTipos(no, ERRO_ATRIBUICAO, var, exp);
            }
            break;
        }

        case NODE_IF:
        case NODE_WHILE: {
            DataTypes cond = verificarNo(no->children[0]);
            if(!compatibilidadeDeTipos(DATA_INT, cond)) {
                erroTipos(no, ERRO_CONDICAO, DATA_INT, cond);
            }
            for(int i = 1; i < no->num_children; i++) {
                verificarNo(no->children[i]);
            }
            break;
        }

        case NODE_RETURN: {
            DataTypes exp = verificarNo(no->children[0]);
            if(funcaoAtual->ret_type == DATA_VOID) {
                erroTipos(no, ERRO_RETORNO_VOID, DATA_VOID, exp);
            }
            if(!compatibilidadeDeTipos(funcaoAtual->ret_type, exp)) {
                erroTipos(no, ERRO_RETORNO, funcaoAtual->ret_type, exp);
            }
            break;
        }

        case NODE_CALL: {
            TabelaSimbolos *chamada = buscarTabela(no->token->lexeme);
            int numParams = contarParametros(chamada);
            if(no->num_children != numParams) {
                erroTipos(no, ERRO_NUM_ARGUMENTOS, DATA_ERROR, DATA_ERROR);
            }
            for(int i = 0; i < numParams; i++) {
                DataTypes arg = verificarNo(no->children[i]);
                Simbolo *param = buscarParametro(chamada, i);
                if(!compatibilidadeDeTipos(param->datatype, arg)) {
                    erroTipos(no->children[i], ERRO_ARGUMENTO, param->datatype, arg);
                }
            }
            no->data_type = chamada->ret_type;
            break;
        }

        case NODE_PRINT:
            for(int i = 0; i < no->num_children; i++) {
                DataTypes arg = verificarNo(no->children[i]);
                if(arg == DATA_VOID || arg == DATA_ERROR) {
                    erroTipos(no->children[i], ERRO_PRINT_VOID, DATA_VOID, arg);
                }
            }
            break;
    }
    return no->data_type;
}

// Percorre a ASA de cada função, na ordem em que foram definidas
void analiseSemantica(void){
    EntradaAst *e = ast_global;
    while(e != NULL) {
        verificarNo(e->raiz);
        e = e->prox;
    }

    FILE *arquivo = fopen("saida_erros_semanticos.txt", "w");
    if(arquivo) {
        fprintf(arquivo, "Nenhum erro semântico encontrado.\n");
        fclose(arquivo);
    }
}
/*
##########################################################
    MAIN
##########################################################
*/

#define MAX_TOKENS 1000

int main(){
    FILE *file = fopen("teste.txt", "r");
    Token token;
 
    Token vetorTokens[MAX_TOKENS];
    int index = 0;
 
    // Analise Lexica
    FILE *arquivoTokens = fopen("saida_tokens.txt", "w");
    while((token = nextToken(file)).type != End_Of_File && index < MAX_TOKENS - 1) {
        vetorTokens[index++] = token;
        escreverToken(arquivoTokens, index - 1, &vetorTokens[index - 1]);
    }
    if (arquivoTokens) {
        fclose(arquivoTokens);
    }
 
    printf("Total de tokens: %d\n", index);
 
    if (token.type != End_Of_File) {
        fprintf(stderr, "Aviso: limite de %d tokens atingido, o restante do arquivo foi ignorado\n", MAX_TOKENS - 1);
    }
    vetorTokens[index++] = makeToken(End_Of_File, "");

    fclose(file);

    int numErrosLexicos = 0;
    for (int i = 0; i < index; i++) {
        if (vetorTokens[i].type == ERROR) {
            numErrosLexicos++;
        }
    }
    if (numErrosLexicos > 0) {
        fprintf(stderr, "Foram encontrados %d erro(s) léxico(s). Compilação interrompida.\n", numErrosLexicos);
        return 1;
    }
 
    // Análise sintática
    FILE *arquivoErros = fopen("saida_erros_sintaticos.txt", "w");
    iniciarParser(vetorTokens, index, arquivoErros);
    programa();


    if (arquivoErros) {
        fprintf(arquivoErros, "Nenhum erro sintático encontrado.\n");
        fclose(arquivoErros);
    }

    FILE *arquivoTabelas = fopen("saida_tabelas_simbolos.txt", "w");
    if (arquivoTabelas) {
        imprimirTabelas(arquivoTabelas);
        fclose(arquivoTabelas);
    }


    // Análise semântica (caminhamento nas ASAs). Para no primeiro erro.
    analiseSemantica();

    // A ASA é impressa depois da análise, já com o tipo de cada nó
    FILE *arquivoAsa = fopen("saida_asa.txt", "w");
    if (arquivoAsa) {
        imprimirAsts(arquivoAsa);
        fclose(arquivoAsa);
    }

    liberarAsts();
    liberarTabelas();
 
    return 0;
}

// Como compilar gcc -Wall -std=c11 Compilador.c -o compilador