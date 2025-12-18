# Driver Publisher/Subscriber - Version Interactive

## 🎯 Concept

Cette version permet aux **programmes userspace** (publisher et subscriber) d'interagir avec le **driver kernel** via les fichiers `/dev/mon_piloto_X`.

```
┌─────────────────────────────────────┐
│      USER SPACE                     │
│                                     │
│  ./publisher          ./subscriber  │
│  write("/dev/...")    read("/dev...")│
└──────────────┬──────────────────────┘
               │ syscalls (open/read/write/close)
┌──────────────▼──────────────────────┐
│      KERNEL SPACE                   │
│                                     │
│   mon_module.ko                     │
│   device_write() → write_biblio()   │
│   device_read()  → read_biblio()    │
│   device_open()  → open_biblio()    │
└─────────────────────────────────────┘
```

---

## 📁 Structure des fichiers

```
.
├── driver.h                  # Header (structures)
├── bibliotheque_kernel.c     # Vos fonctions (kernel)
├── mon_module.c              # Driver kernel (V2 - interactive)
├── publisher.c               # Programme publisher (userspace)
├── subscriber.c              # Programme subscriber (userspace)
├── Makefile                  # Compilation + tests automatiques
└── README.md                 # Ce fichier
```

---

## 🚀 Installation et compilation

### 1. Compiler tout
```bash
make
```
Cela compile :
- `mon_module.ko` (module kernel)
- `publisher` (programme userspace)
- `subscriber` (programme userspace)

### 2. Charger le module
```bash
make load
```
Ou manuellement :
```bash
sudo insmod mon_module.ko
```

**Le module crée automatiquement :**
- Les 5 catégories : Science, Literature, History, Technology, Art
- Les 5 devices : `/dev/mon_piloto_0` à `/dev/mon_piloto_4`

---

## 🎮 Utilisation

### Option 1 : Test automatique (comme votre main.c)

```bash
make test
```

**Ce qui se passe** :
1. Le module est rechargé
2. 5 subscribers démarrent en arrière-plan (IDs 0-4)
3. Le publisher écrit dans les 5 catégories
4. Chaque subscriber lit ses catégories :
   - Subscriber 0 → lit catégorie 0
   - Subscriber 1 → lit catégories 0-1
   - Subscriber 2 → lit catégories 0-2
   - Subscriber 3 → lit catégories 0-3
   - Subscriber 4 → lit catégories 0-4
5. Les logs kernel s'affichent

### Option 2 : Test simple (1 publisher + 1 subscriber)

```bash
make test-simple
```

---

## 📝 Utilisation manuelle

### Lancer le publisher
```bash
./publisher
```

**Sortie** :
```
========================================
      PUBLISHER STARTING
========================================

[Publisher] Opening device /dev/mon_piloto_0 (category: Science)...
[Publisher] ✓ Wrote 45 bytes to Science: "Message from publisher for category Science"

[Publisher] Opening device /dev/mon_piloto_1 (category: Literature)...
[Publisher] ✓ Wrote 50 bytes to Literature: "Message from publisher for category Literature"

...
```

### Lancer des subscribers

**Subscriber 0** (lit catégorie 0 uniquement) :
```bash
./subscriber 0
```

**Subscriber 2** (lit catégories 0, 1, 2) :
```bash
./subscriber 2
```

**Sortie** :
```
========================================
   SUBSCRIBER 2 STARTING
========================================
Subscribed to 3 categories:
  - Science (/dev/mon_piloto_0)
  - Literature (/dev/mon_piloto_1)
  - History (/dev/mon_piloto_2)

[Subscriber 2] ✓ Received 45 bytes from Science:
                 "Message from publisher for category Science"
[Subscriber 2] ✓ Received 50 bytes from Literature:
                 "Message from publisher for category Literature"
...
```

---

## 🔍 Voir les logs kernel

```bash
make log
```

Ou :
```bash
dmesg | tail -30
```

**Exemple de logs** :
```
mon_module: [OPEN] Device 0 (Science) opened for WRITING
mon_module: [WRITE] 45 bytes written to category 'Science'
mon_module: [CLOSE] Device closed (category 'Science')

mon_module: [OPEN] Device 0 (Science) opened for READING
mon_module: Reading message: Message from publisher for category Science
mon_module: [READ] 45 bytes read from category 'Science': Message from publisher for category Science
```

---

## 🎯 Scénarios possibles

### Scénario 1 : Ordre classique (publisher puis subscribers)

**Terminal 1 - Charger le module** :
```bash
make load
```

**Terminal 2 - Publisher** :
```bash
./publisher
```

**Terminal 3, 4, 5... - Subscribers** :
```bash
./subscriber 0
./subscriber 1
./subscriber 2
```

### Scénario 2 : Subscribers en attente (comme des daemons)

**Terminal 1** :
```bash
make load
```

**Terminaux 2-6 - Lancer les subscribers AVANT le publisher** :
```bash
# Terminal 2
./subscriber 0 &

# Terminal 3
./subscriber 1 &

# Terminal 4
./subscriber 2 &

# etc.
```

**Terminal 7 - Publisher** :
```bash
sleep 2  # Attendre que les subscribers soient prêts
./publisher
```

