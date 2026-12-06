# Compilador — Linguagem P

Trabalho prático da disciplina **Compiladores** — Universidade Federal de São João del-Rei (UFSJ)

Implementação, em **C**, de um compilador: análise léxica, análise sintática, tabelas de símbolos, Árvores de Sintaxe Abstrata (ASAs) e análise semântica.

**Autor(es):** Rafael Nogueira Arruda

---

## Sumário

1. [Estrutura do repositório](#estrutura-do-repositório)
2. [Dependências](#dependências)
3. [Instalação no EndeavourOS](#instalação-no-endeavouros)
4. [Compilação](#compilação)
5. [Execução e arquivos de saída](#execução-e-arquivos-de-saída)
6. [Checklist do trabalho](#checklist-do-trabalho)
7. [Fases do compilador](#fases-do-compilador)
8. [Decisões de projeto](#decisões-de-projeto)
9. [Teste: `teste.txt`](#teste-testetxt)

---

## Estrutura do repositório

| Arquivo | Conteúdo |
|---|---|
| `Compilador.c` | Código-fonte completo do compilador (todas as fases em um único arquivo) |
| `teste.txt` | Código-fonte em P usado como entrada |
| `saida_tokens.txt` | Saída da análise léxica para o `teste.txt` |
| `saida_erros_sintaticos.txt` | Saída da análise sintática para o `teste.txt` |
| `saida_tabelas_simbolos.txt` | Tabelas de símbolos geradas para o `teste.txt` |
| `saida_asa.txt` | ASAs geradas para o `teste.txt` |
| `saida_erros_semanticos.txt` | Saída da análise semântica para o `teste.txt` |
| `compilador` | Executável já compilado |

O `Compilador.c` é dividido nas seções abaixo, na ordem em que aparecem no arquivo:

| Seção | Conteúdo |
|---|---|
| `ANALISADOR LÉXICO` | Tokens(`nextToken` e funções `ler...`) e escrita do vetor de tokens |
| `TABELA DE SÍMBOLOS` | Tipos internos, `Simbolo`, `TabelaSimbolos`, `FunctionRegister` e impressão das tabelas |
| `ÁRVORE DE SINTAXE ABSTRATA (ASA)` | Tipos de nós, `Astnode`, criação, impressão e liberação das ASAs |
| `ANALISADOR SINTÁTICO + ASA + TABELA DE SÍMBOLOS` | Parser de descida recursiva, que constrói as tabelas e as ASAs |
| `ANALISE SEMÂNTICA` | Funções de erro, compatibilidade de tipos e caminhamento nas ASAs |
| `MAIN` | Integração das fases e geração dos arquivos de saída |

---

## Dependências

- **gcc** (padrão C11).
- **Somente a biblioteca padrão do C** (`stdio.h`, `string.h`, `ctype.h`, `stdlib.h`, `stdarg.h`). Não há bibliotecas externas.

---

## Instalação no EndeavourOS

O EndeavourOS é baseado no Arch Linux; o gcc é instalado pelo `pacman`:

```bash
sudo pacman -Syu --needed gcc
gcc --version        # confere a instalação
```

Depois, clone o repositório (ou extraia o `.zip` da entrega) e entre na pasta:

```bash
git clone <url-do-repositório>
cd Compilador
```

---

## Compilação

Na pasta do projeto:

```bash
gcc -Wall -std=c11 Compilador.c -o compilador
```

---

## Execução e arquivos de saída

1. Escreva o código-fonte em P no arquivo **`teste.txt`**, na mesma pasta do executável.
2. Execute:

```bash
./compilador
```

O terminal mostra a quantidade de tokens reconhecidos e, se houver, a mensagem do erro que interrompeu a compilação. Cada fase grava sua saída em um arquivo próprio:

| Arquivo | Fase | Conteúdo |
|---|---|---|
| `saida_tokens.txt` | Léxica | Vetor de tokens na ordem de reconhecimento (índice, linha, tipo e lexema). Os erros léxicos aparecem como tokens `ERROR`, com a descrição do erro no lugar do lexema. |
| `saida_erros_sintaticos.txt` | Sintática | O erro sintático encontrado ou `Nenhum erro sintático encontrado.` |
| `saida_tabelas_simbolos.txt` | Tabela de símbolos | A tabela de cada função: `ret_type`, símbolos com todos os atributos e os `FunctionRegister` das chamadas. |
| `saida_asa.txt` | ASA | A ASA de cada função, com indentação por nível e o tipo determinado de cada nó de expressão. |
| `saida_erros_semanticos.txt` | Semântica | O erro semântico encontrado ou `Nenhum erro semântico encontrado.` |

Como o compilador **para no primeiro erro**, as saídas das fases seguintes não são geradas naquela execução:

| Onde a compilação parou | Arquivos gerados |
|---|---|
| Sem erros | Todos os cinco |
| Erro léxico | `saida_tokens.txt` |
| Erro sintático | `saida_tokens.txt`, `saida_erros_sintaticos.txt` |
| Erro semântico detectado durante o parse | `saida_tokens.txt`, `saida_erros_semanticos.txt` |
| Erro semântico detectado no caminhamento da ASA | `saida_tokens.txt`, `saida_erros_sintaticos.txt`, `saida_tabelas_simbolos.txt`, `saida_erros_semanticos.txt` |

> **Observação:** arquivos de saída de uma execução anterior não são apagados.

---

## Checklist do trabalho

Itens da seção 18 do enunciado e como cada um foi atendido.

| Item | Status | Onde / como |
|---|---|---|
| O programa lê um arquivo de código-fonte em linguagem P. | ✅ | `main` lê o arquivo `teste.txt`. |
| O analisador léxico reconhece todos os tokens especificados. | ✅ | `TokenType` contém os 35 tokens da especificação (mais `End_Of_File` e `ERROR`); reconhecidos por `nextToken`. |
| Existe um AFD utilizado pelo analisador léxico. | ✅ | O AFD é implementado por `nextToken` e pelas funções `ler...` |
| Cada token registra lexema, tipo e número da linha. | ✅ | `struct Token { type; lexeme; line; }`. |
| Os erros léxicos são registrados. | ✅ | Tokens `ERROR` com a descrição do erro em `saida_tokens.txt`; caracteres inválidos também são informados no terminal. |
| O vetor de tokens é passado ao analisador sintático. | ✅ | `iniciarParser(vetorTokens, ...)` na `main`. |
| A gramática da linguagem P está implementada. | ✅ | Descida recursiva: uma função para cada não terminal da gramática. |
| Os erros sintáticos são registrados. | ✅ | `erroSintatico` grava em `saida_erros_sintaticos.txt` (para no primeiro erro). |
| Existe uma tabela de símbolos para cada função. | ✅ | `nomefuncao` chama `abrirEscopo`, que cria a tabela da função e a coloca em `listaTabelas`. |
| A tabela contém os atributos obrigatórios. | ✅ | `Simbolo`: `name`, `datatype`, `is_param`, `pos_param`, `call_refs`. |
| Parâmetros possuem a posição correta em `pos_param`. | ✅ | `listaparams` (posição 0) e `listaparams2` (posição incrementada); variáveis locais usam `-1`. |
| O tipo de retorno é armazenado em `ret_type`. | ✅ | `TabelaSimbolos.ret_type`; `void` quando a função não tem `-> Type`. |
| Chamadas de função possuem `FunctionRegister`. | ✅ | `registrarChamada` cria o registro (`name`, `num_args`, `args`) e liga o símbolo da função por `call_refs`. |
| Existe uma ASA para cada função. | ✅ | `ast_global`: lista com o `FunctionNode` de cada função. |
| Todos os tipos de nós obrigatórios foram implementados. | ✅ | `NodeType`: os 14 tipos da seção 8.1. |
| A relação pai/filho dos nós está correta. | ✅ | Ver [ASA](#árvore-de-sintaxe-abstrata-asa). |
| A ASA é construída durante a análise sintática. | ✅ | Os nós são criados nas funções do parser, seguindo as regras da seção 9. |
| Variáveis redeclaradas são detectadas. | ✅ | `declararSimbolo`, durante o parse. |
| Variáveis não declaradas são detectadas. | ✅ | `verificarNo` (`IdNode`), no caminhamento da ASA. |
| A compatibilidade de tipos é verificada. | ✅ | `compatibilidadeDeTipos` aplicada em todas as expressões e comandos. |
| A verificação de tipos utiliza o caminhamento da ASA. | ✅ | `analiseSemantica` → `verificarNo`, percurso em pós-ordem. |
| A ASA é impressa de maneira clara e estruturada. | ✅ | `saida_asa.txt`: um nó por linha, filhos indentados abaixo do pai. |
| Foram incluídos testes e suas respectivas entradas e saídas. | ✅ | `teste.txt` e os arquivos `saida_*.txt` |
| Foram fornecidas as bibliotecas e dependências. | ✅ | Somente a biblioteca padrão do C e o gcc |
| Foram fornecidas instruções de instalação e execução no EndeavourOS. | ✅ | Ver [Instalação](#instalação-no-endeavouros), [Compilação](#compilação) e [Execução](#execução-e-arquivos-de-saída). |

---

## Fases do compilador

```
Código-fonte (teste.txt) → Análise léxica → Vetor de tokens
→ Análise sintática → ASA + Tabela de símbolos
→ Análise semântica (caminhamento nas ASAs)
```

### Análise léxica

`nextToken` lê o arquivo caractere por caractere e devolve o próximo token. Cada `Token` guarda o **tipo**, o **lexema** e a **linha**. A `main` monta o vetor de tokens na ordem de reconhecimento, escreve cada token em `saida_tokens.txt` (`escreverToken`) e acrescenta um token `End_Of_File` no final. Se houver algum token `ERROR`, a compilação é interrompida antes do parser.

### Análise sintática

Parser de **descida recursiva** que segue a gramática da seção 5: cada não terminal (`Programa`, `Funcao`, `Bloco`, `Sequencia`, `Comando`, `Expr`, `Rel`, `Adicao`, `Termo`, `Fator`, ...) tem uma função de mesmo nome. A escolha da produção é feita pelo token atual, usando os conjuntos First (`firstComando`, `firstExpr`, `firstArg`). A função `casar` consome o token esperado ou chama `erroSintatico`. A precedência dos operadores (seção 3.10) vem da própria estrutura da gramática.

Durante o parse são construídas as **tabelas de símbolos** e as **ASAs**.

### Tabela de símbolos

Uma tabela por função, criada quando o parser encontra a declaração da função:

| Estrutura | Campos |
|---|---|
| `TabelaSimbolos` | `nomeFuncao`, `ret_type`, lista de símbolos, lista de chamadas (`FunctionRegister`) |
| `Simbolo` | `name`, `datatype`, `is_param`, `pos_param` (`-1` para variáveis locais), `call_refs`, `num_refs` e `is_func` (indica se a entrada é de uma função chamada) |
| `FunctionRegister` | `name`, `line`, `num_args`, `args` (lexema de cada argumento) |

Os tipos internos (`DataTypes`) são `DATA_INT`, `DATA_FLOAT`, `DATA_CHAR`, `DATA_VOID` e `DATA_ERROR`, separados dos tokens da linguagem. As constantes são mapeadas como na seção 7.5: `INT_CONST` → int, `FLOAT_CONST` → float, `CHAR_LITERAL` → char. O `println` entra na tabela da função com tipo `void`, como no exemplo da seção 7.6.

### Árvore de Sintaxe Abstrata (ASA)

O nó (`Astnode`) guarda `node_type`, `children`, `num_children`, `data_type` (preenchido pela análise semântica) e `op`, além do token de origem. As ASAs ficam em `ast_global`, uma para cada função.

| Nó | Filhos |
|---|---|
| `FunctionNode` | um `Bloco` |
| `Bloco` | os comandos do bloco, em ordem |
| `RelOp`, `AritOp` | operando da esquerda e operando da direita |
| `AssignNode` | `IdNode` (lado esquerdo) e expressão (lado direito) |
| `IfNode` | condição, parte verdadeira e, se houver `else`, parte falsa |
| `WhileNode` | condição e parte verdadeira |
| `PrintNode` | os argumentos (a string de formatação fica guardada no nó) |
| `ReturnNode` | a expressão de retorno |
| `CallNode` | os argumentos da chamada (zero ou mais) |
| `IdNode`, `IntconstNode`, `FloatconstNode`, `CharconstNode` | nós folha |

### Análise semântica

As verificações são feitas em dois momentos:

| Quando | Verificação |
|---|---|
| Durante o parse, na inserção na tabela de símbolos | Variável ou parâmetro redeclarado; nome de função chamada redeclarado como variável; função definida mais de uma vez; função chamada antes de ser definida; variável chamada como função |
| No caminhamento das ASAs (`verificarNo`), após o parse | Variável não declarada (inclusive uso antes da declaração); função usada como variável; compatibilidade de tipos em todas as expressões e comandos |

Para detectar o uso antes da declaração, cada `IdNode` é ligado, no momento do parse, ao símbolo visível naquele ponto do código. O caminhamento é feito em **pós-ordem**: os filhos são verificados primeiro, e então a regra do nó define seu `data_type`.

As regras de compatibilidade seguem a seção 10.2: **int só com int, float só com float, char só com char**; `void` nunca é compatível.

| Nó | Regra | Tipo do nó |
|---|---|---|
| Constantes | — | int, float ou char |
| `IdNode` | precisa ser variável declarada antes do uso | tipo da variável |
| `AritOp` | operandos do mesmo tipo | tipo dos operandos |
| `RelOp` | operandos do mesmo tipo | int |
| `AssignNode` | variável e expressão do mesmo tipo | — |
| `IfNode`, `WhileNode` | condição do tipo int | — |
| `ReturnNode` | expressão do mesmo tipo do `ret_type`; função `void` não retorna valor | — |
| `CallNode` | mesmo número de argumentos e parâmetros; cada argumento do tipo do parâmetro correspondente | `ret_type` da função chamada |
| `PrintNode` | cada argumento deve ter valor (não pode ser `void`) | — |

Os erros são gerados por duas funções: `erroDeclaracao` (declaração e uso de identificadores) e `erroTipos` (compatibilidade de tipos). Elas gravam a mensagem, com a linha do erro, em `saida_erros_semanticos.txt`. Exemplos:

```
Erro semântico na linha 1: variável já declarada: 'x'
Erro semântico na linha 1: variável não declarada: 'y'
Erro semântico na linha 5: operandos incompatíveis em '+' (int e float)
Erro semântico na linha 1: atribuição incompatível: 'x' é int, mas a expressão é float
```

---

## Decisões de projeto

1. **O compilador para no primeiro erro.**
   - **Léxico:** o arquivo é lido até o fim, e todos os erros léxicos ficam registrados em `saida_tokens.txt`. Se houver algum, a compilação não segue para o parser.
   - **Sintático:** a compilação é interrompida no primeiro erro sintático.
   - **Semântico:** a compilação é interrompida no primeiro erro semântico.
2. **Chamar uma função definida mais abaixo no código é erro.** Uma função só pode ser chamada depois de definida (mensagem: `função chamada antes de ser definida`). A recursão é permitida, porque a tabela da função já existe quando o corpo dela é analisado.
3. **`RelOp` resulta em int.** A linguagem P não tem tipo booleano (os tipos são apenas int, float e char — seções 3.2 e 7.4), então o resultado de uma comparação é int, como em C. Por consequência, a condição de `if` e `while` deve ser do tipo int.

---

## Teste: `teste.txt`

Utiliza: declaração de função com parâmetros e tipo de retorno, declaração de várias variáveis em um `let`, atribuição, `if` com operador relacional, `return`, constantes inteiras, chamada de função como argumento do `println`, `FunctionRegister` e `call_refs`.

### Entrada

```
fn maior(a: int, b: int, c: int) -> int {
    let m: int;
    m = a;
    if b > m {
        m = b;
    }
    return c;
}

fn main() {
    let x, y, z: int;
    x = 10;
    y = 20;
    z = 30;
    println("{}", maior(x,y,z));
}
```

### Terminal

```
$ ./compilador
Total de tokens: 82
```

### `saida_tokens.txt`

<details>
<summary>Mostrar os 82 tokens</summary>

```
indice  linha  tipo           lexema
0       1      FUNCTION       fn
1       1      ID             maior
2       1      LBRACKET       (
3       1      ID             a
4       1      COLON          :
5       1      INT            int
6       1      COMMA          ,
7       1      ID             b
8       1      COLON          :
9       1      INT            int
10      1      COMMA          ,
11      1      ID             c
12      1      COLON          :
13      1      INT            int
14      1      RBRACKET       )
15      1      ARROW          ->
16      1      INT            int
17      1      LBRACE         {
18      2      LET            let
19      2      ID             m
20      2      COLON          :
21      2      INT            int
22      2      SEMICOLON      ;
23      3      ID             m
24      3      ASSIGN         =
25      3      ID             a
26      3      SEMICOLON      ;
27      4      IF             if
28      4      ID             b
29      4      GT             >
30      4      ID             m
31      4      LBRACE         {
32      5      ID             m
33      5      ASSIGN         =
34      5      ID             b
35      5      SEMICOLON      ;
36      6      RBRACE         }
37      7      RETURN         return
38      7      ID             c
39      7      SEMICOLON      ;
40      8      RBRACE         }
41      10     FUNCTION       fn
42      10     MAIN           main
43      10     LBRACKET       (
44      10     RBRACKET       )
45      10     LBRACE         {
46      11     LET            let
47      11     ID             x
48      11     COMMA          ,
49      11     ID             y
50      11     COMMA          ,
51      11     ID             z
52      11     COLON          :
53      11     INT            int
54      11     SEMICOLON      ;
55      12     ID             x
56      12     ASSIGN         =
57      12     INT_CONST      10
58      12     SEMICOLON      ;
59      13     ID             y
60      13     ASSIGN         =
61      13     INT_CONST      20
62      13     SEMICOLON      ;
63      14     ID             z
64      14     ASSIGN         =
65      14     INT_CONST      30
66      14     SEMICOLON      ;
67      15     PRINTLN        println
68      15     LBRACKET       (
69      15     FMT_STRING     {}
70      15     COMMA          ,
71      15     ID             maior
72      15     LBRACKET       (
73      15     ID             x
74      15     COMMA          ,
75      15     ID             y
76      15     COMMA          ,
77      15     ID             z
78      15     RBRACKET       )
79      15     RBRACKET       )
80      15     SEMICOLON      ;
81      16     RBRACE         }
```

</details>

### `saida_erros_sintaticos.txt`

```
Nenhum erro sintático encontrado.
```

### `saida_tabelas_simbolos.txt`

```
==================================================================
Tabela de símbolos da função: maior
ret_type(maior) = int
------------------------------------------------------------------
chave        name         datatype  is_param  pos_param  call_refs
a            a            int       true      0          NULL
b            b            int       true      1          NULL
c            c            int       true      2          NULL
m            m            int       false     -1         NULL

FunctionRegister das chamadas feitas em maior:
  (nenhuma chamada)

==================================================================
Tabela de símbolos da função: main
ret_type(main) = void
------------------------------------------------------------------
chave        name         datatype  is_param  pos_param  call_refs
x            x            int       false     -1         NULL
y            y            int       false     -1         NULL
z            z            int       false     -1         NULL
println      println      void      false     -1         NULL
maior        maior        int       false     -1         FunctionRegister #1

FunctionRegister das chamadas feitas em main:
  #1  name = maior | num_args = 3 | args = [x, y, z]
```

### `saida_asa.txt`

```
==================================================================
ASA da função: maior
------------------------------------------------------------------
FunctionNode (maior)
    Bloco
        AssignNode
            IdNode (m) [tipo: int]
            IdNode (a) [tipo: int]
        IfNode
            RelOp (op: >) [tipo: int]
                IdNode (b) [tipo: int]
                IdNode (m) [tipo: int]
            Bloco
                AssignNode
                    IdNode (m) [tipo: int]
                    IdNode (b) [tipo: int]
        ReturnNode
            IdNode (c) [tipo: int]

==================================================================
ASA da função: main
------------------------------------------------------------------
FunctionNode (main)
    Bloco
        AssignNode
            IdNode (x) [tipo: int]
            IntconstNode (10) [tipo: int]
        AssignNode
            IdNode (y) [tipo: int]
            IntconstNode (20) [tipo: int]
        AssignNode
            IdNode (z) [tipo: int]
            IntconstNode (30) [tipo: int]
        PrintNode ("{}")
            CallNode (maior) [tipo: int]
                IdNode (x) [tipo: int]
                IdNode (y) [tipo: int]
                IdNode (z) [tipo: int]
```

### `saida_erros_semanticos.txt`

```
Nenhum erro semântico encontrado.
```
