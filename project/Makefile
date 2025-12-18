# Makefile — Versions séquentielle, OpenMP et MPI
CC = gcc
MPICC = mpicc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
OMPFLAGS = -fopenmp
INCS = -I include

SRC_DIR = src
BUILD_DIR = build
BIN_DIR = compile

# Sources séquentielles
SEQ_SRCS = $(SRC_DIR)/main_seq.c \
           $(SRC_DIR)/grid.c \
           $(SRC_DIR)/rle.c \
           $(SRC_DIR)/robot.c \
           $(SRC_DIR)/serveur.c \
           $(SRC_DIR)/utils.c

# Sources OpenMP
OMP_SRCS = $(SRC_DIR)/main_openmp.c \
           $(SRC_DIR)/grid.c \
           $(SRC_DIR)/rle_openmp.c \
           $(SRC_DIR)/robot.c \
           $(SRC_DIR)/serveur.c \
           $(SRC_DIR)/utils.c

# Sources MPI
MPI_SRCS = $(SRC_DIR)/main_mpi.c \
           $(SRC_DIR)/grid.c \
           $(SRC_DIR)/rle.c \
           $(SRC_DIR)/rle_mpi.c \
           $(SRC_DIR)/robot.c \
           $(SRC_DIR)/serveur.c \
           $(SRC_DIR)/utils.c

# Objets séquentiels
SEQ_OBJS = $(BUILD_DIR)/seq_main_seq.o \
           $(BUILD_DIR)/seq_grid.o \
           $(BUILD_DIR)/seq_rle.o \
           $(BUILD_DIR)/seq_robot.o \
           $(BUILD_DIR)/seq_serveur.o \
           $(BUILD_DIR)/seq_utils.o

# Objets OpenMP
OMP_OBJS = $(BUILD_DIR)/omp_main_openmp.o \
           $(BUILD_DIR)/omp_grid.o \
           $(BUILD_DIR)/omp_rle_openmp.o \
           $(BUILD_DIR)/omp_robot.o \
           $(BUILD_DIR)/omp_serveur.o \
           $(BUILD_DIR)/omp_utils.o

# Objets MPI
MPI_OBJS = $(BUILD_DIR)/mpi_main_mpi.o \
           $(BUILD_DIR)/mpi_grid.o \
           $(BUILD_DIR)/mpi_rle.o \
           $(BUILD_DIR)/mpi_rle_mpi.o \
           $(BUILD_DIR)/mpi_robot.o \
           $(BUILD_DIR)/mpi_serveur.o \
           $(BUILD_DIR)/mpi_utils.o

# Binaires
SEQ_BIN = $(BIN_DIR)/main_seq
OMP_BIN = $(BIN_DIR)/main_openmp
MPI_BIN = $(BIN_DIR)/main_mpi

.PHONY: all
all: seq openmp mpi

.PHONY: seq
seq: $(BUILD_DIR) $(BIN_DIR) $(SEQ_OBJS)
	$(CC) $(CFLAGS) $(SEQ_OBJS) -o $(SEQ_BIN) -lm
	@echo "✅ Binaire séquentiel : $(SEQ_BIN)"

.PHONY: openmp
openmp: $(BUILD_DIR) $(BIN_DIR) $(OMP_OBJS)
	$(CC) $(CFLAGS) $(OMPFLAGS) $(OMP_OBJS) -o $(OMP_BIN) -lm
	@echo "✅ Binaire OpenMP : $(OMP_BIN)"

.PHONY: mpi
mpi: $(BUILD_DIR) $(BIN_DIR) $(MPI_OBJS)
	$(MPICC) $(CFLAGS) $(MPI_OBJS) -o $(MPI_BIN) -lm
	@echo "✅ Binaire MPI : $(MPI_BIN)"

# Règles de compilation pour les objets séquentiels
$(BUILD_DIR)/seq_%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCS) -c $< -o $@

# Règles de compilation pour les objets OpenMP
$(BUILD_DIR)/omp_%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $(OMPFLAGS) $(INCS) -c $< -o $@

# Règles de compilation pour les objets MPI
$(BUILD_DIR)/mpi_%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(MPICC) $(CFLAGS) $(INCS) -c $< -o $@

# Création des répertoires
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Exécution séquentielle
.PHONY: run
run: seq
	./$(SEQ_BIN) data/config.txt

# Exécution OpenMP
.PHONY: run_omp
run_omp: openmp
	./$(OMP_BIN) data/config.txt

# Exécution MPI
.PHONY: run_mpi
run_mpi: mpi
	mpirun -np 4 ./$(MPI_BIN) data/config.txt

# Tests MPI avec différents nombres de processus
.PHONY: test_mpi
test_mpi: mpi
	@echo "\n=== Test avec 2 processus (1 master + 1 robot) ==="
	mpirun -np 2 ./$(MPI_BIN) data/config.txt
	@echo "\n=== Test avec 4 processus (1 master + 3 robots) ==="
	mpirun -np 4 ./$(MPI_BIN) data/config.txt
	@echo "\n=== Test avec 6 processus (1 master + 5 robots) ==="
	mpirun -np 6 ./$(MPI_BIN) data/config.txt

# Nettoyage complet
.PHONY: clean
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo "🧹 Nettoyage terminé."

# Nettoyage sélectif
.PHONY: clean_seq
clean_seq:
	rm -f $(BUILD_DIR)/seq_*.o $(SEQ_BIN)
	@echo "🧹 Version séquentielle nettoyée."

.PHONY: clean_omp
clean_omp:
	rm -f $(BUILD_DIR)/omp_*.o $(OMP_BIN)
	@echo "🧹 Version OpenMP nettoyée."

.PHONY: clean_mpi
clean_mpi:
	rm -f $(BUILD_DIR)/mpi_*.o $(MPI_BIN)
	@echo "🧹 Version MPI nettoyée."

# Aide
.PHONY: help
help:
	@echo "═══════════════════════════════════════════════════════"
	@echo "          MAKEFILE - PROJET HPC"
	@echo "═══════════════════════════════════════════════════════"
	@echo ""
	@echo "📦 Compilation:"
	@echo "  make all       - Compile tout (seq, openmp, mpi)"
	@echo "  make seq       - Compile version séquentielle"
	@echo "  make openmp    - Compile version OpenMP"
	@echo "  make mpi       - Compile version MPI"
	@echo ""
	@echo "▶️  Exécution:"
	@echo "  make run       - Exécute version séquentielle"
	@echo "  make run_omp   - Exécute version OpenMP"
	@echo "  make run_mpi   - Exécute version MPI (4 processus)"
	@echo "  make test_mpi  - Test MPI avec 2, 4 et 6 processus"
	@echo ""
	@echo "🧹 Nettoyage:"
	@echo "  make clean     - Nettoie tous les fichiers compilés"
	@echo "  make clean_seq - Nettoie uniquement la version séquentielle"
	@echo "  make clean_omp - Nettoie uniquement la version OpenMP"
	@echo "  make clean_mpi - Nettoie uniquement la version MPI"
	@echo ""
	@echo "💡 Exemples d'utilisation:"
	@echo "  mpirun -np 2 ./$(MPI_BIN) data/config.txt"
	@echo "  mpirun -np 8 ./$(MPI_BIN) data/config.txt"
	@echo "  OMP_NUM_THREADS=4 ./$(OMP_BIN) data/config.txt"
	@echo ""
	@echo "═══════════════════════════════════════════════════════"
