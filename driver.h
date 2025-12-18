#ifndef DRIVER_H
#define DRIVER_H
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
//permissions to use when creating a file
extern mode_t permission;
typedef struct category category;
typedef struct message message;
typedef struct canal canal;
typedef struct subscriber subscriber;
typedef struct publisher publisher;

#define nb_categorie_canal 5
#define permission_initial (S_IRUSR | S_IWUSR | S_IROTH)

// global definition of the canal we will use for the 1st version

typedef struct message
{
    char* content;
    category* cat;
    int length;
}  message;


typedef struct category
{
    char* name;
    // to simulate a file
    int open;
    int activProcessus;
    mode_t permission;

    int nbReadMessage;
    message msg;
} category;


typedef struct canal
{
    // array of categories
    category* cat;
    int nb_categories;
    int next_free_index;
}  canal;

typedef struct subscriber
{
    category** subscribedCat;
    int nbSubscribedCat;
    int id;
} subscriber;

typedef struct publisher
{
    category** publishedCats;
    int nbPublishedCats;
    int id;
    message* publishedMsg;
} publisher;

typedef struct arg_publisher{
    publisher* pub;
    char** catNames;
    int nbCat;
} arg_publisher;

extern canal* my_canal;  // Remove static, make it extern


/*************************************
 * FUNCTIONS DECLARATIONS
 *************************************/


/**
 * @param p_categorie : catégorie de la bibliothèque à ouvrir
 * @param p_options : options d'ouverture
 * @param p_mode : mode d'ouverture
 * @return : File descriptor of the category chosen,
 *          -1 if there is an error or if subscribers try to open the file more than 4 times
 */
int open_biblio(char* p_categorie, int p_options, int p_mode);

/**
 * @param p_fd : file descriptor of the category to close
 * @return : 0 if the closing is successful, -1 otherwise
 */
int close_biblio (int p_fd);

/**
 * @param p_fd : file descriptor of the category to read
 * @param p_buffer : buffer to store the read message
 * @param p_size : size of the buffer
 * @return : number of bytes read, -1 if there is an error
 */
int read_biblio(int p_fd, char* p_buffer, int p_size);

/**
 * @param p_fd : file descriptor of the category to write
 * @param p_buffer : buffer containing the message to write
 * @param p_size : size of the message to write
 * @return : number of bytes written, -1 if there is an error
 */
int write_biblio(int p_fd, char* p_buffer, int p_size);


/**
 * @param msg : pointer to the message structure to set
 * @param content : content of the message
 * @param cat : category of the message
 * @return : 0 set successfully, -1 if there is an issue (message too long, category doesn't exist)
 */
int set_message(message* msg, char* content, category* cat);

/**
 * @param cat : pointer to the category structure to set
 * @param name : name of the category
 * @param p_mode : mode of the category
 * @return : 0
 */
int set_category(category* cat, char* name, mode_t p_mode);

/**
 * @param p_fd : file descriptor of the category
 * @param p_request : request code
 * @param p_options : options for the request
 * @return : -1 in the first version
 */
int ioctl (int p_fd, int p_request, int p_options);

int retrieve_category(char* catName, canal* my_canal, category* cat);


/**
 * @param sub : pointer to the subscriber structure to create
 * @param subscribedCat : array of categories the subscriber wants to subscribe to
 * @param nbSubscribedCat : number of categories the subscriber wants to subscribe to
 * @return : 0
 */
int create_subscriber(subscriber* sub, category* subscribedCat, int nbSubscribedCat);

/**
 * @param catName : name of the category to retrieve
 * @param my_canal : canal where to search the category
 * @param cat : pointer to the category found
 * @return : 1 if the category is found, -1 otherwise
 */
int retrieve_category(char* catName, canal* my_canal, category* cat);


/**
 * @param catName : name of the category to check
 * @param my_canal : canal where to search the category
 * @return : index of the category in the canal index, -1 otherwise
 */
int catExists(char* catName, canal* my_canal);

/**
 * @param sub : pointer to the subscriber structure to set
 * @param categories : array of categories to subscribe to
 * @param nbCat : number of categories to subscribe to
 * @return : 0 if successful, -1 if a category doesn't exist
 */
int set_subscriber(subscriber* sub, category* categories, int nbCat);

#endif