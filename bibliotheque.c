#include <fcntl.h>
#include "driver.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <main.c>
#include <string.h>

/**
 * @param p_categorie : catégorie de la bibliothèque à ouvrir
 * @param p_options : options d'ouverture
 * @param p_mode : mode d'ouverture
 * @return : File descriptor of the category chosen,
 *          -1 if there is an error or if subscribers try to open the file more than 4 times
 */

int open_biblio(char* p_categorie, int p_options, int p_mode){
    // Retrieve the file descriptor
    int fd=open(p_categorie, p_options, (mode_t) p_mode);
    // if there is an error during the opening return -1
    if (fd == -1){
        return -1;
    }
    // if it is the 5th subscriber or more trying to open this category message
    if (p_mode==O_WRONLY){
        category cat;
        int ret = retrieve_category(p_categorie, my_canal, &cat);
        if (cat.nbReadMessage>4 || ret==-1){
            return -1;
        }
        // increment the number of time this message was read
        else{
            cat.nbReadMessage+=1;
        }
    return fd;
    }
}

/**
 * @param catName : name of the category to retrieve
 * @param my_canal : canal where to search the category
 * @param cat : pointer to the category found
 * @return : 1 if the category is found, -1 otherwise
 */
int retrieve_category(char* catName, canal* my_canal, category* cat)
{
    for(int i=0; i<my_canal->nb_categories; i++){
        if(strcmp(my_canal->cat[i].name, catName)==0){
            cat=&my_canal->cat[i];
            return 1;
        }
    }
    return -1;
}

int close_biblio (int p_fd){
    return close(p_fd);
}


int read_biblio(int p_fd, char* p_buffer, int p_size)
{
    if (p_size>=1024)
    {
        return -1;
    }

    return read(p_fd, p_buffer, p_size);
}


int write_biblio(int p_fd, char* p_buffer, int p_size)
{
    if (p_size>=1024)
    {
        return -1;
    }
    return write(p_fd, p_buffer, p_size);
}


int set_message(message* msg, char* content, category* cat)
{
    int mess_len=strlen(content);
    if(mess_len>1024)
    {
        return -1;
    }
    msg->content = content;
    msg->cat = cat;
    msg->length = mess_len;
    return 0;
}


int set_category(category* cat, char* name)
{
    cat->name = name;
    cat->nbReadMessage = 0;
    cat->last_message_size = 0;
    return 0;
}

int ioctl (int p_fd, int p_request, int p_options){
    return -1;
}