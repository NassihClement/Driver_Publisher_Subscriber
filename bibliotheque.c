#include <fcntl.h>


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
    if (p_mode==O_WRONLY{

    }
    return fd;

}


int set_message(message* msg, char* content, category* cat)
{

    return 0;
}
