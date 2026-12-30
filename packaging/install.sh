#!/usr/bin/env sh
# Instala o PJeOffice Pro em Flatpak com um comando, e os drivers de token
# também.
#
#   curl -fsSL .../packaging/install.sh | sh
#   curl -fsSL .../packaging/install.sh | sh -s -- safesign
#
# Não existe um .flatpak pronto para baixar porque o binário do assinador é do
# CNJ, distribuído sem licença que permita redistribuição. Este script clona o
# repositório e constrói na sua máquina, com o sha256 do pacote fixo no
# manifesto. Nada é instalado fora do Flatpak, e nada precisa de root.
#
# Os drivers são extensões separadas pela mesma razão de licença, e cada
# manifesto baixa da URL do próprio fabricante. Instalar um driver garante o
# assinador antes: pedir só o driver e receber um pacote que não roda seria
# pior que uma mensagem de erro.
set -eu

# O nome que a pessoa digita, e o manifesto correspondente. Manter a lista aqui
# em vez de aceitar qualquer coisa: um erro de digitação é engano a reportar,
# não arquivo a procurar.
DRIVERS_CONHECIDOS='safesign safenet serproid'

driver_manifesto() {
    case $1 in
        safesign) echo SafeSign ;;
        safenet)  echo SafeNet ;;
        serproid) echo SerproID ;;
        *)        return 1 ;;
    esac
}

