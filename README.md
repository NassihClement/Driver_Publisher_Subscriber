Groupe : Ipad kids
- Dihia Amziani : Responsable test et validation
- Alexandre Coute : Responsable intégration
- Reda Lahdoudi : Responsable développement
- Clement Nassih : Responsable de la gestion des versions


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

- **Script d’exécution (`run_demo.sh`)**  
  Script shell qui nettoie, compile le projet via le `Makefile`, puis lance automatiquement le programme principal (`main`) si la compilation réussit.

- **Script de tests (`run_tests.sh`)**  
  Script shell permettant de compiler et d’exécuter la suite de tests unitaires basée sur **Unity**, en liant directement les fichiers de test et la logique métier.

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

Les tests vérifient notamment :

- la gestion des erreurs `errno` (`ENOENT`, `EEXIST`, etc.),
- l’intégrité des données lues,
- le respect des contraintes fonctionnelles.

---

## 4. Mode d’emploi du logiciel

L’interaction avec le système se fait via une **API normalisée**.

### API disponible

| Fonction        | Description |
|-----------------|-------------|
| `open_biblio`   | Ouvre ou crée une catégorie. Supporte `O_RDONLY`, `O_WRONLY`, `O_CREAT`. |
| `write_biblio`  | Écrit un message dans la catégorie. Libère automatiquement la mémoire du message précédent avant allocation. |
| `read_biblio`   | Lit le contenu de la catégorie dans un buffer si les permissions et la taille demandée sont valides. |
| `close_biblio`  | Décrémente le nombre de processus actifs et ferme la catégorie lorsque ce nombre atteint zéro. |

---

### Codes d’erreurs (`errno`)

Le logiciel utilise les codes d’erreurs standards suivants :

- `EUSERS` : limite de lecteurs atteinte (4 maximum).
- `EINVAL` : argument invalide (permissions incorrectes, taille de message < 1, etc.).
- `EMSGSIZE` : taille du message incorrecte ou supérieure à 1024 octets.
- `EACCES` : permission de lecture ou d’écriture refusée.

---

## 5. Exemples d’utilisation

Le fichier `main.c` illustre une utilisation concrète avec des **threads POSIX**.

### Scénario de démonstration

#### Initialisation

- Allocation de la structure `my_canal`
- Création de 5 catégories :
  - Science
  - Literature
  - History
  - Technology
  - Art

#### Phase d’édition (Publisher)

Un thread `publisher_task` :

- crée les catégories,
- les ouvre en écriture,
- publie un message spécifique,
- puis les referme.

#### Phase d’abonnement (Subscriber)

- Cinq threads `subscriber_activity` sont lancés.
- Chaque abonné `i` s’abonne et tente de lire les messages des catégories `0` à `i`.

---

## Exécution du programme

```bash
make
./main
```

## Exigences et Tests

Cette section décrit la correspondance entre les exigences fonctionnelles (V1-EX) et les tests unitaires implémentés dans `tests_v1.c`.

