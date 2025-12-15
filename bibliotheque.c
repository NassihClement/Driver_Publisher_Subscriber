#define _GNU_SOURCE
#include <fcntl.h>

#include "driver.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

int open_biblio(char* p_categorie, int p_options, int p_mode){
    //checking if the category exists
    int catIndex=catExists(p_categorie,my_canal);

    switch(p_options){
        //subscriber trying to read
        case O_RDONLY:
            if (catIndex>=0){
                category* cat = &my_canal->cat[catIndex];

                if(cat->nbReadMessage>=4){
                    errno=EUSERS;
                    fprintf(stderr, "Errno = %s : Too many subscribers read this category\n", strerrorname_np(errno));
                    return -1;
                }

                // open the file if it is not already opened
                if (cat->open==0){
                    cat->open=1;
                }

                cat->nbReadMessage += 1;
                cat->currentReaders += 1;
                return catIndex;
            }
            else{
                errno=ENOENT;
                fprintf(stderr, "Errno = %s : category does not exist, cannot read it\n", strerrorname_np(errno));
                return -1;
            }
            break;
        case O_WRONLY:
            if (catIndex>=0){
                category* cat = &my_canal->cat[catIndex];

                // open the file if it is not already opened
                if (cat->open==0){
                    cat->open=1;
                }
                return catIndex;
            }
            else{
                errno=ENOENT;
                fprintf(stderr, "Errno = %s : category does not exist, cannot write in it\n", strerrorname_np(errno));
                return -1;
            }
            break;
        case O_CREAT:
            // category mustn't exist to be created
            if (catIndex<=0){
                set_category(&my_canal->cat[my_canal->nb_categories], p_categorie, (mode_t) p_mode);
                catIndex = my_canal->nb_categories;
                my_canal->nb_categories += 1;
                return catIndex;
            }
            else{
                errno=EEXIST;
                fprintf(stderr, "Errno = %s : category already exists, cannot create it\n", strerrorname_np(errno));
                return -1;
            }
            break;
        default:
            errno=EINVAL;
            fprintf(stderr, "Errno = %s : p_options invalid\n", strerrorname_np(errno));
            return -1;
    }
    //Errors if the category already exists or doesn't exist
    if(catIndex==-1){
        errno=ENOENT;
        fprintf(stderr, "Errno = %s : category does not exist, cannot read/write it\n", strerrorname_np(errno));
        return -1;
    }

     // veryfing that the category exists in the canal
    if (p_options==O_RDONLY || p_options==O_RDWR)
    {
        if (p_options==O_WRONLY){
            // if it is the 5th subscriber or more trying to open this category message
            category cat;
            catIndex = retrieve_category(p_categorie, my_canal, &cat);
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

    // Retrieve the file descriptor
    int fd=open(p_categorie, p_options, (mode_t) p_mode);

    // if there is an error during the opening return -1
    if (fd == -1){
        fprintf(stderr, "Errno = %s : %s \n", strerrorname_np(errno), strerror(errno));
        return -1;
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
            return i;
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
    // the category where to write the message
    category cat;

    if (p_size>=1024)
    {
        errno=EMSGSIZE;
        fprintf(stderr, "Errno = %s : message size too large\n", strerrorname_np(errno));
        return -1;
    }

    // check if the size of the message to write is equal to the size given in parameter
    // '\0' is not counted in strlen and p_size
    int size= strlen(p_buffer);

    if(size!=p_size)
    {
        errno=EMSGSIZE;
        fprintf(stderr, "Errno = %s : message size does not match p_size\n", strerrorname_np(errno));
        return -1;
    }
    
    // check if the size is positive
    if(p_size<1)
    {
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : message size too small\n", strerrorname_np(errno));
        return -1;
    }

    // write the message to the file
    retrieve_category(p_buffer, my_canal, &cat);

    //Is the category opened 
    if(cat.open!=1){
        errno=EBADF;
        fprintf(stderr, "Errno = %s : category is not opened\n", strerrorname_np(errno));
        return -1;
    }
    
    //TODO : Is writing allowed     
    cat.msg.content = p_buffer;
    cat.msg.length = p_size;
    
    int bytes_written = strlen(cat.msg.content);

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


int set_category(category* cat, char* name, mode_t p_mode)
{
    cat->name = name;
    cat->nbReadMessage = 0;
    cat->msg = (message){0};
    cat->open = 0;
    cat->currentReaders = 0;
    cat->permission=p_mode;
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