Les subscribers liront les messages dès que le publisher les écrit !

### Scénario 3 : Lecture multiple

Plusieurs subscribers peuvent lire la même catégorie :
```bash
# Terminal 1
./subscriber 0 &

# Terminal 2
./subscriber 1 &   # Lit aussi catégorie 0

# Terminal 3
./subscriber 2 &   # Lit aussi catégorie 0

# Publisher
./publisher
```

---

## 🔧 Commandes make pratiques

```bash
make                # Compile tout
make module         # Compile seulement le module kernel
make userspace      # Compile seulement publisher/subscriber

make load           # Charge le module
make unload         # Décharge le module
make reload         # Décharge puis recharge

make test           # Test complet (5 subscribers)
make test-simple    # Test simple (1 subscriber)
make log            # Affiche les logs kernel

make status         # Affiche l'état (module chargé? devices créés?)
make read-device    # Lit manuellement /dev/mon_piloto_0

make clean          # Nettoie les fichiers compilés
make clean-all      # Clean + unload

make help           # Affiche l'aide
```

---

## 🔍 Vérifications

### Vérifier que le module est chargé
```bash
lsmod | grep mon_module
```

### Vérifier que les devices existent
```bash
ls -l /dev/mon_piloto_*
```

**Devrait afficher** :
```
crw-rw-rw- 1 root root 240, 0 Dec 18 10:00 /dev/mon_piloto_0
crw-rw-rw- 1 root root 240, 1 Dec 18 10:00 /dev/mon_piloto_1
...
```

### Si problème de permissions
```bash
make fix-permissions
```
Ou manuellement :
```bash
sudo chmod 666 /dev/mon_piloto_*
```

---

## 📊 Mapping Device ↔ Catégorie

| Device | Minor | Catégorie | Index |
|--------|-------|-----------|-------|
| `/dev/mon_piloto_0` | 0 | Science | 0 |
| `/dev/mon_piloto_1` | 1 | Literature | 1 |
| `/dev/mon_piloto_2` | 2 | History | 2 |
| `/dev/mon_piloto_3` | 3 | Technology | 3 |
| `/dev/mon_piloto_4` | 4 | Art | 4 |

---

## 🎓 Comment ça fonctionne ?

### 1. Publisher écrit un message

```c
// Dans publisher.c
int fd = open("/dev/mon_piloto_0", O_WRONLY);
write(fd, "Hello", 5);
close(fd);
```

**Ce qui se passe** :
1. `open()` → kernel appelle `device_open()` → appelle `open_biblio("Science", O_WRONLY, 0)`
2. `write()` → kernel appelle `device_write()` → copie les données depuis userspace → appelle `write_biblio(fd, "Hello", 5)`
3. `close()` → kernel appelle `device_release()` → appelle `close_biblio(fd)`

### 2. Subscriber lit le message

```c
// Dans subscriber.c
int fd = open("/dev/mon_piloto_0", O_RDONLY);
char buf[100];
int n = read(fd, buf, 100);
printf("Received: %s\n", buf);
close(fd);
```

**Ce qui se passe** :
1. `open()` → kernel appelle `device_open()` → appelle `open_biblio("Science", O_RDONLY, 0)`
2. `read()` → kernel appelle `device_read()` → appelle `read_biblio(fd, kernel_buf, size)` → copie vers userspace
3. `close()` → kernel appelle `device_release()` → appelle `close_biblio(fd)`

---

## 🆚 Différences V1 vs V2

| Aspect | V1 (main.c) | V2 (interactive) |
|--------|-------------|------------------|
| **Exécution** | Tout dans main() | Publisher et Subscriber séparés |
| **Threads** | pthread | Processus distincts |
| **Communication** | Mémoire partagée | Via devices /dev/ |
| **API** | Fonctions directes | Appels système (open/read/write) |
| **Scénario** | Automatique | Manuel ou make test |

---

## 🐛 Dépannage

### "Permission denied" lors de l'ouverture des devices
```bash
make fix-permissions
```

### "No such device"
```bash
make status    # Vérifier si le module est chargé
make reload    # Recharger
```

### Rien ne s'affiche dans subscriber
```bash
# Vérifier si le publisher a écrit
make log

# Relancer dans l'ordre
make reload
./publisher
./subscriber 0
```

### Voir les messages en temps réel
```bash
# Terminal 1 - Logs en temps réel
dmesg -w

# Terminal 2 - Publisher
./publisher

# Terminal 3 - Subscriber
./subscriber 0
```

---

## 💡 Extensions possibles

1. **Ajouter plus de catégories** : Modifier `NUM_CATEGORIES` dans le code
2. **Permettre création dynamique** : Utiliser ioctl depuis userspace
3. **Ajouter des notifications** : Utiliser poll/select pour attendre de nouveaux messages
4. **Persistance** : Sauvegarder les messages sur disque

---

## 🎉 Conclusion

Vous avez maintenant un **vrai driver kernel** qui permet à des programmes userspace (publisher/subscriber) d'interagir exactement comme dans votre V1, mais via l'interface standard Linux (`/dev/`) !

**Pour tester rapidement** :
```bash
make test
```

**Enjoy! 🚀**