#!/bin/bash
# Executa uma ferramenta que veio numa extensão de driver.
#
# O PATH do sandbox é /app/bin:/usr/bin, e uma extensão monta em
# /app/lib/pkcs11/drivers/<Nome>/, fora dele. Sem este despachante, chamar a
# ferramenta exigiria o caminho absoluto completo em --command, que muda com o
# nome da extensão e não se descobre olhando.
#
#   flatpak run --command=pjeoffice-ferramentas br.jus.cnj.PJeOffice serproid
set -euo pipefail

DRIVERS=/app/lib/pkcs11/drivers

listar() {
    local encontrou=0 ferramenta
    for ferramenta in "$DRIVERS"/*/bin/*; do
        [ -x "$ferramenta" ] || continue
        encontrou=1
        printf '  %-14s (extensão %s)\n' \
            "$(basename "$ferramenta")" \
            "$(basename "$(dirname "$(dirname "$ferramenta")")")"
    done
    [ "$encontrou" = 1 ] || echo "  (nenhuma; instale uma extensão de driver)"
}

if [ $# -eq 0 ]; then
    echo "ferramentas disponíveis:"
    listar
    exit 0
fi

nome=$1
shift

# Achar primeiro e executar depois, em vez de um exec dentro do laço: com o
# exec lá dentro, o que vem abaixo parece código morto para quem lê, e para o
# analisador estático também, quando na verdade é o caminho de não achar nada.
alvo=""
for ferramenta in "$DRIVERS"/*/bin/"$nome"; do
    if [ -x "$ferramenta" ]; then
        alvo=$ferramenta
        break
    fi
done

if [ -n "$alvo" ]; then
    exec "$alvo" "$@"
fi

echo "pjeoffice: ferramenta '$nome' não encontrada." >&2
echo "disponíveis:" >&2
listar >&2
exit 1
