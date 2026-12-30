# Changelog

Todas as mudanças relevantes deste projeto são registradas aqui.

O formato segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/),
e o versionamento segue o [SemVer](https://semver.org/lang/pt-BR/).

## [Não lançado]

### Adicionado

- O instalador aceita o nome de um driver, então instalar SafeSign, SafeNet ou
  SerproID também é um comando só, sem clonar o repositório:
  `curl -fsSL .../install.sh | sh -s -- safesign`. Ele garante o assinador
  antes de construir a extensão.

### Mudado

- `docs/distrobox.md` passa a usar `sora provide pkcs11 --flatpak-app`, do
  [sora 0.5.0](https://github.com/LLawli/sora/releases/tag/v0.5.0), que cobre
  aplicativos que carregam o módulo por caminho — o PJeOffice foi o caso contra
  o qual a opção foi construída. O sora também passou a avisar quando o p11-kit
  do host e o da box divergem.

## [0.1.0] - 2026-08-21

Primeira versão. O PJeOffice Pro 2.5.16u empacotado como Flatpak, com Java 11,
camada PKCS#11 e servidor local funcionando sem contêiner nenhum.

### Adicionado

- Assinador e Java 11 no pacote, com o servidor local em `127.0.0.1:8800` e
  `8801` visível para os navegadores do host, incluindo os que estão em Flatpak.
- Camada PKCS#11: um único `pkcs11.so` que repassa ao `p11-kit-proxy` e responde
  por todos os módulos registrados, montados pelo lançador a cada execução.
- OpenSC embutido, e leitoras de smartcard pelo `pcscd` do host via
  `--socket=pcsc`.
- Drivers proprietários como extensões que o usuário constrói: SafeSign, SafeNet
  e SerproID — este último com o aplicativo do Serpro junto, então não depende
  de nada instalado no host.
- `pjeoffice-ferramentas`, para alcançar ferramentas que venham numa extensão.
- `tests/verificar.sh`, que confere um pacote instalado dos dois lados do
  sandbox.
- `packaging/install.sh`, para instalar com um comando.
- Documentação: arquitetura e decisões em `docs/`, convenção de extensões em
  `drivers/`, e o caminho alternativo por distrobox.

### Notas

- A atualização automática do CNJ vem desligada: ela grava no diretório de
  instalação, que no Flatpak é somente leitura. Quem atualiza é o Flatpak.
- Não há ícone na bandeja: o Java só sabe usar a bandeja no padrão antigo do
  X11, que o GNOME não oferece há anos.
- Com a extensão SafeNet, a JVM pode registrar um erro ao ser encerrada depois
  de o token ter sido usado. É um SIGSEGV em `SCardCancel`, numa thread do
  próprio driver, e acontece depois de o trabalho terminar.
- Assinar de verdade com um token ICP-Brasil ainda não foi verificado ponta a
  ponta.

[Não lançado]: https://github.com/LLawli/PjeOffice-flatpak/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/LLawli/PjeOffice-flatpak/releases/tag/v0.1.0
