# Arquitetura e decisões

Este documento é para quem vai mexer no projeto. Se você só quer instalar e
assinar, o [README](../README.md) basta.

## O que torna o empacotamento possível

O PJeOffice não é um plugin de navegador: é um **serviço local**. Ao ser
iniciado, escuta em `127.0.0.1:8800` (HTTP) e `127.0.0.1:8801` (HTTPS), e as
páginas do PJe conversam com esse endereço na hora de assinar. A lista de
origens que ele aceita está embutida no próprio `.jar`, em `preflight.list`:
`https://*.jus.br`, `https://*.mp.br`, `https://*.gov.br`, `https://*.def.br`.

Um sandbox Flatpak com `--share=network` usa a pilha de rede do host. Então o
servidor fica visível para qualquer navegador da máquina, inclusive navegadores
que estejam eles próprios em Flatpak, que enxergam `127.0.0.1` pelo mesmo
motivo. Não é preciso ponte nenhuma — e é isso que separa este projeto de uma
solução baseada em contêiner.

## Java 11, e por que a versão importa

O PJeOffice Pro 2.5.16u exige Java 11; o `.deb` de referência depende de
`zulu-11`. Vem da extensão `openjdk11` do SDK do freedesktop, instalada em
`/app/jre` pelo `install.sh` da própria extensão.

O `.jar` foi construído com JDK 8 (`Build-Jdk: 1.8.0_382` no manifesto) e roda
em 11. Subir a versão do Java não foi testado e não há motivo para arriscar.

## A camada PKCS#11

Esta é a parte difícil, e a que mais custou a resolver.

### O bloqueio

O `signer4j`, a biblioteca de assinatura que o PJeOffice usa, descobre driver
por duas estratégias. Ambas ficam visíveis decompilando o `.jar`:

- `ForLinuxStrategy` varre uma lista fixa de nomes de arquivo sob `/usr/lib/`,
  `/usr/local/lib/`, `/usr/lib/pkcs11/` e `/usr/local/lib/pkcs11/`;
- `EnvironmentStrategy` lê a variável `PKCS11_DRIVER` como **diretório** e
  carrega dali um arquivo chamado `pkcs11.so`.

Dentro do sandbox a primeira é inútil: esses caminhos pertencem ao runtime, são
somente leitura, e `/usr/local` **nem existe**. Não há onde colocar um driver.

### A saída

`PKCS11_DRIVER=/app/lib/pkcs11`, com `pkcs11.so` repassando ao `p11-kit-proxy`
do runtime. O p11-kit responde por quantos módulos estiverem registrados em
`/etc/pkcs11/modules` — que **é gravável dentro do sandbox**, por ser um tmpfs
recriado a cada execução. Um caminho, N drivers.

O lançador (`src/pjeoffice-pro.sh`) popula esse diretório no início de toda
execução, a partir dos módulos que vieram no pacote e das extensões de driver
instaladas.

### Por que um shim em C, e não um symlink

`DriverSetup.create()` faz `library.toRealPath()` antes de o caminho ser gravado
em `~/.pjeoffice-pro/pjeoffice-pro.config`. Com um symlink para o proxy, o que
fica gravado é o alvo final — hoje `libp11-kit.so.0.4.10` — e a primeira
atualização de runtime que mude esse número tira o driver do usuário **sem dizer
nada**, deixando uma configuração que parece correta.

Copiar o proxy para dentro do app daria o mesmo caminho estável, mas congelaria
uma cópia da biblioteca que deixaria de receber as correções do runtime. O shim
(`src/pkcs11-shim.c`, cerca de trinta linhas) é um arquivo regular cujo caminho
canônico é ele mesmo, e repassa `C_GetFunctionList`, `C_GetInterfaceList` e
`C_GetInterface` ao proxy resolvido **por soname** — o que também o deixa
indiferente ao diretório multiarch e à arquitetura.

Confirmado na prática: o PJeOffice grava `list.a3=/app/lib/pkcs11/pkcs11.so`.

