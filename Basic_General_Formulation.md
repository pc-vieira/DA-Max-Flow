# Análise T2.2 — Formulação com Análise de Risco para 1 Reviewer

## Abordagem

A análise de risco para K = 1 tem como objetivo identificar vulnerabilidades individuais no processo de atribuição, ou seja, determinar quais os revisores cuja ausência ou indisponibilidade isolada impossibilita que o sistema satisfaça os requisitos mínimos de avaliação de todas as submissões.

A abordagem implementada consiste em iterar sobre o conjunto de todos os reviewers. Em cada iteração, remove-se temporariamente um único reviewer do grafo de fluxo (na prática, definindo a capacidade da sua aresta de ligação ao sumidouro como zero) e recalcula-se o fluxo máximo utilizando o algoritmo de Edmonds-Karp. Se o novo fluxo máximo for estritamente inferior à procura total exigida pelas submissões (calculada como N × MinReviewsPerSubmission), isso significa que a presença desse reviewer é estruturalmente obrigatória. O reviewer é então classificado como crítico e adicionado à lista de risco.

## Complexidade

Como a avaliação simula a remoção de cada reviewer individualmente, o algoritmo de fluxo máximo tem de ser executado M vezes, onde M é o número total de reviewers. Sabendo que uma única execução do algoritmo de Edmonds-Karp apresenta uma complexidade de O(V²E), a complexidade temporal total desta análise de risco é O(M × V²E), em que V = N + M + 2 e E = N + N×M + M.

## Exemplo Não-Trivial (K = 1)

**Input:** Fornecido nos ficheiros de configuração (ex: `non_trivial_1.csv` ou equivalente)

Neste cenário de teste, existem 2 submissões, cada uma a exigir um mínimo de 2 revisões (`MinReviewsPerSubmission` = 2), o que perfaz uma procura total de 4 revisões. Cada reviewer pode rever no máximo 1 submissão (`MaxReviewsPerReviewer` = 1). As compatibilidades são ditadas exclusivamente pelo domínio primário (`GenerateAssignments` = 1).

A distribuição dos domínios é a seguinte:
* **Domínio 1:** A submissão 1 ("Neural Architecture Search") pertence a este domínio. Existem 3 reviewers com especialidade neste domínio (IDs 1, 2 e 3).
* **Domínio 2:** A submissão 2 ("Zero-Knowledge Proofs") pertence a este domínio. Existem apenas 2 reviewers com especialidade neste domínio (IDs 4 e 5).

**Análise de risco K = 1:** No Domínio 1, a procura é de 2 revisões e a oferta é de 3 reviewers. O sistema possui redundância: se removermos o reviewer 1, 2 ou 3, ainda sobrarão 2 reviewers disponíveis para garantir as avaliações da Submissão 1. Nenhum destes elementos é, por si só, um ponto de falha.

Em contraste, no Domínio 2, a procura é de 2 revisões para uma oferta de exatamente 2 reviewers (IDs 4 e 5). A ausência de qualquer um destes dois elementos reduz a capacidade do grupo para 1, impossibilitando o cumprimento do requisito mínimo da Submissão 2.

Consequentemente, a ausência individual do reviewer 4 ou do reviewer 5 inviabiliza o fluxo máximo global.

**Output esperado:** `output_non_trivial_1.csv`

O algoritmo reflete esta exata limitação, processando com sucesso o fluxo total de 4 avaliações, mas identificando corretamente os elementos estruturais críticos na secção final do ficheiro:

`#Risk Analysis: 1`
`4, 5`

# Análise T2.3 — Formulação com Análise de Risco para K Reviewers (K > 1)

## Abordagem

Para valores de K superiores a 1, o problema consiste em determinar quais os conjuntos de K reviewers cuja ausência simultânea torna o processo de revisão inviável, ou seja, impede que todas as submissões recebam o número mínimo de avaliações exigido.

A abordagem proposta consiste em enumerar todos os subconjuntos de tamanho K do conjunto de reviewers e, para cada subconjunto, reconstruir o grafo de fluxo excluindo esses elementos e executar novamente o algoritmo de Edmonds-Karp. Se o fluxo máximo obtido for inferior à procura total (N × MinReviewsPerSubmission), o subconjunto é considerado crítico.

Alternativamente, para reduzir o custo computacional, pode ser aplicada uma análise do corte mínimo (min-cut) sobre o grafo original. Os reviewers que pertencem ao corte mínimo são aqueles cuja remoção afeta diretamente a viabilidade do fluxo. Esta abordagem permite identificar, de forma eficiente, os elementos estruturalmente mais vulneráveis sem enumerar todos os subconjuntos.

