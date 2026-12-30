#!/usr/bin/env python3
"""Confere os manifestos Flatpak antes de gastar tempo construindo.

Duas coisas: que cada manifesto é YAML válido com o mínimo que o
flatpak-builder exige, e que nenhuma fonte remota entra sem sha256. A segunda
é a que importa de verdade — uma fonte sem hash é um binário proprietário
baixado sem verificação, e o projeto inteiro depende de que isso não aconteça.
"""
import glob
import sys

try:
    import yaml
except ImportError:
    sys.exit("PyYAML não encontrado: pip install pyyaml (ou python3-pyyaml)")


def main() -> int:
    manifestos = sorted(glob.glob("*.yml") + glob.glob("drivers/*.yml"))
    if not manifestos:
        # Comparar contagens derivadas da mesma fonte passaria com zero dos
        # dois lados; o piso é absoluto de propósito.
        print("erro: nenhum manifesto encontrado", file=sys.stderr)
        return 1

    problemas = []
    for caminho in manifestos:
        with open(caminho) as f:
            try:
                d = yaml.safe_load(f)
            except yaml.YAMLError as e:
                problemas.append(f"{caminho}: YAML inválido: {e}")
                continue

        for campo in ("id", "modules"):
            if campo not in d:
                problemas.append(f"{caminho}: sem '{campo}'")

        for modulo in d.get("modules", []):
            if not isinstance(modulo, dict):
                continue
            for fonte in modulo.get("sources", []):
                if "url" in fonte and "sha256" not in fonte:
                    problemas.append(
                        f"{caminho}: módulo '{modulo.get('name')}': "
                        f"fonte remota sem sha256: {fonte['url']}"
                    )

        if "id" in d:
            print(f"ok  {caminho}  ({d['id']})")

    if problemas:
        print("\n".join(f"erro: {p}" for p in problemas), file=sys.stderr)
        return 1

    print(f"{len(manifestos)} manifestos conferidos")
    return 0


if __name__ == "__main__":
    sys.exit(main())
