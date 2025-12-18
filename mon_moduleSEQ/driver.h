#ifndef DRIVER_H
#define DRIVER_H

#include <linux/types.h>

// Permissions par défaut
#define permission_initial (S_IRUSR | S_IWUSR | S_IROTH)

typedef struct category category;
typedef struct message message;
typedef struct canal canal;
typedef struct subscriber subscriber;
typedef struct publisher publisher;

#define nb_categorie_canal 5

// Structure message
typedef struct message {
    char* content;
    category* cat;
    int length;
} message;

// Structure category
typedef struct category {
    char* name;
    int open;
    int activProcessus;
    mode_t permission;
    int nbReadMessage;
    message msg;
} category;

// Structure canal
typedef struct canal {
    category* cat;
    int nb_categories;
    int next_free_index;
} canal;

// Structure subscriber
typedef struct subscriber {
    category** subscribedCat;
    int nbSubscribedCat;
    int id;
} subscriber;

// Structure publisher
typedef struct publisher {
    category** publishedCats;
    int nbPublishedCats;
    message* publishedMsg;
} publisher;

// Variable globale du canal
extern canal* my_canal;
extern mode_t permission;

// Déclarations des fonctions
int open_biblio(char* p_categorie, int p_options, int p_mode);
int close_biblio(int p_fd);
int read_biblio(int p_fd, char* p_buffer, int p_size);
int write_biblio(int p_fd, char* p_buffer, int p_size);
int set_message(message* msg, char* content, category* cat);
int set_category(category* cat, char* name, mode_t p_mode);
int catExists(char* catName, canal* my_canal);

#endif