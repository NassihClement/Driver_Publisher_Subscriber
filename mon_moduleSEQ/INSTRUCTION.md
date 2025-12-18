# Driver Simulé Publisher/Subscriber - Version Kernel

## 📁 Structure des fichiers

```
.
├── driver.h                  # Header avec les structures
├── bibliotheque_kernel.c     # Vos fonctions adaptées au kernel
├── mon_module.c              # Driver principal avec scénario automatique
├── Makefile                  # Compilation
└── README.md                 # Ce fichier
```

## 🚀 Compilation

```bash
make
```

Cela génère `mon_module.ko` (le module kernel)

## 📥 Chargement du module

```bash
sudo insmod mon_module.ko
```

**Ce qui se passe automatiquement** :
1. ✅ Création du canal avec 5 catégories
2. ✅ Publisher crée les catégories : Science, Literature, History, Technology, Art
3. ✅ Publisher écrit un message dans chaque catégorie
4. ✅ 5 Subscribers lisent les messages (comme dans votre main.c) :
   - Subscriber 0 lit catégorie 0
   - Subscriber 1 lit catégories 0-1
   - Subscriber 2 lit catégories 0-2
   - Subscriber 3 lit catégories 0-3
   - Subscriber 4 lit catégories 0-4
5. ✅ Création des devices `/dev/mon_piloto_0` à `/dev/mon_piloto_4`

## 📊 Voir les logs du scénario

```bash
dmesg | tail -100
```

Vous verrez :
```
mon_module: *** Module chargé ***
mon_module: Initializing canal...
========================================
     DÉBUT DU SCÉNARIO AUTOMATIQUE     
========================================

=== PHASE 1: Publisher creates categories ===
mon_module: Category 'Science' created (fd=0)
mon_module: Category 'Literature' created (fd=1)
...

=== PHASE 2: Publisher writes messages ===
mon_module: Publisher wrote "Message from publisher for category Science" in category 'Science' (45 bytes)
...

=== PHASE 3: Subscribers read messages ===
--- Subscriber 0 (subscribed to 1 categories) ---
mon_module: Subscriber 0 received message (45 bytes) from category 'Science': Message from publisher for category Science
...
```

## 🔍 Interagir avec les devices

### Voir le contenu d'une catégorie
```bash
cat /dev/mon_piloto_0    # Catégorie Science
cat /dev/mon_piloto_1    # Catégorie Literature
```

Puis vérifier les logs :
```bash
dmesg | tail -10
```

### Essayer d'écrire (sera refusé)
```bash
echo "test" > /dev/mon_piloto_0
# Retourne une erreur : Read-only after init
```

## 🗑️ Déchargement du module

```bash
sudo rmmod mon_module
```

## 🔄 Raccourcis make

```bash
make load      # Charge le module
make unload    # Décharge le module
make reload    # Décharge puis recharge
make log       # Affiche dmesg
make test      # reload + log (pratique pour tester)
make clean     # Nettoie les fichiers compilés
```

## 🔧 Workflow de développement

```bash
# 1. Modifier le code
nano mon_module.c

# 2. Recompiler
make clean
make

# 3. Tester
make test

# 4. Voir les résultats
dmesg | tail -100
cat /dev/mon_piloto_0
```

## 📋 Vérifications

### Vérifier que le module est chargé
```bash
lsmod | grep mon_module
```

### Vérifier que les devices existent
```bash
ls -l /dev/mon_piloto_*
```

Devrait afficher :
```
crw------- 1 root root 240, 0 Dec 18 10:00 /dev/mon_piloto_0
crw------- 1 root root 240, 1 Dec 18 10:00 /dev/mon_piloto_1
crw------- 1 root root 240, 2 Dec 18 10:00 /dev/mon_piloto_2
crw------- 1 root root 240, 3 Dec 18 10:00 /dev/mon_piloto_3
crw------- 1 root root 240, 4 Dec 18 10:00 /dev/mon_piloto_4
```

### Voir les infos du module
```bash
modinfo mon_module.ko
```

## 🎯 Différences avec votre main.c

| Aspect | main.c (V1) | mon_module.c (V2) |
|--------|-------------|-------------------|
| **Exécution** | Userspace | Kernel space |
| **Mémoire** | `malloc/free` | `kmalloc/kfree` |
| **Logs** | `printf` | `printk` + `dmesg` |
| **Threads** | `pthread` | Séquentiel (dans init) |
| **Compilation** | `gcc` | `make` (module kernel) |
| **Lancement** | `./main` | `insmod mon_module.ko` |

## ⚠️ Notes importantes

1. **Permissions root** : Toutes les commandes `insmod/rmmod/cat /dev/...` nécessitent `sudo`

2. **Scénario unique** : Le scénario s'exécute UNE FOIS au chargement du module. Pour le rejouer, faites `make reload`

3. **Devices read-only** : Après l'init, les devices sont en lecture seule. Vous pouvez modifier `device_write()` si vous voulez permettre l'écriture

4. **Débogage** : Utilisez `printk` dans le code et `dmesg` pour voir les logs

## 🐛 Dépannage

### Erreur : "Invalid module format"
```bash
make clean
make
```

### Erreur : "Device or resource busy"
```bash
sudo rmmod mon_module
make reload
```

### Les devices n'apparaissent pas
```bash
# Vérifier les permissions
sudo chmod 666 /dev/mon_piloto_*
```

### Voir tous les messages kernel
```bash
dmesg -w    # Mode "watch" en temps réel
```