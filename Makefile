# Construção e instalação do PJeOffice Pro em Flatpak.
APP        := br.jus.cnj.PJeOffice
MANIFESTO  := $(APP).yml
BUILD      := build-dir
REPO       := repo
RUNTIME    := 24.08

.PHONY: ajuda deps build install desinstalar limpar verificar lint release \
        driver-safesign driver-safenet driver-serproid drivers-desinstalar serproid

ajuda:
	@echo "make deps        instala o runtime e o SDK necessários"
	@echo "make build       constrói o pacote"
	@echo "make install     constrói e instala para o usuário"
	@echo "make lint        shellcheck e validação dos manifestos"
	@echo "make verificar   confere um pacote já instalado"
	@echo "make desinstalar remove o pacote"
	@echo "make limpar      apaga os artefatos de construção"
	@echo
	@echo "make driver-safesign        constrói e instala o driver SafeSign"
	@echo "make driver-safenet         constrói e instala o driver SafeNet"
	@echo "make driver-serproid        constrói e instala o driver SerproID"
	@echo "make drivers-desinstalar    remove as extensões de driver"
	@echo
	@echo "make serproid    abre o aplicativo SerproID (associar certificado)"

deps:
	flatpak install --user -y --noninteractive flathub \
	    org.freedesktop.Platform//$(RUNTIME) \
	    org.freedesktop.Sdk//$(RUNTIME) \
	    org.freedesktop.Sdk.Extension.openjdk11//$(RUNTIME)

build:
	flatpak-builder --user --force-clean --install-deps-from=flathub \
	    --repo=$(REPO) $(BUILD) $(MANIFESTO)

install:
	flatpak-builder --user --force-clean --install-deps-from=flathub \
	    --install $(BUILD) $(MANIFESTO)

driver-safesign:
	flatpak-builder --user --force-clean --install \
	    build-driver-safesign drivers/$(APP).Driver.SafeSign.yml

driver-safenet:
	flatpak-builder --user --force-clean --install \
	    build-driver-safenet drivers/$(APP).Driver.SafeNet.yml

driver-serproid:
	flatpak-builder --user --force-clean --install \
	    build-driver-serproid drivers/$(APP).Driver.SerproID.yml

# O SerproID é aplicativo mais biblioteca; é pelo aplicativo que se associa o
# certificado da nuvem, e ele só precisa ser aberto quando isso muda.
serproid:
	flatpak run --command=pjeoffice-ferramentas $(APP) serproid

drivers-desinstalar:
	-flatpak uninstall --user -y $(APP).Driver.SafeSign
	-flatpak uninstall --user -y $(APP).Driver.SafeNet
	-flatpak uninstall --user -y $(APP).Driver.SerproID

desinstalar:
	-flatpak uninstall --user -y $(APP)

limpar:
	rm -rf $(BUILD) build-driver-* .flatpak-builder $(REPO)

# Confere o pacote instalado pelo lado de fora: as portas do assinador e a
# camada PKCS#11 dentro do sandbox. Precisa do pacote já instalado.
verificar:
	@./tests/verificar.sh

# O mesmo que o job estático do CI roda, para dar o retorno antes do push.
lint:
	shellcheck src/*.sh drivers/*.sh tests/*.sh packaging/*.sh bin/release
	@python3 tests/conferir-manifestos.py
	@command -v appstreamcli >/dev/null 2>&1 && \
	    appstreamcli validate --no-net $(APP).metainfo.xml || \
	    echo "appstreamcli não encontrado; pulando a validação do metainfo"

# Confere, versiona, commita e cria a tag. Ver CONTRIBUTING.md.
release:
	@test -n "$(V)" || { echo "uso: make release V=0.2.0" >&2; exit 1; }
	@./bin/release "$(V)"
