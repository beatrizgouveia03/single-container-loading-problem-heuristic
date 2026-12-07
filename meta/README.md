# Container Loading Problem - GRASP

## Compilar

Requer compilador C++17 e CMake.

```bash
cmake -B build
cmake --build build
```

Sem CMake:

```bash
g++ -std=c++17 -O2 -o clp src/*.cpp
```

## Rodar

```bash
./build/clp <arquivo-de-instancias> <numero-do-problema|all> [opcoes]
```

Um problema:

```bash
./build/clp thpack1.txt 1
```

Todos os problemas do arquivo, salvando os resultados em CSV:

```bash
./build/clp thpack8.txt all --results resultados.csv
```

### Opções

| Opção            | Descrição                                    | Padrão |
|------------------|----------------------------------------------|--------|
| `--iterations N` | Iterações do GRASP                           | 100    |
| `--alpha A`      | Gulosidade (0 = guloso, 1 = aleatório)       | 0.1    |
| `--neighbours N` | Vizinhos por rodada da busca local           | 10     |
| `--seed S`       | Semente aleatória                            | 1      |
| `--time T`       | Limite de tempo por problema (segundos)      | -      |
| `--output ARQ`   | Salva as posições das caixas (um problema)   | -      |
| `--results ARQ`  | Salva um resumo por problema em CSV          | -      |
