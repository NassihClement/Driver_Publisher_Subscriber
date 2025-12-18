#define _GNU_SOURCE
#include <fcntl.h>

#include "driver.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>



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
                    fprintf(stderr, "Errno = %s : Too many subscribers read the %s category\n", strerrorname_np(errno), p_categorie);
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
                fprintf(stderr, "Errno = %s : category %s does not exist, cannot read it\n", strerrorname_np(errno), p_categorie);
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
                fprintf(stderr, "Errno = %s : category %s does not exist, cannot write in it\n", strerrorname_np(errno), p_categorie);
                return -1;
            }
            break;
        case O_CREAT:

            //p_mode must allow at least reading and writing for the user
            if ((p_mode & S_IRUSR)==0 || (p_mode & S_IWUSR)==0){
                errno=EINVAL;
                fprintf(stderr, "Errno = %s : p_mode must allow at least reading and writing for the user\n", strerrorname_np(errno));
                return -1;
            }

            //p_mode must allow at least reading for others
            if ((p_mode & S_IROTH)==0){
                errno=EINVAL;
                fprintf(stderr, "Errno = %s : p_mode must allow at least reading for others\n", strerrorname_np(errno));
                return -1;
            }

            // category mustn't exist to be created
            if (catIndex<0){
                int index = my_canal->next_free_index;

                // Fix: Allocate memory for the category OR use direct assignment
                category cat;  // Use stack allocation instead of pointer
                set_category(&cat, p_categorie, (mode_t) p_mode);
                my_canal->cat[index] = cat;  // Direct assignment
                my_canal->next_free_index += 1;

                //my_canal->nb_categories += 1;
                //my_canal->cat[catIndex].open=1;
                //my_canal->cat[catIndex].activProcessus += 1;
                return index;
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
    if (catName == NULL || my_canal == NULL) {
        return -1;  // Safety check
    }

    // Only check categories that have been actually created (up to next_free_index)
    for(int i = 0; i < my_canal->next_free_index; i++){
        // Safety check: ensure name is not NULL before strcmp
        if (my_canal->cat[i].name != NULL && strcmp(my_canal->cat[i].name, catName)==0){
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
        // Decrement read counter if it was opened for reading
        if (my_canal->cat[p_fd].nbReadMessage > 0) {
            my_canal->cat[p_fd].nbReadMessage -= 1;
        }
        // close the file if there is no reader anymore
        if (my_canal->cat[p_fd].activProcessus==0){
            my_canal->cat[p_fd].open=0;
        }
    }
    return 0;
}


int read_biblio(int p_fd, char* p_buffer, int p_size)
{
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

    int res= catExists(my_canal->cat[p_fd].name, my_canal);
    if (res==-1){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : category doesn't exist \n", strerrorname_np(errno));
        return -1;
    }

    // verifying that the argument p_size is correct
    int size_msg=my_canal->cat[p_fd].msg.length;
    if (size_msg!=p_size){
        errno=EINVAL;
        fprintf(stderr, "Errno = %s : p_size argument does not match the length of the message\n", strerrorname_np(errno));
        return -1;
    }

    // returns the number of bytes read, the \0 is not included
    category* cat = &my_canal->cat[p_fd];

    //Is it allowed to read
    if((cat->permission & S_IROTH) == 0){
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
    strcpy(p_buffer, my_canal->cat[p_fd].msg.content);
    printf("Reading message: %s\n", p_buffer);
    return strlen(p_buffer);
}


int write_biblio(int p_fd, char* p_buffer, int p_size)
{
    // the category where to write the message
    category* cat = &my_canal->cat[p_fd];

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

    //Is the category opened
    if(cat->open!=1){
        errno=EBADF;
        fprintf(stderr, "Errno = %s : category is not opened\n", strerrorname_np(errno));
        return -1;
    }

    // Is writing allowed
    if((cat->permission & S_IWUSR) == 0){
        errno=EACCES;
        fprintf(stderr, "Errno = %s : write permission denied for this category\n", strerrorname_np(errno));
        return -1;
    }

    // write the message to the file
    // Allocate memory for the message content and copy the data
    if (cat->msg.content != NULL) {
        free(cat->msg.content);  // Free any existing content
    }
    cat->msg.content = malloc(p_size + 1);  // +1 for null terminator
    if (cat->msg.content == NULL) {
        errno = ENOMEM;
        fprintf(stderr, "Errno = %s : Failed to allocate memory for message content\n", strerrorname_np(errno));
        return -1;
    }
    strcpy(cat->msg.content, p_buffer);
    cat->msg.length = p_size;
    cat->nbReadMessage = 0; // reset the number of readers for the new message
    int bytes_written = strlen(cat->msg.content);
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
    cat->msg.content = NULL;  // Initialize content pointer to NULL
    cat->msg.length = 0;
    cat->open = 1;
    cat->activProcessus = 1;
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

int set_publisher(publisher* pub, char* catName, int catIndex){
    //verifying that the category doesn't already exists
    int res=catExists(catName, my_canal);
    if (res>=0){
        errno=EEXIST;
        fprintf(stderr, "Errno = %s : category already exists\n", strerrorname_np(errno));
        return -1;
    }
    // pub->publishedCat=cat;
    // my_canal->cat[catIndex]=*cat;
    int fd= open_biblio(catName, O_CREAT, permission);
    if (fd==-1){
        errno=ENOENT;
        fprintf(stderr, "Errno = %s : could not create category file\n", strerrorname_np(errno));
        return -1;
    }
    close_biblio(fd);
    return 0;
}

int freeIndexCat(){
    for(int i=0; i<my_canal->nb_categories; i++){
        if(my_canal->cat[i].activProcessus==0){
            return i;
        }
    }
    return -1;
}