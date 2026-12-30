# Assine documentos do PJe no Linux, sem instalar nada no sistema

Advogado, servidor ou perito que usa Linux precisa do **PJeOffice** para assinar
petições, despachos e documentos no Processo Judicial Eletrônico. O que o CNJ
distribui é um `.deb` que espera um Ubuntu, exige um Java 11 que sua distro
provavelmente não tem mais, escreve dentro de `/usr` e, em Fedora Silverblue,
openSUSE MicroOS ou qualquer sistema imutável, simplesmente não instala.

Este projeto empacota o PJeOffice como **Flatpak**: um comando para instalar,
nada espalhado pelo sistema, e o token A3 funcionando sem contêiner nenhum.

```sh
curl -fsSL https://raw.githubusercontent.com/elrcosta-lab/pjeofficepro-flatpak/main/packaging/install.sh | sh
```

Depois disso, **PJeOffice Pro** aparece no menu de aplicativos. Abra antes de
assinar, como você faria com a instalação normal, e use o PJe pelo navegador —
qualquer navegador da máquina, inclusive os que estão em Flatpak.

> Não é um pacote oficial do CNJ nem tem relação com ele.

## O seu token funciona?

O pacote já traz o **OpenSC**, que reconhece boa parte dos cartões e tokens
ICP-Brasil sem nenhum driver adicional. Abra o PJeOffice e veja se o
certificado aparece.

Se não aparecer, o driver do seu token entra com um comando, do mesmo jeito:

```sh
# token GD Burti e outros que usam SafeSign
curl -fsSL https://raw.githubusercontent.com/elrcosta-lab/pjeofficepro-flatpak/main/packaging/install.sh | sh -s -- safesign

# eToken 5100, 5110 e IDPrime, da SafeNet/Thales
curl -fsSL https://raw.githubusercontent.com/elrcosta-lab/pjeofficepro-flatpak/main/packaging/install.sh | sh -s -- safenet

# certificado em nuvem do Serpro (traz o aplicativo do Serpro junto)
curl -fsSL https://raw.githubusercontent.com/elrcosta-lab/pjeofficepro-flatpak/main/packaging/install.sh | sh -s -- serproid

# e, no caso do Serpro, abrir o aplicativo para associar o certificado
flatpak run --command=pjeoffice-ferramentas br.jus.cnj.PJeOffice serproid
```

O SerproID é o único que precisa desse segundo passo: o certificado mora na
nuvem, e é o aplicativo que autentica e o traz para a máquina. Só é preciso
abrir quando o certificado muda — depois disso, assinar não depende dele.

Eles não vêm no pacote porque as licenças permitem ao licenciado usar e guardar
uma cópia de backup, não redistribuir — o manifesto baixa da URL do fabricante,
na sua máquina. Detalhes em [drivers/README.md](drivers/README.md).

## Certificado A1

Funciona sem nada além do pacote. O arquivo `.pfx` ou `.p12` pode estar em
qualquer lugar do seu home; escolha pela interface do assinador.

## Conferir se está tudo certo

```sh
make verificar
```

Confere o pacote instalado dos dois lados do sandbox: se o Java está lá, se a
camada PKCS#11 carrega, se cada driver instalado resolve suas bibliotecas, e se
o assinador responde na porta 8800 a partir do host.

## O que você precisa saber para usar no dia a dia

**O PJeOffice precisa estar aberto** enquanto você assina. Ele não é um plugin
do navegador: é um serviço local, e a página do PJe conversa com ele.

**Há ícone na bandeja.** O pacote traz um auxiliar que registra o assinador na
bandeja moderna (StatusNotifierItem), compatível com XFCE, GNOME e KDE. Fechar
a janela mantém o assinador na bandeja, e abrir o aplicativo de novo apenas
reabre a bandeja em vez de abrir uma segunda instância.

**A atualização automática do CNJ está desligada**, porque ela grava no
diretório de instalação, que no Flatpak é somente leitura. Quem atualiza é o
Flatpak — rode o instalador de novo, ou `git pull && make install`.

**O assinador escuta em todas as interfaces de rede**, não só em `127.0.0.1`.
Isso é do PJeOffice, não do empacotamento. Numa rede em que você não confie,
bloqueie as portas 8800 e 8801 no firewall.

## Se o seu token não funcionar de jeito nenhum

Há um caminho alternativo, que usa os drivers instalados numa distrobox em vez
dos empacotados: [docs/distrobox.md](docs/distrobox.md).

## Instalar sem o script

O instalador só automatiza o que está abaixo; se preferir ver cada passo:

```sh
git clone https://github.com/elrcosta-lab/pjeofficepro-flatpak
cd PjeOffice-flatpak
make deps      # runtime, SDK e a extensão openjdk11
make install   # constrói e instala para o seu usuário
```

Requer `flatpak` e `flatpak-builder`. A construção baixa cerca de 300 MB e leva
alguns minutos na primeira vez.

**Por que não existe um `.flatpak` pronto para baixar**: o binário do assinador
é do CNJ, distribuído sem licença que permita redistribuição. Publicar um pacote
com ele dentro seria redistribuí-lo. O manifesto baixa da fonte, na sua máquina,
com `sha256` fixo — e é por isso que a instalação constrói em vez de baixar.

## Documentação

- [docs/arquitetura.md](docs/arquitetura.md) — como o assinador, o Java e a
  camada PKCS#11 se encaixam, e por que cada decisão foi tomada assim
- [drivers/README.md](drivers/README.md) — extensões de driver de token, e o
  que se sabe de cada uma
- [docs/distrobox.md](docs/distrobox.md) — usar os drivers de uma distrobox
- [CONTRIBUTING.md](CONTRIBUTING.md) — como mexer no projeto
- [CHANGELOG.md](CHANGELOG.md) — o que mudou em cada versão

## Licença

O empacotamento está sob a **GPL-3.0-or-later**, em [LICENSE](LICENSE). Isso
**não** vale para o que ele instala: o PJeOffice é do CNJ e tem licença própria, e cada
driver de token traz a licença do seu fabricante. Nenhum binário proprietário é
redistribuído por este repositório — todos são baixados da fonte original no
momento da construção.
