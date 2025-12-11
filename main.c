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

int subscriber_activity(subscriber* sub)
{
    //infinite loop as a subscriber needs to constantly check for new messages in it's subscribed category
    while(1){
        for(int i=0; i<sub->nbSubscribedCat; i++){
            // read from each category
            char buffer[1024];
            // retrieve file  descriptor of the category
            int fd= open_biblio(my_canal->cat[i].name, O_RDONLY, O_RDONLY);
            // read the content of the catgegory file
            int bytes_read = read_biblio(fd, buffer, sizeof(buffer));
            // if a message was read, print it
            if (bytes_read > 0){
                printf("Subscriber received message from category %s: %s\n", my_canal->cat[i].name, buffer);
            }
            //close the file descriptor
            close_biblio(fd);
        }
    }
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