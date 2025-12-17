# Makefile pour compiler main.c avec bibliotheque.c et driver.h

# Variables
CC = gcc
CFLAGS = -Wall -std=c99 -g
TARGET = main
SOURCES = main.c bibliotheque.c
HEADERS = driver.h
OBJECTS = $(SOURCES:.c=.o)
LIBS = -lpthread

# Règle par défaut
all: $(TARGET)

# Compilation de l'exécutable principal
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS)

# Compilation des fichiers objets
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Nettoyage des fichiers générés
clean:
	rm -f $(OBJECTS) $(TARGET)

# Nettoyage complet
distclean: clean
	rm -f *~

# Compilation avec informations de débogage
debug: CFLAGS += -DDEBUG
debug: $(TARGET)

# Règles pour forcer la recompilation
.PHONY: all clean distclean debug

# Dépendances explicites
main.o: main.c driver.h
bibliotheque.o: bibliotheque.c driver.h