#!/bin/bash
# Lançador do PJeOffice Pro dentro do sandbox Flatpak.
#
# Além de subir a JVM, este script monta a camada PKCS#11 do sandbox. O
# PJeOffice procura drivers de token em caminhos fixos de /usr/lib, que aqui
# pertencem ao runtime e são somente leitura. O que ele também aceita é a
# variável PKCS11_DRIVER: ela nomeia um diretório, e o driver carregado é
# "$PKCS11_DRIVER/pkcs11.so". Apontamos essa única biblioteca para o
# p11-kit-proxy (ver src/pkcs11-shim.c), que agrega todos os módulos
# configurados em /etc/pkcs11 — assim um caminho só serve N drivers.
set -euo pipefail

# Remove entrada legada de autostart que causava segunda instância fora do portal.
rm -f "$HOME/.config/autostart/pjeoffice-pro.desktop" 2>/dev/null || true

# Instância única: se o assinador já está ativo, não sobe outro nem derruba o
# anterior. A bandeja existente continua disponível.
if (exec 3<>/dev/tcp/127.0.0.1/8800) 2>/dev/null; then
    exec 3>&- 3<&-
    echo "PJeOffice Pro já está em execução."
    exit 0
fi

# Registra o autostart via portal de background. A chamada é idempotente: se o
# usuário já concedeu, apenas garante o arquivo em ~/.config/autostart; se não,
# o portal grava a permissão e cria a entrada. Falhar aqui não pode impedir o
# assinador de subir.
if command -v gdbus >/dev/null 2>&1; then
    gdbus call --session --dest org.freedesktop.portal.Desktop \
        --object-path /org/freedesktop/portal/desktop \
        --method org.freedesktop.portal.Background.RequestBackground "" \
        "{'autostart': <true>, 'reason': <'Iniciar o PJeOffice Pro junto com o sistema'>}" \
        >/dev/null 2>&1 || true
fi

PJE_HOME=/app/share/pjeoffice-pro
MODULOS_SANDBOX=/etc/pkcs11/modules
MODULOS_APP=$PJE_HOME/pkcs11-modules
DRIVERS=/app/lib/pkcs11/drivers

# /etc é um tmpfs recriado a cada execução do sandbox, então os .module abaixo
# são escritos no início de toda execução e não sobrevivem a ela. O Flatpak já
# deixa ali um p11-kit-trust.module apontando para p11-kit-client.so; ele é o
# que traz para dentro o socket p11-kit do host, e por isso não é tocado.
registrar_modulo() {
    local biblioteca=$1 nome=$2
    [ -e "$biblioteca" ] || return 0
    cat > "$MODULOS_SANDBOX/$nome.module" <<MODULO
module: $biblioteca
critical: no
MODULO
}

if [ -w "$MODULOS_SANDBOX" ]; then
    # Módulos que vieram no próprio pacote (hoje, o OpenSC).
    for modulo in "$MODULOS_APP"/*.module; do
        [ -e "$modulo" ] || continue
        biblioteca=$(sed -n 's/^module:[[:space:]]*//p' "$modulo" | head -1)
        # Um .module apontando para biblioteca ausente faz o p11-kit reclamar
        # em toda inicialização; o driver pode não ter sido empacotado.
        case "$biblioteca" in
            /*) [ -e "$biblioteca" ] || continue ;;
        esac
        cp -f "$modulo" "$MODULOS_SANDBOX/"
    done

    # Extensões de driver instaladas pelo usuário. A convenção está em
    # drivers/README.md: módulos PKCS#11 em pkcs11/, bibliotecas de apoio em
    # lib/, e um preparar.sh opcional para o que o driver exigir antes de ser
    # carregado. O SerproID é o motivo de preparar.sh existir: sua biblioteca
    # derruba com SIGSEGV o processo que a carregar se o diretório de
    # certificados não existir, e quem carrega todos os módulos é o assinador.
    for driver in "$DRIVERS"/*/; do
        [ -d "$driver" ] || continue
        nome=$(basename "$driver")

        if [ -d "$driver/lib" ]; then
            export LD_LIBRARY_PATH="$driver/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
        fi

        if [ -x "$driver/preparar.sh" ]; then
            # Um driver mal preparado não deve impedir os outros de subir.
            "$driver/preparar.sh" || echo "pjeoffice: preparar.sh de $nome falhou" >&2
        fi

        for biblioteca in "$driver"pkcs11/*.so; do
            [ -e "$biblioteca" ] || continue
            registrar_modulo "$biblioteca" "$nome-$(basename "$biblioteca" .so)"
        done
    done
fi

export PKCS11_DRIVER=/app/lib/pkcs11

# O AWT do Java não fala Wayland: roda por XWayland. Sem isto, o KWin e outros
# compositores reparentam a janela e o Swing desenha decoração no lugar errado.
export _JAVA_AWT_WM_NONREPARENTING=1

# Auxiliar SNI independente da JVM: fornece o ícone na bandeja sem depender
# do XEmbed legado. Monitora o processo pai (a JVM) e encerra com ele.
if [ -x /app/bin/pjeoffice-tray ]; then
    nohup /app/bin/pjeoffice-tray >/dev/null 2>&1 &
fi

# Remove o splash de inicializacao caso ele apareca (KWin/Wayland).
if [ -x /app/bin/pjeoffice-hide-splash ]; then
    nohup /app/bin/pjeoffice-hide-splash >/dev/null 2>&1 &
fi

exec /app/jre/bin/java \
    -javaagent:/app/share/pjeoffice-pro/systray-agent.jar \
    -XX:+UseG1GC \
    -XX:MinHeapFreeRatio=3 \
    -XX:MaxHeapFreeRatio=3 \
    -Xms20m \
    -Xmx2048m \
    -Dpjeoffice_home="$PJE_HOME/" \
    -Dffmpeg_home="$PJE_HOME/" \
    -Dpjeoffice_looksandfeels=Metal \
    -Dcutplayer4j_looksandfeels=Nimbus \
    -jar "$PJE_HOME/pjeoffice-pro.jar" \
    "$@"
