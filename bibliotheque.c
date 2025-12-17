#define _GNU_SOURCE
#include <fcntl.h>

#include "driver.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>


int global_max_message_size = 1024;
int global_number_of_publishers = 10;
int global_number_of_subscribers = 10;



 mode_t permission = S_IRUSR | S_IWUSR | S_IROTH;
int open_biblio(char* p_categorie, int p_options, int p_mode){
    //checking if the category exists
    int catIndex=catExists(p_categorie,my_canal);

    switch(p_options){
        //subscriber trying to read
        case O_RDONLY:
            if (catIndex>=0){
                if(my_canal->cat[catIndex].nbReadMessage>=4){
                    errno=EUSERS;
                    fprintf(stderr, "Errno = %s : Too many subscribers read this category\n", strerrorname_np(errno));
                    return -1;
                }
                // open the file if it is not already opened
                if (my_canal->cat[catIndex].open==0){
                    my_canal->cat[catIndex].open=1;
                }
                my_canal->cat[catIndex].nbReadMessage += 1;
                my_canal->cat[catIndex].activProcessus += 1;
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
                // open the file if it is not already opened
                if (my_canal->cat[catIndex].open==0){
                    my_canal->cat[catIndex].open=1;
                }
                my_canal->cat[catIndex].activProcessus += 1;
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
            if (catIndex<0){
                set_category(&my_canal->cat[my_canal->nb_categories], p_categorie, (mode_t) p_mode);
                catIndex = my_canal->nb_categories;
                my_canal->nb_categories += 1;
                my_canal->cat[catIndex].open=1;
                my_canal->cat[catIndex].activProcessus += 1;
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
    int res = catExists(my_canal->cat[p_fd].name, my_canal);
    if (res==-1)
    {
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : category doesn't exist \n", strerrorname_np(errno));
        return -1;
    }

    if(my_canal->cat[p_fd].open==0){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : category is already closed\n", strerrorname_np(errno));
        return -1;
    }
    else{
        my_canal->cat[p_fd].activProcessus -= 1;
        // close the file if there is no reader anymore
        if (my_canal->cat[p_fd].activProcessus==0){
            my_canal->cat[p_fd].open=0;
        }
    }
    return 0;
}


int read_biblio(int p_fd, char* p_buffer, int p_size)
{
    if (p_size>=global_max_message_size)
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
    
    int res= catExists(my_canal->cat[p_fd].name, my_canal);
    if (res==-1){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : category doesn't exist \n", strerrorname_np(errno));
        return -1;
    }

    // verifying that the argument p_size is correct
    int size_msg=strlen(my_canal->cat[p_fd].msg.content);
    if (size_msg!=p_size){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : p_size argument does not match the length of the message\n", strerrorname_np(errno));
        return -1;
    }

    
    if(my_canal->cat[p_fd].nbReadMessage>=4)
    {
        errno=EUSERS;
        fprintf(stderr, "Errno = %s : Too many subscribers read this category\n", strerrorname_np(errno));
        return -1;
    }

    // returns the number of bytes read, the \0 is not included
    category* cat = &my_canal->cat[p_fd];

    //Is it allowed to read
    if(cat->permission & S_IROTH == 0){
        errno=EACCES;
        fprintf(stderr, "Errno = %s : read permission denied for \"Others\"\n", strerrorname_np(errno));
        return -1;
    }

    //Is the category opened
    if(cat->open==0){
        errno=EBADF;
        fprintf(stderr, "Errno = %s : category is not opened\n", strerrorname_np(errno));
        return -1;
    }

    if(cat->msg.length==0){
        errno=ENOENT;
        fprintf(stderr, "Errno = %s : no message to read in this category\n", strerrorname_np(errno));
        return -1;
    }
    // my_canal->cat[p_fd].nbReadMessage += 1;
    // my_canal->cat[p_fd].currentReaders += 1;
    strcpy(p_buffer, my_canal->cat[p_fd].msg.content);
    printf("Reading message: %s\n", p_buffer);
    return strlen(p_buffer);
}


int write_biblio(int p_fd, char* p_buffer, int p_size)
{
    // the category where to write the message
    category* cat = &my_canal->cat[p_fd];

    if (p_size>=global_max_message_size)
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

    //Is the category opened
    if(cat->open!=1){
        errno=EBADF;
        fprintf(stderr, "Errno = %s : category is not opened\n", strerrorname_np(errno));
        return -1;
    }

    // Is writing allowed
    if(cat->permission & S_IWUSR == 0){
        errno=EACCES;
        fprintf(stderr, "Errno = %s : write permission denied for this category\n", strerrorname_np(errno));
        return -1;
    }

    // write the message to the file
    cat->msg.content = p_buffer;
    cat->msg.length = p_size;

    int bytes_written = strlen(cat->msg.content);

    return bytes_written;

}


int set_message(message* msg, char* content, category* cat)
{
    int mess_len=strlen(content);
    if(mess_len>global_max_message_size)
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
    cat->activProcessus = 0;
    cat->permission=p_mode;
    return 0;
}


int ioctl(int p_fd, int p_request, int p_options){

    // V2-E4
    if(my_canal->cat[p_fd].open==1){
        errno=EBUSY;
        fprintf(stderr, "Errno = %s : cannot change parameters while category is opened\n", strerrorname_np(errno));
        return -1;
    }

    // V2-E5 
    if (p_options <= 0) {
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : option value must be positive\n", strerrorname_np(errno));
        return -1;
    }
    
    // V2-E6, V2-E7, V2-E8, V2-E9
    switch (p_request)
    {
    case PS_MSG_SIZE:
        global_max_message_size = p_options+1;
        return 0;
    case PS_NPUBLISHER:
        global_number_of_publishers = p_options;
        return 0;
    case PS_NSUBSCRIBER:
        global_number_of_subscribers = p_options;
        return 0;
    default:
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : invalid request code\n", strerrorname_np(errno));
        return -1;
    }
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
