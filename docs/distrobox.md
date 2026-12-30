# Usar os drivers de uma distrobox

Este é o caminho alternativo: em vez de empacotar o driver do token dentro do
Flatpak (veja [../drivers/README.md](../drivers/README.md)), aproveitar um
driver já instalado numa distrobox — por exemplo a do
[sora-adv-br](https://github.com/llawli/sora-adv-br), que provisiona SafeSign,
SafeNet e SerproID numa box e os publica para o host com `sora provide pkcs11`.

Vale quando o driver não roda contra o runtime do Flatpak, quando você já tem a
box montada, ou quando prefere manter o driver num lugar só.

## Como funciona

Nada precisa ser configurado no pacote. O Flatpak já escreve, em todo sandbox,
um `/etc/pkcs11/modules/p11-kit-trust.module` apontando para
`p11-kit-client.so` — a biblioteca que fala com um `p11-kit server` por um
socket em `$XDG_RUNTIME_DIR/p11-kit/pkcs11`. Por padrão esse socket é do
próprio Flatpak e só serve o repositório de certificados confiáveis.

Trocá-lo pelo socket do host faz esse mesmo módulo servir **tudo** o que o
p11-kit do host conhece, incluindo os módulos remotos que o `sora provide`
escreve apontando para dentro de uma box. Como o `pkcs11.so` do pacote já é o
p11-kit-proxy, o assinador enxerga esses tokens sem nenhuma alteração.

Desde o [sora 0.5.0](https://github.com/LLawli/sora/releases/tag/v0.5.0), o
`provide pkcs11` faz isso por você quando o aplicativo é nomeado — e o
PJeOffice foi o caso contra o qual a opção foi construída:

```sh
sora provide pkcs11 /usr/lib/libaetpkss.so --box adv-br --label safesign \
    --flatpak-app br.jus.cnj.PJeOffice
```

A descoberta automática não acha o PJeOffice porque ela procura um banco NSS
dentro de `~/.var/app`, e um aplicativo que carrega o módulo por caminho não
tem banco nenhum. Nomear o aplicativo é o que faz a pergunta. Funciona também
com `--no-nss`, que antes descartava as instruções junto com o registro.

Se você estiver numa versão anterior do sora, rode os dois comandos à mão.

## Os dois comandos

```sh
systemctl --user enable --now p11-kit-server.socket
flatpak override --user --filesystem=xdg-run/p11-kit/pkcs11 br.jus.cnj.PJeOffice
```

A unidade `p11-kit-server.socket` vem com o pacote `p11-kit-server` no Fedora e
no Debian. Ela roda `p11-kit server -f -n %t/p11-kit/pkcs11 pkcs11:` — sem
`--provider`, ou seja, exporta todos os módulos que o host tem configurados.
Uma unidade cobre todas as boxes.

Para desfazer:

```sh
flatpak override --user --reset br.jus.cnj.PJeOffice
```

## Como saber se funcionou

`/run/user/1000/p11-kit/pkcs11` **já existe dentro do sandbox** antes de
qualquer configuração — é o socket do próprio Flatpak. Conferir se o arquivo
existe não prova nada; compare o mtime e as permissões com os do socket do host,
ou liste o que a ponte enxerga:

```sh
flatpak run --command=sh br.jus.cnj.PJeOffice -c \
  '/app/bin/pkcs11-tool --module /usr/lib/x86_64-linux-gnu/pkcs11/p11-kit-client.so -L'
```

Com a ponte ativa, o que aparece são os slots do host. Numa máquina Fedora eles
se denunciam pelos caminhos, que não existem dentro do runtime do Flatpak:

```
Slot 0 (0x11): /etc/pki/ca-trust/source
  token label        : System Trust
Slot 2 (0x13): Yubico YubiKey OTP+FIDO+CCID 00 00
  token label        : LUKS
```

## O custo

O socket expõe ao sandbox **todos** os módulos PKCS#11 do host, não só os da
box, e o override afrouxa o confinamento do aplicativo. É por isso que este é o
caminho alternativo e não o padrão: com o driver empacotado como extensão, o
assinador vê o token e nada mais.

## Uma armadilha de versão

O `p11-kit remote`, que é o mecanismo por trás de publicar um módulo que mora
dentro de uma box, precisa das duas pontas em versões compatíveis. Numa medição
feita nesta máquina, com host em p11-kit 0.26.4 e box Debian trixie em 0.25.5,
enumerar slots, fazer login e procurar objetos atravessou sem erro, mas
`C_SignInit` falhou com `CKR_DEVICE_ERROR`; a mesma cadeia contra uma box Fedora
44 (0.26.2) assinou. Ou seja, a falha aparece só na hora de assinar, que é o
pior momento possível.

Host Fedora com box Debian é justamente a combinação que o sora-adv-br monta.
Desde o sora 0.5.0 o `provide pkcs11` lê a versão do p11-kit dos dois lados e
avisa quando elas divergem — o aviso não é fatal, porque o módulo continua
servindo para autenticar, que é a outra metade do que o `provide` faz.
Se você for por este caminho e a assinatura falhar com o token aparecendo
normalmente na lista, compare as versões dos dois lados antes de procurar em
outro lugar:

```sh
rpm -q p11-kit                                   # host Fedora
distrobox enter --name <box> -- dpkg -l p11-kit  # box Debian
```
