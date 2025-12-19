# Projet de Bibliothèque de Communication (Simulateur Canal)

[cite_start]Ce logiciel implémente une couche d'abstraction permettant de gérer des échanges de messages entre des **Publishers** (éditeurs) et des **Subscribers** (abonnés) à travers un système de **catégories** (ou topics), simulant le comportement d'un système de fichiers POSIX.

---

## 1. Conception du logiciel

### Architecture des Données
Le logiciel repose sur une structure hiérarchique définie dans `driver.h` :
* **Canal (`canal`)** : La structure centrale qui gère un tableau de catégories et l'indexation des ressources.
* **Catégorie (`category`)** : Simule un "fichier". Elle possède un nom, des permissions (`mode_t`), un état d'ouverture et un message courant.
* **Message (`message`)** : Contient le texte brut, sa longueur et un lien vers sa catégorie d'origine.
* **Acteurs** : Des structures `publisher` et `subscriber` permettent de modéliser les droits et les abonnements des processus/threads.

### Principes de Fonctionnement
* [cite_start]**Simulation de File Descriptors** : Les fonctions `open_biblio`, `read_biblio` et `write_biblio` utilisent des entiers (index du tableau) pour simuler des descripteurs de fichiers.
* **Gestion des accès** : 
    * [cite_start]Une catégorie ne peut pas avoir plus de **4 lecteurs simultanés** (limite `EUSERS`).
    * [cite_start]Les permissions sont vérifiées (ex: `S_IROTH` pour la lecture par autrui).
* **Concurrence** : Le logiciel est conçu pour être "thread-safe" dans un contexte de démonstration, utilisant la bibliothèque `pthread` pour faire fonctionner simultanément les éditeurs et les abonnés.

---

## 2. Processus de production de code, compilation et exploitation

### Prérequis
* Compilateur **GCC**.
* Bibliothèque standard **POSIX** (pthreads).
* Framework **Unity** (fourni pour les tests unitaires).

### Compilation
Un `Makefile` est fourni pour automatiser la production :
* **Pour compiler l'exécutable principal :**
    ```bash
    make
    ```
* **Pour nettoyer les fichiers objets :**
    ```bash
    make clean
    ```

### Tests Unitaires
Le projet utilise le framework Unity pour valider les exigences fonctionnelles (erreurs `errno`, limites de lecteurs, permissions).
Pour compiler et lancer la suite de tests :
```bash
gcc -o run_tests tests/unity/tests_v1.c tests/unity/unity.c bibliotheque.c -I. -Itests/unity
./run_tests