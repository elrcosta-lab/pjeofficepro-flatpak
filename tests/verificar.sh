#!/usr/bin/env bash
# Confere um PJeOffice Flatpak já instalado, do lado de fora e do lado de
# dentro do sandbox. Não substitui assinar de verdade com o token, mas pega
# tudo que costuma quebrar sem avisar: o shim sem símbolo, o driver que o
# carregador não resolve, o servidor que não sobe.
set -uo pipefail

APP=br.jus.cnj.PJeOffice
falhas=0

ok()    { printf '  \033[32mok\033[0m    %s\n' "$1"; }
falha() { printf '  \033[31mfalha\033[0m %s\n' "$1"; falhas=$((falhas + 1)); }

echo "== pacote =="
if flatpak info --user "$APP" >/dev/null 2>&1; then
    ok "$APP instalado ($(flatpak info --user --show-commit "$APP" | cut -c1-12))"
else
    falha "$APP não está instalado"
    exit 1
fi

echo "== dentro do sandbox =="
# shellcheck disable=SC2016  # o script roda dentro do sandbox, expande lá
dentro=$(flatpak run --command=sh "$APP" -c '
    set -u
    [ -x /app/jre/bin/java ] && echo "java:ok" || echo "java:falta"

    # A camada que o lançador monta, sem subir a JVM.
    sed -n "/^PJE_HOME=/,/^export PKCS11_DRIVER/p" /app/bin/pjeoffice-pro > /tmp/camada.sh
    . /tmp/camada.sh

    # O Platform não tem binutils, então o shim é conferido pelo uso: carregar
    # o módulo é justamente o que exige C_GetFunctionList. Um módulo que não
    # exporte a função falha antes de listar slots, por isso basta que o
    # pkcs11-tool consiga chegar à listagem (mesmo sem token inserido).
    if /app/bin/pkcs11-tool --module /app/lib/pkcs11/pkcs11.so -L 2>&1 | grep -q "Available slots"; then
        echo "shim:ok"
    else
        echo "shim:falta"
    fi

    modulos=$(p11-kit list-modules 2>/dev/null | grep -c "^module:")
    echo "modulos:$modulos"

    # Um módulo registrado que o p11-kit não consiga carregar aparece aqui e
    # em lugar nenhum na interface do assinador. Falha ao ler o token e um
    # driver que nao carrega sao coisas diferentes: o primeiro e so o driver
    # dizendo que o cartao na leitora nao e dele, o que acontece sempre que
    # ha mais de um driver instalado.
    if p11-kit list-modules 2>&1 >/dev/null \
        | grep -qi "couldn.t load module\|couldn.t open\|couldn.t initialize"; then
        echo "carga:erro"
    else
        echo "carga:ok"
    fi

    for driver in /app/lib/pkcs11/drivers/*/; do
        [ -d "$driver" ] || continue
        for biblioteca in "$driver"pkcs11/*.so; do
            [ -e "$biblioteca" ] || continue
            if LD_LIBRARY_PATH="$driver/lib:/app/lib" ldd "$biblioteca" 2>&1 \
                | grep -q "not found"; then
                echo "driver:$(basename "$driver"):naoresolve"
            else
                echo "driver:$(basename "$driver"):ok"
            fi
        done
    done
' 2>/dev/null)

case "$dentro" in
    *java:ok*) ok "Java 11 presente" ;;
    *)         falha "/app/jre/bin/java ausente" ;;
esac
case "$dentro" in
    *shim:ok*) ok "pkcs11.so exporta C_GetFunctionList" ;;
    *)         falha "pkcs11.so não exporta C_GetFunctionList" ;;
esac
case "$dentro" in
    *carga:ok*) ok "p11-kit carrega todos os módulos registrados" ;;
    *)          falha "p11-kit reclamou ao carregar algum módulo" ;;
esac

modulos=$(printf '%s\n' "$dentro" | sed -n 's/^modulos://p')
# Dois é o piso real: o OpenSC do pacote e o p11-kit-trust que o Flatpak injeta.
# Comparar com outra contagem tirada da mesma fonte passaria com zero.
if [ "${modulos:-0}" -ge 2 ]; then
    ok "p11-kit enxerga $modulos módulos"
else
    falha "p11-kit enxerga ${modulos:-0} módulos, esperado ao menos 2"
fi

while IFS= read -r linha; do
    case "$linha" in
        driver:*:ok)         nome=${linha#driver:}; ok "driver ${nome%:ok} resolve suas bibliotecas" ;;
        driver:*:naoresolve) nome=${linha#driver:}; falha "driver ${nome%:naoresolve} tem dependência não resolvida" ;;
    esac
done <<< "$dentro"

echo "== servidor local =="
flatpak run "$APP" >/dev/null 2>&1 &
pid=$!
for _ in $(seq 1 30); do
    sleep 1
    resposta=$(curl -sS -m 3 -o /dev/null -w '%{http_code}' \
        -H 'Origin: https://pje.trf1.jus.br' \
        http://127.0.0.1:8800/pjeOffice/versao/ 2>/dev/null)
    [ "$resposta" = "200" ] && break
done
if [ "${resposta:-}" = "200" ]; then
    ok "/pjeOffice/versao/ responde 200 a partir do host"
else
    falha "assinador não respondeu na porta 8800 (último código: ${resposta:-nenhum})"
fi
kill "$pid" 2>/dev/null
wait "$pid" 2>/dev/null

echo
if [ "$falhas" -eq 0 ]; then
    echo "tudo certo."
else
    echo "$falhas verificação(ões) falharam."
fi
exit "$falhas"