REPO=${PJEOFFICE_REPO:-https://github.com/LLawli/PjeOffice-flatpak}
REPO_RAW=${PJEOFFICE_REPO_RAW:-https://raw.githubusercontent.com/LLawli/PjeOffice-flatpak/main}
RAMO=${PJEOFFICE_RAMO:-main}
APP=br.jus.cnj.PJeOffice
RUNTIME=26.08

vermelho='' verde='' amarelo='' normal=''
if [ -t 1 ]; then
    vermelho=$(printf '\033[31m') verde=$(printf '\033[32m')
    amarelo=$(printf '\033[33m') normal=$(printf '\033[0m')
fi

log()  { printf '%s==>%s %s\n' "$verde" "$normal" "$1"; }
aviso(){ printf '%saviso:%s %s\n' "$amarelo" "$normal" "$1" >&2; }
erro() { printf '%serro:%s %s\n' "$vermelho" "$normal" "$1" >&2; exit 1; }

exigir() {
    command -v "$1" >/dev/null 2>&1 || erro "$1 não encontrado. $2"
}

DRIVER=""
if [ $# -gt 0 ]; then
    case $1 in
        -h|--help|ajuda)
            cat <<AJUDA
uso: install.sh [driver]

Sem argumento, instala o PJeOffice Pro.
Com um driver, instala o assinador (se preciso) e a extensão do driver.

drivers: $DRIVERS_CONHECIDOS
AJUDA
            exit 0 ;;
    esac
    DRIVER=$1
    driver_manifesto "$DRIVER" >/dev/null ||
        erro "driver desconhecido: '$DRIVER'. Conhecidos: $DRIVERS_CONHECIDOS"
fi

log "conferindo o que é preciso"
exigir git      "Instale o git pela sua distribuição."
exigir flatpak  "Instale o flatpak: https://flatpak.org/setup/"
exigir flatpak-builder \
    "Instale o flatpak-builder pela sua distribuição (pacote flatpak-builder)."

# O Flathub é de onde vêm o runtime, o SDK e a extensão do Java. Sem ele o
# flatpak-builder falha lá na frente, com uma mensagem bem menos clara.
if ! flatpak remotes --user --columns=name 2>/dev/null | grep -qx flathub &&
   ! flatpak remotes --system --columns=name 2>/dev/null | grep -qx flathub; then
    log "adicionando o Flathub para o seu usuário"
    flatpak remote-add --user --if-not-exists flathub \
        https://dl.flathub.org/repo/flathub.flatpakrepo
fi

log "instalando o runtime, o SDK e o Java 11 (pode demorar na primeira vez)"
flatpak install --user -y --noninteractive flathub \
    "org.freedesktop.Platform//$RUNTIME" \
    "org.freedesktop.Sdk//$RUNTIME" \
    "org.freedesktop.Sdk.Extension.openjdk11//$RUNTIME"

# Um diretório previsível, para que rodar o instalador de novo atualize em vez
# de clonar uma segunda cópia em outro lugar.
DESTINO=${PJEOFFICE_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/pjeoffice-flatpak}

if [ -d "$DESTINO/.git" ]; then
    log "atualizando o repositório em $DESTINO"
    git -C "$DESTINO" fetch --quiet origin "$RAMO"
    git -C "$DESTINO" checkout --quiet "$RAMO"
    git -C "$DESTINO" merge --quiet --ff-only "origin/$RAMO" ||
        erro "o repositório em $DESTINO tem alterações locais; resolva ou apague o diretório."
else
    log "clonando em $DESTINO"
    mkdir -p "$(dirname "$DESTINO")"
    git clone --quiet --branch "$RAMO" "$REPO" "$DESTINO"
fi

cd "$DESTINO"

if [ -n "$DRIVER" ] && flatpak info --user "$APP" >/dev/null 2>&1; then
    log "o assinador já está instalado; atualizando antes do driver"
fi

log "construindo o pacote (baixa cerca de 300 MB na primeira vez)"
flatpak-builder --user --force-clean --install-deps-from=flathub \
    --install build-dir "$APP.yml"

# Um build que termine sem erro mas não instale nada deixaria o usuário achando
# que deu certo, e a falha só apareceria na hora de assinar.
flatpak info --user "$APP" >/dev/null 2>&1 ||
    erro "a construção terminou mas $APP não ficou instalado."

if [ -n "$DRIVER" ]; then
    MANIFESTO=$(driver_manifesto "$DRIVER")
    EXTENSAO="$APP.Driver.$MANIFESTO"

    log "construindo o driver $MANIFESTO (baixa do site do fabricante)"
    flatpak-builder --user --force-clean --install \
        "build-driver-$DRIVER" "drivers/$EXTENSAO.yml"

    flatpak info --user "$EXTENSAO" >/dev/null 2>&1 ||
        erro "a construção terminou mas $EXTENSAO não ficou instalada."

    log "conferindo"
    ./tests/verificar.sh
fi

log "pronto"

if [ -n "$DRIVER" ]; then
    cat <<FIM

  O driver ${verde}$MANIFESTO${normal} está instalado, e o assinador o encontra sozinho na
  próxima vez que abrir.

      flatpak run $APP

FIM
    if [ "$DRIVER" = serproid ]; then
        cat <<'FIM'
  O SerproID guarda os certificados na nuvem, então antes de assinar é preciso
  associar o certificado uma vez, pelo aplicativo do Serpro (que veio junto):

      flatpak run --command=pjeoffice-ferramentas br.jus.cnj.PJeOffice serproid

FIM
    fi
    exit 0
fi

cat <<FIM

  O ${verde}PJeOffice Pro${normal} está instalado e aparece no menu de aplicativos.
  Pela linha de comando:

      flatpak run $APP

  Abra o assinador antes de assinar no PJe, como você faria com a instalação
  normal. O pacote já traz o OpenSC, que reconhece boa parte dos cartões
  ICP-Brasil. Se o seu certificado não aparecer, o driver do seu token também
  entra com um comando:

      curl -fsSL $REPO_RAW/packaging/install.sh | sh -s -- safesign
      curl -fsSL $REPO_RAW/packaging/install.sh | sh -s -- safenet
      curl -fsSL $REPO_RAW/packaging/install.sh | sh -s -- serproid

  Para conferir a instalação:

      cd $DESTINO && make verificar

FIM
