#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>



// PROBLEEEME
// On veur renvoyer un file descriptor : on a 2 fonctions avec le meme nom
// Avec fopen pb prcq fopen renvoie un FILE* et pas un int 

struct category
{
    char* name;
    int cpt;
    int last_message_size;
} typedef category;


struct message
{
    char* content;
    category* cat;
    int length;
} typedef message;


struct canal
{
    category* cat;
    char * directory_path;
} typedef canal;








int set_message(message* msg, char* content, category* cat)
{

    return 0;
}





int main()
{

}