| Exigence | Nom du test (`tests_v1.c`) | Description du TEST | FONCTIONNE |
|---------|----------------------------|----------------------|------|
| V1-E1 | `test_v1_e1_publisher_ouverture_existante` | Vérifie qu'un publisher peut ouvrir une catégorie déjà existante avec le flag `O_WRONLY` | ✅ |
| V1-E2 | `test_v1_e2_subscriber_ouverture_existante` | Vérifie qu'un subscriber peut ouvrir une catégorie déjà existante avec le flag `O_RDONLY` | ✅ |
| V1-E3 | `test_v1_e3_limite_max_subscribers` | Simule l'ouverture par 4 subscribers (succès), puis une 5ᵉ ouverture qui doit échouer (`-1`, `errno = EUSERS`) | ✅ |
| V1-E4 | `test_v1_e4_lecture_seulement` | Crée une catégorie en lecture seule et vérifie l'échec ou le respect des permissions | ✅ |
| V1-E4 | `test_v1_e4_ecriture_seulement` | Crée une catégorie en écriture seule et vérifie le respect des permissions `p_mode` | ✅ |
| V1-E4 | `test_v1_e4_aucun_droit` | Crée une catégorie sans droits (`0000`) et vérifie le refus ou le comportement Unix attendu | ✅ |
| V1-E5 | `test_v1_e5_ouverture_inexistante_subscriber_echoue` | Vérifie que l'ouverture `O_RDONLY` d'une catégorie inexistante retourne `-1` et `ENOENT` | ✅ |
| V1-E5 | `test_v1_e5_ouverture_publisher_inexistante_echoue` | Vérifie que l'ouverture `O_WRONLY` d'une catégorie inexistante retourne `-1` et `ENOENT` | ✅ |
| V1-E6 | `test_v1_e6_options_invalides_rejet` | Vérifie que l'utilisation d'options invalides (`O_RDWR`) est rejetée | ✅ |
| V1-E7 | `test_v1_e7_publisher_creation_et_retour_descripteur` | Vérifie que `O_CREAT` crée la catégorie et retourne un descripteur valide | ✅ |
| V1-E8 | `test_v1_e8_creation_impossible_si_existe` | Vérifie que `O_CREAT` échoue si la catégorie existe déjà (`EEXIST`) | ✅ |
| V1-E9 | `test_v1_e9_ioctl_toujours_echec_fd_invalide` | Vérifie que `ioctl` retourne `-1` avec un descripteur invalide | ✅ |
| V1-E9 | `test_v1_e9_ioctl_toujours_echec_descripteur_valide` | Vérifie que `ioctl` retourne toujours `-1`, même sur un descripteur valide | ✅ |
| V1-E10 | `test_v1_e10_close_succes_retourne_zero` | Vérifie que `close` sur un descripteur valide retourne `0` | ✅ |
| V1-E11 | `test_v1_e11_aucun_fichier_ouvert` | Appelle `close` sur un descripteur arbitraire et vérifie l'échec | ✅ |
| V1-E11 | `test_v1_e11_fichier_close_apres_close` | Ferme deux fois le même descripteur et vérifie l'échec de la seconde fermeture | ✅ |
| V1-E12 | `test_v1_e12_write_succes_retourne_taille` | Vérifie que `write` retourne exactement la taille écrite | ✅ |
| V1-E12 | `test_v1_e12_write_echec_si_taille_incorrecte` | Déclare une taille incorrecte et vérifie l'échec de `write` | ✅ |
| V1-E13 | `test_v1_e13_write_taille_nulle` | Appelle `write` avec une taille nulle et vérifie l'échec | ✅ |
| V1-E14 | `test_v1_e14_write_apres_close` | Tente d'écrire après fermeture et vérifie l'erreur `EBADF` | ✅ |
| V1-E15 | `test_v1_e15_read_verification_contenu` | Écrit `"SecretData123"`, lit via un subscriber et compare le contenu | ✅ |
| V1-E16 | `test_v1_e16_read_taille_trop_petite` | Appelle `read` avec une taille de buffer nulle et vérifie l'échec | ✅ |
| V1-E17 | `test_v1_e17_read_fichier_inexistant` | Tente de lire depuis un descripteur inexistant | ✅ |
| V1-E17 | `test_v1_e17_read_file_closed` | Tente de lire depuis un descripteur déjà fermé (`EBADF`) | ✅ |
| V1-E18 | `test_v1_e18_read_echec_taille_incorrecte` | Demande une taille de lecture supérieure au message réel | ✅ |
| V1-E19 | `test_v1_e19_taille_max_limite_write` | Tente d'écrire un message de 1024 octets et vérifie le refus | ✅ |
| V1-E19 | `test_v1_e19_read_taille_max_limite_read` | Tente de lire avec une taille de 1024 octets et vérifie le refus | ✅ |
| V1-E20 | `test_v1_e20_publisher_multi_categories` | Écrit dans plusieurs catégories pour vérifier leur indépendance | ✅ |
| V1-E20 | `test_v1_e20_read_plusieurs_categories` | Vérifie qu'un subscriber peut lire plusieurs catégories distinctes | ✅ |
| V1-E21 | `test_v1_e21_read_succes_taille` | Vérifie que `read` retourne exactement le nombre d'octets lus | ✅ |
| V1-E22 | *(intégré dans tous les tests)* | Vérifie que `errno` est correctement positionné lors des échecs | ✅ |


