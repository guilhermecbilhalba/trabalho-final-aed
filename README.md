CENTRAL DE DESPACHO

COMPILAR E EXECUTAR

Para compilar, execute:
make

Para iniciar o programa:
./central

O programa mostra opções numeradas. Escolha uma área e depois a ação desejada.
Quando necessário, ele pedirá os dados, como UC, tipo e nome.

Para gerar dados fictícios e carregar uma demonstração pelo menu, execute:
./gerador 1000 100 > dados.txt
./central dados.txt

ESTRUTURAS USADAS

Instalações — árvore AVL
Mantém as instalações ordenadas pela UC e balanceia a árvore a cada inserção e
remoção. Busca, cadastro e remoção ficam em tempo O(log n). As consultas que
listam ou contam instalações percorrem a árvore em O(n).

Chamados — filas por urgência
Há uma fila FIFO para cada nível de urgência. Consultar o próximo chamado usa
o início da fila mais urgente. Inserir no fim preserva a ordem de chegada em
caso de empate.

Equipes — lista encadeada simples
Como o cadastro de equipes é pequeno, a busca pelo nome percorre a lista. Para
despachar, a lista é percorrida e escolhe-se a equipe livre adequada com o menor
número de ordem de disponibilidade. Isso mantém a preferência de quem está
livre há mais tempo, sem uma estrutura auxiliar de equipes disponíveis.

Histórico — duas pilhas encadeadas
O histórico principal recebe cada chamado encerrado no topo. A segunda pilha é
usada para inverter temporariamente a ordem e exibir os registros do mais antigo
ao mais novo, em páginas de cinco. As duas pilhas são instâncias do mesmo tipo.
No conjunto, o projeto usa quatro tipos diferentes: AVL, fila, lista encadeada e
pilha.

Os nós das entidades são reaproveitados ao mudar de estrutura. O chamado
despachado sai da fila e fica associado à equipe; ao terminar, o mesmo nó vai
para o histórico.

DECISÕES DO PROJETO

Chamado de fio caído requer equipe de linha viva. Os demais tipos requerem
equipe de rede.

O despacho percorre os chamados por urgência e atende o primeiro que tenha uma
equipe compatível disponível. Chamados sem equipe compatível permanecem na fila,
com a instalação ainda sem energia, para uma tentativa posterior.

Uma UC pode ter apenas um chamado ativo.

Se uma ligação de fio caído chegar enquanto há outro chamado aberto para a mesma
UC, o chamado existente passa para urgência 1 e vai ao fim dessa fila. Se já
estiver em atendimento, o sistema informa que a solicitação já foi aberta.

Só chamados abertos podem ser cancelados.

Instalações com chamado ativo não podem ser removidas.

Atualizar o tipo de uma instalação não altera a urgência de um chamado já
aberto.

O histórico segue a ordem em que os chamados são encerrados.

DÚVIDAS LEVADAS AO PROFESSOR

Não levei dúvidas ao professor sobre este trabalho.
