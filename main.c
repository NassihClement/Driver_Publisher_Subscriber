#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <driver.h>
#include <pthread.h>
#include <errno.h>


void * publisher_task(void* pub)
{
    // Publisher code here
    // On recois en parametre le publisher
    // Dans le publisher on a une categorie et un message
    // On retrouve la categorie dans le canal
    // On ouvre la categorie en ecriture
    // On ecrit le message dans la categorie
    // On ferme la categorie
    printf("Publisher task started\n");

    publisher* currentPublisher = (publisher*) pub;
    // retrieve category name
    char* category_name = currentPublisher->publishedCat->name;
    // open the category file in write mode
    int fd = open_biblio(category_name, O_WRONLY | O_CREAT, 0644);
    if (fd == -1){
        printf("Error opening category file %s\n", category_name);
        return -1;
    }

    // write the message content to the category file
    int bytes_written = write_biblio(fd, currentPublisher->publishedMsg->content, currentPublisher->publishedMsg->length);
    if (bytes_written == -1){
        printf("Error writing message to category file %s\n", category_name);
        close_biblio(fd);
        return -1;
    }

    // close the category file
    close_biblio(fd);

    pthread_exit(NULL);
    return 0;
}

int subscriber_activity(void* void_sub)
{
    subscriber* sub = (subscriber*) void_sub;
    //infinite loop as a subscriber needs to constantly check for new messages in it's subscribed category
    while(1){
        for(int i=0; i<sub->nbSubscribedCat; i++){
            // buffer that will store the message read
            char buffer[1024];
            // retrieve file  descriptor of the category
            int fd= open_biblio(my_canal->cat[i].name, O_RDONLY, O_RDONLY);
            // read the content of the catgegory file
            int bytes_read = read_biblio(fd, buffer, sizeof(buffer));
            // if a message was read, print it
            if (bytes_read > 0){
                printf("Subscriber received message from category %s: %s\n", my_canal->cat[i].name, buffer);
            }
            // close the file descriptor
            close_biblio(fd);
        }
    }
    return 0;
}

int main()
{

    // Creer les threads pour les publishers et subscribers
    pthread_t publisher_thread, subscriber_thread;
    // Initialisation du canal global
    pthread_create(&publisher_thread ,NULL,publisher_task, NULL);


    // attributes of the canal
    my_canal = malloc(sizeof(canal));
    my_canal->directory_path = "./canal_files/";
    my_canal->nb_categories = 5;
    my_canal->cat = malloc(my_canal->nb_categories * sizeof(category));

    free(my_canal->cat);
    free(my_canal);
    pthread_exit(NULL);

    //creation of the categories
    set_category(&my_canal->cat[0], "sports");
    set_category(&my_canal->cat[1], "news");
    set_category(&my_canal->cat[2], "technology");
    set_category(&my_canal->cat[3], "entertainment");
    set_category(&my_canal->cat[4], "health");

    return 0;
}