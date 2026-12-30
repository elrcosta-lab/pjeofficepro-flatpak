# Drivers de token como extensões

O pacote base traz só o que pode ser redistribuído: o OpenSC, que é software
livre e reconhece boa parte dos cartões e tokens ICP-Brasil. Os drivers
proprietários (SafeSign, SafeNet, SerproID) têm licenças que permitem ao
licenciado usar e guardar uma cópia de backup, **não redistribuir**. Publicar um
pacote com o driver dentro seria redistribuir; um manifesto que você constrói na
sua máquina, baixando da URL do próprio fabricante, não é.

Por isso cada driver é uma **extensão Flatpak** separada, que você constrói:

```sh
curl -fsSL https://raw.githubusercontent.com/elrcosta-lab/pjeofficepro-flatpak/main/packaging/install.sh | sh -s -- safesign   # token GD Burti e afins
curl -fsSL https://raw.githubusercontent.com/elrcosta-lab/pjeofficepro-flatpak/main/packaging/install.sh | sh -s -- safenet    # eToken 5100, 5110, IDPrime
curl -fsSL https://raw.githubusercontent.com/elrcosta-lab/pjeofficepro-flatpak/main/packaging/install.sh | sh -s -- serproid   # certificado em nuvem do Serpro
```

O mesmo instalador do assinador, com o nome do driver. Ele garante o assinador
antes de construir a extensão: pedir só o driver e receber um pacote que não
roda seria pior que uma mensagem de erro.

Com o repositório já clonado, o equivalente é:

```sh
make driver-safesign
make driver-safenet
make driver-serproid
```

Nada mais é preciso. Na próxima vez que o PJeOffice abrir, o lançador varre as
extensões instaladas, registra cada módulo no p11-kit do sandbox e o assinador
enxerga o token. Para remover:

```sh
make drivers-desinstalar
```

## A convenção que uma extensão precisa seguir

O prefixo de build é `/app/lib/pkcs11/drivers/<Nome>`, e dentro dele:

| caminho | o que é |
|---|---|
| `pkcs11/*.so` | os módulos PKCS#11. Cada um vira um `.module` do p11-kit, com o nome `<Nome>-<arquivo>`. |
| `lib/` | bibliotecas de apoio de que o driver dependa. Entra no `LD_LIBRARY_PATH` antes do lançamento. |
| `preparar.sh` | opcional, executável. Roda antes da JVM subir, para o que o driver exigir do ambiente. |
| `bin/*` | opcional. Ferramentas da extensão, alcançadas por `flatpak run --command=pjeoffice-ferramentas <app> <nome>`. |

`preparar.sh` existe por causa do SerproID: a `libneoidp11.so` faz `readdir` em
`~/.config/serproid/certificados` assim que é carregada e, se o diretório não
existir, derruba com SIGSEGV o processo que a carregou. Como quem carrega todos
os módulos configurados é o assinador, um driver quebrado leva junto a
assinatura com qualquer outro token. Se `preparar.sh` falhar, o lançador avisa
no stderr e segue com os demais drivers.

## Escrever uma extensão nova

Copie `br.jus.cnj.PJeOffice.Driver.SafeSign.yml` e troque a fonte. Vale manter
a verificação de dependências que ele faz no fim: uma biblioteca instalada mas
não resolvível é indistinguível de driver ausente até a hora de assinar, com o
token na mão e o prazo correndo.

Lembre que o runtime é o `org.freedesktop.Platform`, não um Debian ou Ubuntu.
Um `.so` empacotado para Ubuntu costuma funcionar, mas pode precisar de
bibliotecas que o runtime não traz — o SafeSign, por exemplo, precisa do
`libgdbm_compat.so.4`, que o manifesto compila junto.

## O que se sabe de cada driver

**SafeSign** — carrega e enumera slots sem ressalva. Precisa do
`libgdbm_compat.so.4`, que o manifesto compila junto.

**SafeNet** — funciona em uso, mas derruba a JVM **na saída do processo**. O
crash é um SIGSEGV dentro de `SCardCancel`, numa thread nativa que o próprio
driver criou; a inicialização leva 160 ms e o assinador opera normalmente. Num
teste com o PJeOffice de verdade o encerramento foi limpo e o processo saiu em
1 s, porque a tela de certificados não chegou a ser aberta. Se você usar o
token e depois fechar o assinador, espere ver um relatório de erro da JVM. Não
há perda: o crash acontece depois de o trabalho terminar.

**SerproID** — não é um driver de token: é um aplicativo mais uma biblioteca, e
a extensão traz os dois. Os certificados ficam na nuvem do Serpro; o aplicativo
autentica e grava cada um como um `.cer` em `~/.config/serproid/certificados`, e
a biblioteca PKCS#11 lê esse diretório e fala direto com a nuvem quando a chave
privada é usada.

A interface entre as duas metades é esse diretório de arquivos — não um socket,
não um serviço rodando —, e é por isso que dá para trazer as duas para dentro do
Flatpak em vez de deixar o aplicativo no host. O aplicativo é Java com JavaFX 8
e traz o próprio JRE Zulu 8, que é de onde vêm os ~280 MB da extensão: o
`openjdk11` do SDK não tem JavaFX.

Para associar o certificado:

```sh
make serproid
```

Só é preciso abrir o aplicativo quando o certificado muda. Depois disso, assinar
não depende dele estar aberto.

Medido com a extensão instalada e nada do SerproID no host: a biblioteca carrega
em 169 ms, apresenta o token `SerproID` e, sem certificado associado, ele fica
vazio. O aplicativo abre no sandbox e o compositor vê a janela como
`smartcert.Main`.

**A ressalva que sobra**: ao associar, o aplicativo tenta instalar as ACs raiz
da ICP-Brasil no `~/.pki/nssdb` chamando `certutil`, que não existe no runtime
do Flatpak. A falha é registrada no log e não interrompe nada — a assinatura
pelo PJeOffice não depende disso —, mas o navegador do host não recebe as ACs
por esse caminho. Se precisar delas no navegador, instale o pacote de ACs da
ICP-Brasil pelo sistema.
