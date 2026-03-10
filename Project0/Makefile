# ==============================================
# MAKEFILE PRINCIPAL - Auto-detecta o sistema
# Comandos: make, make mac make linux
# ==============================================

# Detectar sistema atual
UNAME_S := $(shell uname -s)

# Regras principais
.PHONY: all mac linux clean help

# 'make' sem argumentos compila para o sistema atual
all:
ifeq ($(UNAME_S),Darwin)
	@make -f Makefile.mac BIN=primalskyway
else
	@make -f Makefile.linux BIN=primalskyway
endif
	@echo "\nPara correr o jogo use: ./primalskyway\n"

# Compilar especificamente para macOS
mac:
	@make -f Makefile.mac BIN=primalskyway
	@echo "\nPara correr o jogo use: ./primalskyway\n"

# Compilar especificamente para Linux
linux:
	@make -f Makefile.linux BIN=primalskyway
	@echo "\nPara correr o jogo use: ./primalskyway\n"

# Limpar todos os builds
clean:
	-@make -f Makefile.mac clean 2>/dev/null || true
	-@make -f Makefile.win clean 2>/dev/null || true
	-@make -f Makefile.linux clean 2>/dev/null || true
	@rm -f primalskyway primalskyway.exe platformer3D platformer3D.exe *.o 2>/dev/null || true

# Mostrar ajuda
help:
	@echo "=== COMANDOS DISPONÍVEIS ==="
	@echo "make       - Compila para sistema atual"
	@echo "make mac   - Compila para macOS"
	@echo "make win   - Compila para Windows"
	@echo "make linux - Compila para Linux"
	@echo "make clean - Limpa todos os builds"
	@echo "make help  - Mostra esta ajuda"
	@echo "============================="