## Complexidade

O custo da abordagem de força bruta é O(C(M, K) × V²E), onde C(M, K) é o número de subconjuntos de tamanho K, M é o número total de reviewers, V = N + M + 2 e E = N + N×M + M. Para valores elevados de K ou M, este custo torna-se proibitivo. A abordagem baseada em min-cut tem complexidade O(V²E), equivalente a uma única execução de Edmonds-Karp.

## Exemplo Não-Trivial (K = 2)

**Input:** `non_trivial_2.csv`

O exemplo contém 2 submissões (domínio 1 e domínio 2), cada uma com MinReviewsPerSubmission = 2. Existem 3 reviewers no domínio 1 (IDs 1, 2, 3) e 3 reviewers no domínio 2 (IDs 4, 5, 6), cada um com MaxReviewsPerReviewer = 1.

**Análise de risco K = 1:** Cada grupo tem 3 reviewers para satisfazer uma procura de 2 revisões. A remoção de qualquer reviewer individual deixa sempre 2 elementos no grupo, mantendo o sistema viável. Nenhum reviewer é individualmente crítico.

**Análise de risco K = 2:** A remoção de quaisquer 2 reviewers do mesmo grupo reduz a capacidade disponível para 1, abaixo da procura de 2. Os pares críticos são: {1,2}, {1,3}, {2,3} (grupo domínio 1) e {4,5}, {4,6}, {5,6} (grupo domínio 2). Como todos os reviewers pertencem a pelo menos um par crítico, o output lista os 6 IDs.

Este exemplo demonstra que uma análise de risco K = 1 pode dar uma falsa sensação de segurança: o sistema aparenta ser robusto individualmente mas é vulnerável à ausência simultânea de dois elementos.

**Output esperado:** `output_non_trivial_2.csv`

---

# Análise T2.4 — Formulação Geral com Domínios Primários e Secundários

## Descrição do Problema

No caso geral, tanto as submissões como os reviewers podem ter um domínio secundário para além do primário. Uma submissão pode assim ser avaliada por um reviewer se existir compatibilidade em qualquer combinação dos seus domínios:

- Domínio primário da submissão ↔ Domínio primário do reviewer
- Domínio primário da submissão ↔ Domínio secundário do reviewer
- Domínio secundário da submissão ↔ Domínio primário do reviewer
- Domínio secundário da submissão ↔ Domínio secundário do reviewer

## Abordagem para Viabilidade

Se o objetivo é apenas determinar se existe uma atribuição válida (sem critérios de qualidade), a estrutura do grafo de fluxo mantém-se idêntica à formulação base. A única diferença está no número de arestas entre submissões e reviewers: no caso geral, um par (submissão i, reviewer j) gera uma aresta sempre que exista pelo menos uma combinação de domínios compatível. A capacidade desta aresta continua a ser 1.

A construção do grafo tem complexidade O(N × M), pois é necessário verificar até 4 combinações de domínios para cada par. A execução do Edmonds-Karp mantém a complexidade O(V²E), com V = N + M + 2 e E = N + N×M + M.

## Abordagem para Atribuição Ótima

Se se pretende uma atribuição que maximize a qualidade das correspondências — por exemplo, privilegiando correspondências primário-primário em detrimento de correspondências que envolvam domínios secundários — o problema deve ser formulado como um problema de fluxo de custo mínimo (Min-Cost Max-Flow).

Nesta formulação, as arestas entre submissões e reviewers recebem um custo que reflete a qualidade da correspondência:

| Tipo de correspondência | Custo |
|---|---|
| Primário ↔ Primário | 0 |
| Primário ↔ Secundário ou Secundário ↔ Primário | 1 |
| Secundário ↔ Secundário | 2 |

O objetivo passa a ser maximizar o fluxo total (garantindo viabilidade) e, entre todas as soluções viáveis, minimizar o custo total. Este problema pode ser resolvido pelo algoritmo de Successive Shortest Paths, que aplica iterativamente o caminho de custo mínimo no grafo residual usando Bellman-Ford ou SPFA.

## Complexidade

A construção do grafo tem custo O(N × M). A resolução por Min-Cost Max-Flow com SPFA tem complexidade O(F × V × E), onde F é o valor do fluxo máximo. No pior caso, F = N × MinReviewsPerSubmission, pelo que a complexidade total é O(N × MinReviews × V × E). Para instâncias grandes com muitos domínios secundários, este custo é significativamente superior ao da formulação base.