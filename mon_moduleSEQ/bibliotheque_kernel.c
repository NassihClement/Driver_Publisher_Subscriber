#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/errno.h>
#include <linux/fcntl.h>
#include "driver.h"

mode_t permission = S_IRUSR | S_IWUSR | S_IROTH;

int open_biblio(char* p_categorie, int p_options, int p_mode){
    int catIndex = catExists(p_categorie, my_canal);

    switch(p_options){
        case O_RDONLY:
            if (catIndex >= 0){
                if(my_canal->cat[catIndex].nbReadMessage >= 4){
                    printk(KERN_ERR "EUSERS: Too many subscribers read the %s category\n", p_categorie);
                    return -EUSERS;
                }
                if (my_canal->cat[catIndex].open == 0){
                    my_canal->cat[catIndex].open = 1;
                }
                my_canal->cat[catIndex].nbReadMessage += 1;
                my_canal->cat[catIndex].activProcessus += 1;
                return catIndex;
            }
            else{
                printk(KERN_ERR "ENOENT: category %s does not exist, cannot read it\n", p_categorie);
                return -ENOENT;
            }
            break;
            
        case O_WRONLY:
            if (catIndex >= 0){
                if (my_canal->cat[catIndex].open == 0){
                    my_canal->cat[catIndex].open = 1;
                }
                my_canal->cat[catIndex].activProcessus += 1;
                return catIndex;
            }
            else{
                printk(KERN_ERR "ENOENT: category %s does not exist, cannot write in it\n", p_categorie);
                return -ENOENT;
            }
            break;
            
        case O_CREAT:
            if ((p_mode & S_IRUSR) == 0 || (p_mode & S_IWUSR) == 0){
                printk(KERN_ERR "EINVAL: p_mode must allow at least reading and writing for the user\n");
                return -EINVAL;
            }
            if ((p_mode & S_IROTH) == 0){
                printk(KERN_ERR "EINVAL: p_mode must allow at least reading for others\n");
                return -EINVAL;
            }
            if (catIndex < 0){
                // CORRECTION: Utiliser next_free_index (équivalent à nb_categories)
                catIndex = my_canal->next_free_index;
                set_category(&my_canal->cat[catIndex], p_categorie, (mode_t) p_mode);
                my_canal->next_free_index += 1;
                // CORRECTION: Mettre à jour open et activProcessus comme dans la version NON driver
                my_canal->cat[catIndex].open = 1;
                my_canal->cat[catIndex].activProcessus += 1;
                return catIndex;
            }
            else{
                printk(KERN_ERR "EEXIST: category already exists, cannot create it\n");
                return -EEXIST;
            }
            break;
            
        default:
            printk(KERN_ERR "EINVAL: p_options invalid\n");
            return -EINVAL;
    }
}

int catExists(char* catName, canal* my_canal){
    if (catName == NULL || my_canal == NULL) {
        return -1;
    }

    for(int i = 0; i < my_canal->next_free_index; i++){
        if (my_canal->cat[i].name != NULL && strcmp(my_canal->cat[i].name, catName) == 0){
            return i;
        }
    }
    return -1;
}

int close_biblio(int p_fd){
    int res = catExists(my_canal->cat[p_fd].name, my_canal);
    if (res == -1){
        printk(KERN_ERR "EINVAL: category doesn't exist\n");
        return -EINVAL;
    }

    if(my_canal->cat[p_fd].open == 0){
        printk(KERN_ERR "EINVAL: category is already closed\n");
        return -EINVAL;
    }
    else{
        my_canal->cat[p_fd].activProcessus -= 1;
        if (my_canal->cat[p_fd].activProcessus == 0){
            my_canal->cat[p_fd].open = 0;
        }
    }
    return 0;
}

int read_biblio(int p_fd, char* p_buffer, int p_size){
    if (p_size >= 1024){
        printk(KERN_ERR "EMSGSIZE: message size too large\n");
        return -EMSGSIZE;
    }
    else if (p_size < 1){
        printk(KERN_ERR "EINVAL: message size too small\n");
        return -EINVAL;
    }

    int res = catExists(my_canal->cat[p_fd].name, my_canal);
    if (res == -1){
        printk(KERN_ERR "EINVAL: category doesn't exist\n");
        return -EINVAL;
    }

    int size_msg = my_canal->cat[p_fd].msg.length;
    if (size_msg != p_size){
        printk(KERN_ERR "EINVAL: p_size argument does not match the length of the message\n");
        return -EINVAL;
    }

    category* cat = &my_canal->cat[p_fd];

    if((cat->permission & S_IROTH) == 0){
        printk(KERN_ERR "EACCES: read permission denied for \"Others\"\n");
        return -EACCES;
    }

    if(cat->open == 0){
        printk(KERN_ERR "EBADF: category is not opened\n");
        return -EBADF;
    }

    if(cat->msg.length == 0){
        printk(KERN_ERR "ENOENT: no message to read in this category\n");
        return -ENOENT;
    }
    
    strcpy(p_buffer, my_canal->cat[p_fd].msg.content);
    printk(KERN_INFO "Reading message: %s\n", p_buffer);
    return strlen(p_buffer);
}

int write_biblio(int p_fd, char* p_buffer, int p_size){
    category* cat = &my_canal->cat[p_fd];

    if (p_size >= 1024){
        printk(KERN_ERR "EMSGSIZE: message size too large\n");
        return -EMSGSIZE;
    }

    int size = strlen(p_buffer);
    if(size != p_size){
        printk(KERN_ERR "EMSGSIZE: message size does not match p_size\n");
        return -EMSGSIZE;
    }

    if(p_size < 1){
        printk(KERN_ERR "EINVAL: message size too small\n");
        return -EINVAL;
    }

    if(cat->open != 1){
        printk(KERN_ERR "EBADF: category is not opened\n");
        return -EBADF;
    }

    if((cat->permission & S_IWUSR) == 0){
        printk(KERN_ERR "EACCES: write permission denied for this category\n");
        return -EACCES;
    }

    if (cat->msg.content != NULL) {
        kfree(cat->msg.content);
    }
    cat->msg.content = kmalloc(p_size + 1, GFP_KERNEL);
    if (cat->msg.content == NULL) {
        printk(KERN_ERR "ENOMEM: Failed to allocate memory for message content\n");
        return -ENOMEM;
    }
    strcpy(cat->msg.content, p_buffer);
    cat->msg.length = p_size;
    
    return strlen(cat->msg.content);
}

int set_message(message* msg, char* content, category* cat){
    int mess_len = strlen(content);
    if(mess_len > 1024){
        printk(KERN_ERR "Message size too large\n");
        return -1;
    }
    else if(cat == NULL){
        printk(KERN_ERR "EINVAL: category argument is NULL\n");
        return -EINVAL;
    }
    else if(catExists(cat->name, my_canal) == -1){
        printk(KERN_ERR "ENOENT: category does not exist\n");
        return -ENOENT;
    }
    msg->content = content;
    msg->cat = cat;
    msg->length = mess_len;
    return 0;
}

int set_category(category* cat, char* name, mode_t p_mode){
    cat->name = name;
    cat->nbReadMessage = 0;
    cat->msg = (message){0};
    cat->msg.content = NULL;
    cat->msg.length = 0;
    // CORRECTION: Initialiser à 0 comme dans la version NON driver
    cat->open = 0;
    cat->activProcessus = 0;
    cat->permission = p_mode;
    return 0;
}