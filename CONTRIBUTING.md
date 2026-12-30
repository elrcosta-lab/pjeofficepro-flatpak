# Como contribuir

## Antes de qualquer coisa

Leia [docs/arquitetura.md](docs/arquitetura.md). A maior parte do que parece
estranho neste repositório — um shim em C de trinta linhas, um `preparar.sh` por
extensão, um driver que não vem no pacote — está explicada lá, com o motivo.

## Construir e testar

```sh
make deps        # runtime, SDK e a extensão openjdk11
make install     # constrói e instala para o seu usuário
make verificar   # confere o pacote instalado
```

`make verificar` roda `tests/verificar.sh`, que confere o pacote dos dois lados
do sandbox. **Rode antes de abrir um PR**, e leia o que ele diz: as verificações
foram escritas para poder falhar de verdade, e cada uma já pegou um erro real
durante o desenvolvimento.

Para mexer nos scripts de shell:

```sh
shellcheck src/*.sh drivers/*.sh tests/*.sh packaging/*.sh
```

O CI roda as duas coisas, mais uma construção completa do Flatpak.

O `shellcheck` do runner pode ser mais novo que o seu e reprovar o que passou
na sua máquina — já aconteceu. Ele imprime a própria versão no log; se as duas
divergirem, é por isso. Rodar com `-S style` localmente antecipa a maioria.

## O que este projeto aceita

- Correções no empacotamento: permissões, caminhos, integração com o desktop.
- Extensões para drivers de token que ainda não têm uma.
- Documentação de token que funcionou ou não funcionou, com o modelo do token e
  o que apareceu na tela.

## O que este projeto não aceita

- **Binário proprietário commitado.** Nem o assinador, nem driver de token, nem
  parte deles. Um manifesto que baixa da URL do fabricante com `sha256` fixo, na
  máquina de quem constrói, é a única forma.
- Mudança que dependa de contêiner para funcionar. O objetivo é o assinador
  inteiro no Flatpak; a distrobox é o caminho alternativo, não o padrão.

## Escrever uma extensão de driver

A convenção está em [drivers/README.md](drivers/README.md). Copie o manifesto do
SafeSign, que é o mais simples, e mantenha a verificação de dependências que ele
faz no fim: uma biblioteca instalada que o carregador não resolve é
indistinguível de driver ausente até a hora de assinar, com o token na mão.

## Verificações precisam poder falhar

Uma guarda que passa sempre é pior que nenhuma, porque dá confiança falsa.
Compare com um piso absoluto, não com outra contagem tirada da mesma fonte —
`[ "$(conta_a)" -eq "$(conta_b)" ]` passa com `0 -eq 0`. E prefira o teste
funcional ao estrutural: o runtime do Flatpak não tem `binutils`, então conferir
um símbolo com `nm` passa no build e falha sempre em execução.

## Commits

Conventional commits (`feat:`, `fix:`, `docs:`, `refactor:`). A mensagem
explica **por que**, não o que o diff já mostra. Um commit por mudança lógica.

## Soltar uma release

```sh
bin/release 0.2.0
```

O script confere que a árvore está limpa, que o `CHANGELOG.md` tem a seção da
versão, atualiza `VERSAO`, commita, cria a tag `v0.2.0` e mostra o `git push` a
ser rodado. O workflow de release faz o resto quando a tag chega ao GitHub.

O `CHANGELOG.md` segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/):
a seção da versão é extraída literalmente para o corpo do GitHub Release, então
escreva-a pensando em quem vai ler ali para decidir se atualiza.
