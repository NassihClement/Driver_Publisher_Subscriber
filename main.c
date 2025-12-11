#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <driver.h>
#include <pthread.h>

 // global definition of the canal we will use for the 1st version
canal* my_canal;

int publisher()
{
    // Publisher code here
    // Choix de la catégorie aléatoire 
    
    return 0;
}

int subscriber()
{
    // Subscriber code here
    // Ici boucle while(1) pour lire en continu les messages
    return 0;
}

int main()
{
    // attributes of the canal
    my_canal->directory_path = "./canal_files/";
    my_canal->nb_categories = 5;
    my_canal->cat = malloc(my_canal->nb_categories * sizeof(category));

    return 0;
}