#define _GNU_SOURCE
#include <fcntl.h>

#include "driver.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

int open_biblio(char* p_categorie, int p_options, int p_mode){
    // verifying that the options are correct
    if (p_options!=O_RDONLY && p_options!=O_WRONLY && p_options!=O_CREAT){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : p_options invalid\n", strerrorname_np(errno));
        return -1;
    }

    //category cat;
    //int res = retrieve_category(p_categorie, my_canal, &cat);
    int res=catExists(p_categorie,my_canal);

    // verifying that the category doesn't already exist before creating it
    if(res==-1 && p_options==O_CREAT){
        errno=EEXIST;
        fprintf(stderr, "Errno = %s : category already exists\n", strerrorname_np(errno));
        return -1;
    }

    // Retrieve the file descriptor
    int fd=open(p_categorie, p_options, (mode_t) p_mode);

    // if there is an error during the opening return -1
    if (fd == -1){
        fprintf(stderr, "Errno = %s : %s \n", strerrorname_np(errno), strerror(errno));
        return -1;
    }

    // veryfing that the category exists in the canal
    if (p_mode==O_RDONLY || p_mode==O_RDWR)
    {
        if (res==-1){
            errno=ENOENT;
            fprintf(stderr, "Errno = %s : Impossible to read/write, the category does not exist\n", strerrorname_np(errno));
            return -1;
        }
        if (p_mode==O_WRONLY){
            // if it is the 5th subscriber or more trying to open this category message
            category cat;
            res = retrieve_category(p_categorie, my_canal, &cat);
            if (cat.nbReadMessage>4){
            errno=EUSERS;
            fprintf(stderr, "Errno = %s : Too many subscribers read this category\n", strerrorname_np(errno));
            return -1;
            }
            // increment the number of time this message was read
            else{
                cat.nbReadMessage+=1;
            }
        }
    }
    return fd;
}

int retrieve_category(char* catName, canal* my_canal, category* cat)
{
    for(int i=0; i<my_canal->nb_categories; i++){
        if(strcmp(my_canal->cat[i].name, catName)==0){
            cat=&my_canal->cat[i];
            return 1;
        }
    }
    errno=ENOENT;
    fprintf(stderr, "Errno = %s : category not found\n", strerrorname_np(errno));
    return -1;
}

int catExists(char* catName, canal* my_canal)
{
    for(int i=0; i<my_canal->nb_categories; i++){
        if(strcmp(my_canal->cat[i].name, catName)==0){
            return 1;
        }
    }
    return -1;
}

int close_biblio (int p_fd){
    int res = close(p_fd);
    if(res==-1){
        fprintf(stderr, "Errno = %s : %s\n", strerrorname_np(errno), strerror(errno));
        return -1;
    }
    return 0;
}


int read_biblio(int p_fd, char* p_buffer, int p_size)
{
    // verifying that the argument p_size is correct
    int size_msg=strlen(p_buffer);
    if (size_msg!=p_size){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : p_size argument does not match the length of p_buffer\n", strerrorname_np(errno));
        return -1;
    }

    if (p_size>=1024)
    {
        errno=EMSGSIZE;
        fprintf(stderr, "Errno = %s : message size too large\n", strerrorname_np(errno));
        return -1;
    }
    else if (p_size<1)
    {
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : message size too small\n", strerrorname_np(errno));
        return -1;
    }
    // returns the number of bytes read, the \0 is not included
    return read(p_fd, p_buffer, p_size);
}


int write_biblio(int p_fd, char* p_buffer, int p_size)
{
    if (p_size>=1024)
    {
        errno=EMSGSIZE;
        fprintf(stderr, "Errno = %s : message size too large\n", strerrorname_np(errno));
        return -1;
    }

    int size= strlen(p_buffer);
    // check if the size of the message to write is equal to the size given in parameter
    // '\0' is not counted in strlen and p_size
    if(size!=p_size)
    {
        errno=EMSGSIZE;
        fprintf(stderr, "Errno = %s : message size does not match p_size\n", strerrorname_np(errno));
        return -1;
    }

    if(p_size<1)
    {
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : message size too small\n", strerrorname_np(errno));
        return -1;
    }

    // write the message to the file
    int bytes_written = write(p_fd, p_buffer, p_size);
    if (bytes_written == -1){
        fprintf(stderr, "Errno = %s : %s\n", strerrorname_np(errno), strerror(errno));
        return -1;
    }

    return bytes_written;

}


int set_message(message* msg, char* content, category* cat)
{
    int mess_len=strlen(content);
    if(mess_len>1024)
    {
        fprintf(stderr, "Errno = %s : message size too large\n", strerrorname_np(errno));
        return -1;
    }
    else if(cat==NULL){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : category argument is NULL\n", strerrorname_np(errno));
        return -1;
    }
    else if(catExists(cat->name, my_canal)==-1){
        errno=ENOENT;
        fprintf(stderr, "Errno = %s : category does not exist\n", strerrorname_np(errno));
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


int ioctl(int p_fd, int p_request, int p_options){
    return -1;
}


int set_subscriber(subscriber* sub, category* categories, int nbCat){
    for(int i=0; i<nbCat; i++){
        if(catExists(categories[i].name, my_canal)==-1){
            errno=ENOENT;
            fprintf(stderr, "Errno = %s : category does not exist\n", strerrorname_np(errno));
            return -1;
        }
    }
    memcpy(sub->subscribedCat, categories, nbCat * sizeof(category));
    sub->nbSubscribedCat = nbCat;
    return 0;
}
