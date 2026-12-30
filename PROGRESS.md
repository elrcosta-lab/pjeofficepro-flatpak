# PROGRESSO — Flatpak PJeOffice Pro (tray/autostart/instância única)

## Barra de referência
- Zoom Flatpak oficial `us.zoom.Zoom` (instalado localmente), comparado diretamente.
- Checks mensuráveis: `flatpak-builder-lint` manifest limpo + autostart no login, tray presente, fechar→tray, reabrir→tray, instância única nos dois apps.

## Peças
- [x] 1. Manifest/runtime — runtime 26.08, lint manifest limpo
- [x] 2. Autostart (portal de background) — entrada criada via portal, Exec correto
- [x] 3. Tray (SNI nativo via auxiliar) — SNI registrado, sem XEmbed, processo persiste
- [x] 4. Portal de background — integrado ao lançador
- [x] 5. Instância única — segundo lançamento não derruba o anterior (mesmo PID)
- [x] 6. Empacotamento — instalador, README e metainfo atualizados

## Estado
- Papel atual: VALIDATOR
- Status: CONCLUIDO
- Último checkpoint git: pendente commit final
- App instalado e testado:
  - porta 8800 responde 200
  - autostart criado via portal (`Exec=flatpak run br.jus.cnj.PJeOffice`)
  - SNI presente (`:1.x/StatusNotifierItem`)
  - sem XEmbed legado
  - instância única não destrutiva
  - `flatpak-builder-lint manifest` limpo

## Verificação final
- Manifest lint: limpo.
- Buidir/repo lint: apenas avisos de mídia hospedada externamente (screenshots), não bloqueantes para o manifest.