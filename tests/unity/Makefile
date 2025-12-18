CC = gcc
CFLAGS = -Wall -Wextra -std=gnu99 -D_GNU_SOURCE
INCLUDES = -I. -I..

# Sources
UNITY_SRC = unity.c
LIBKERNEL_SRC = ../../bibliotheque_kernel_userspace.c
TEST_V2_SRC = tests_v2.c

# Objets
UNITY_OBJ = unity.o
LIBKERNEL_OBJ = bibliotheque_kernel_userspace.o
TEST_V2_OBJ = tests_v2.o

# Exécutable
TARGET = run_tests_v2

# Règles par défaut
all: $(TARGET)
	@echo "✓ Compilation terminée!"

# Compilation de l'exécutable
$(TARGET): $(TEST_V2_OBJ) $(UNITY_OBJ) $(LIBKERNEL_OBJ)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "✓ Tests v2 compilés: ./$(TARGET)"

# Compilation des fichiers objets
%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Cas spécial pour bibliotheque_kernel_userspace.o depuis le répertoire parent
bibliotheque_kernel_userspace.o: ../../bibliotheque_kernel_userspace.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Nettoyage
clean:
	rm -f $(TARGET) $(TEST_V2_OBJ) $(UNITY_OBJ) $(LIBKERNEL_OBJ)
	@echo "✓ Nettoyage terminé"

.PHONY: all clean