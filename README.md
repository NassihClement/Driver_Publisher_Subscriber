# Projet de Bibliothèque de Communication (Simulateur de Canal)

Ce logiciel implémente une couche d’abstraction permettant de gérer des échanges de messages entre des **Publishers (éditeurs)** et des **Subscribers (abonnés)**.  
Le système repose sur une gestion de catégories (*topics*) simulant le comportement d’un système de fichiers POSIX.

---

## 1. Documentation du logiciel livré

Le logiciel est composé des fichiers suivants :

- **Logique métier (`bibliotheque.c`)**  
  Implémente les fonctions de manipulation du canal : ouverture, lecture, écriture et fermeture.

- **Définitions techniques (`driver.h`)**  
  Définit les structures de données (`canal`, `category`, `message`, `subscriber`, `publisher`) ainsi que les prototypes des fonctions.

- **Programme principal (`main.c`)**  
  Simule un environnement multi-threadé avec un éditeur et plusieurs abonnés.

- **Suite de tests (`tests_v1.c`)**  
  Ensemble de tests unitaires basés sur le framework **Unity** pour valider les exigences fonctionnelles.

- **Gestion de version (`git_push.sh`)**  
  Script automatisant l’ajout, le commit et le push vers un dépôt Git.

- **Compilation (`Makefile`)**  
  Automatise la production de l’exécutable et la gestion des dépendances.

---

## 2. Conception du logiciel

Le système repose sur une structure globale nommée `canal` qui centralise l’accès aux ressources.

### Structures de données

- **canal**  
  Gère un tableau de catégories, le nombre total de catégories et l’index du prochain emplacement libre.

- **category**  
  Simule un fichier avec :
  - un nom,
  - un état d’ouverture,
  - un compteur de processus actifs,
  - des permissions (`mode_t`),
  - un message stocké.

- **message**  
  Contient le contenu textuel, la longueur et la catégorie associée.

### Contraintes et sécurité

- **Limite de lecture**  
  Une catégorie ne peut accepter plus de **4 abonnés simultanés en lecture** (erreur `EUSERS`).

- **Taille des messages**  
  Les messages sont strictement limités à une taille **inférieure à 1024 octets**.

- **Gestion des accès**  
  Les opérations de lecture et d’écriture sont soumises à la vérification des masques de permissions  
  (`S_IRUSR`, `S_IWUSR`, `S_IROTH`, etc.) définis lors de la création.

---

## 3. Processus de production, compilation et exploitation

Le cycle de développement repose sur une compilation automatisée et une validation rigoureuse.

### Compilation

Le `Makefile` définit les règles suivantes :

- `make`  
  Compile l’exécutable `main` à partir des sources `main.c` et `bibliotheque.c`.

- `make debug`  
  Ajoute les symboles de débogage.

- `make clean`  
  Supprime les fichiers objets et l’exécutable produit.

### Suite de tests unitaires

Le fichier `tests_v1.c` valide **21 points critiques** du logiciel.

Pour exécuter les tests :

```bash
gcc -o run_tests tests/unity/tests_v1.c tests/unity/unity.c bibliotheque.c -I. -Itests/unity
./run_tests