### O que veio do runtime e o que precisou ser compilado

O `org.freedesktop.Platform//24.08` já traz p11-kit 0.26.x, com
`p11-kit-proxy.so`, `pkcs11/p11-kit-client.so` e os binários `p11-kit` e
`p11tool`. **Não é preciso compilar p11-kit.**

Foi preciso compilar:

- **pcsc-lite**, só a biblioteca cliente. O daemon é o do host, alcançado pelo
  socket que `--socket=pcsc` monta em `/run/pcscd`. É o que todo driver de token
  carrega como `libpcsclite.so.1`.
- **OpenSC**, que é livre e cobre boa parte dos cartões ICP-Brasil, então pode
  vir embutido.

Cuidado com o triplet: `gcc -dumpmachine` no SDK responde
`x86_64-unknown-linux-gnu`, mas o diretório de bibliotecas do runtime é
`x86_64-linux-gnu`. Deduzir o caminho produz um symlink pendurado que só falharia
na máquina de quem instalou; o manifesto procura e falha o build se não achar.

## Por que os drivers proprietários são extensões

SafeSign, SafeNet e SerproID licenciam ao licenciado o uso e uma cópia de
backup, não a redistribuição. Um pacote com o driver dentro seria redistribuir;
um manifesto de extensão que a pessoa constrói na própria máquina, baixando da
URL do fabricante, não é.

A mesma linha vale para o próprio assinador, e é por isso que não existe um
`.flatpak` pronto para baixar: o binário é do CNJ, distribuído sem licença que
permita redistribuição.

A convenção que uma extensão segue está em [../drivers/README.md](../drivers/README.md).

## Permissões, e o preço de cada uma

| permissão | para quê | custo |
|---|---|---|
| `--share=network` | o servidor local e as chamadas ao PJe | o assinador escuta em todas as interfaces, não só em loopback |
| `--socket=x11` | o AWT do Java não fala Wayland | X11 não isola aplicações entre si |
| `--socket=pcsc` | leitoras de smartcard pelo `pcscd` do host | acesso a qualquer cartão inserido |
| `--device=all` | tokens USB que não passam por PC/SC | acesso amplo a `/dev` |
| `--filesystem=home` | escolher documentos e certificados A1 | é a permissão larga da lista |

`--filesystem=home` existe porque o assinador usa os diálogos de arquivo do
Swing, que não passam pelos portais do XDG, e porque um certificado A1 pode
estar em qualquer lugar. Quem quiser apertar:

```sh
flatpak override --user --nofilesystem=home \
    --filesystem=xdg-documents --filesystem=xdg-download br.jus.cnj.PJeOffice
```

Com acesso ao home, o `$HOME` do sandbox é o home real, e o assinador grava
configuração e log em `~/.pjeoffice-pro` como faria instalado nativamente — quem
já usava o PJeOffice na máquina não recomeça do zero. Um `--persist` aqui seria
ignorado, e a configuração compartilhada é o comportamento desejável.

## Origem dos binários

O `.jar` vem do [reempacotamento Debian](https://github.com/pedrohqb/pje-office-debian)
mantido por Pedro Henrique Quitete Barreto, com `sha256` fixo no manifesto. Ele
contém os binários oficiais do CNJ na versão 2.5.16u, que é a última publicada
no servidor de atualização do próprio CNJ — `update.properties` de lá responde
`app.version=2.5.16`, de julho de 2024.

O auto-update é desligado no build (`update.url=disabled`), porque ele grava
dentro de `pjeoffice_home`, que aqui é `/app` e é somente leitura. Sem isso, o
assinador avisaria a cada início que não conseguiu escrever.

## O que ainda não foi verificado

Assinar de verdade. A validação chegou até enumerar slots com um token físico
pelo `pcscd` do host e inicializar o `SunPKCS11` de dentro do sandbox — não até
uma assinatura ICP-Brasil ponta a ponta pelo PJe. Nenhum dos três drivers
proprietários foi exercitado com o token correspondente.
