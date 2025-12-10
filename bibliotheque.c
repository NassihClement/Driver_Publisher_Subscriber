#include <fcntl.h>
#include <unistd.h>@
#include "driver.h"
#include <string.h> 

int open_biblio(char* p_categorie, int p_options, int p_mode){
    // Retrieve the file descriptor
    int fd=open(p_categorie, p_options, (mode_t) p_mode);
    // if there is an error during the opening return -1
    if (fd == -1){
        return -1;
    }
    // if it is the 5th subscriber or more trying to open this category message
    if (p_mode==O_WRONLY){

    }
    return fd;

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
    cat->cpt = 0;
    cat->last_message_size = 0;
    return 0;
}