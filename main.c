#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include "driver.h"
#include <pthread.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

// Define the global canal variable
canal* my_canal;

void* publisher_task(void* argument)
{
    arg_publisher* args = (arg_publisher*) argument;
    publisher* currentPublisher = args->pub;
    char** category_names = args->catNames;
    int nbCat = args->nbCat;
    printf("Publisher task started\n");
    int fd;
    char message_content[1024];
    // Check if publishedCats is allocated
    if (currentPublisher->publishedCats == NULL) {
        currentPublisher->publishedCats = malloc(nbCat * sizeof(category*));
    }
    // starting by creating all ctaegories to publish
    for (int i=0; i<nbCat; i++){
        fd = open_biblio(category_names[i], O_CREAT, permission);
        if (fd == -1){
            printf("Error creating category file %s\n", category_names[i]);
            pthread_exit(NULL);
            return NULL;
        }
        currentPublisher->publishedCats[i] = &my_canal->cat[fd];
        close_biblio(fd);  // Close after creating
    }
    int loop_counter = 0;
    while(1){
        for (int i=0; i<nbCat; i++){
            // open the category file in write mode
            fd = open_biblio(category_names[i], O_WRONLY, permission);
            if (fd == -1){
                printf("Error opening category file %s\n", category_names[i]);
                pthread_exit(NULL);
                return NULL;
            }
            // creation of the message to publish
            snprintf(message_content, sizeof(message_content), "Message %d from publisher %d for category %s", loop_counter, currentPublisher->id, category_names[i]);
            // write the message content to the category file
            int bytes_written = write_biblio(fd, message_content, strlen(message_content));
            if (bytes_written == -1){
                errno=EIO;
                fprintf(stderr, "Errno = %s : The message could not be written in the category file %s\n", strerrorname_np(errno), category_names[i]);
            }
            printf("Publisher %d wrote \"%s\" in the category %s\n", currentPublisher->id, my_canal->cat[fd].msg.content, category_names[i]);
            // close the category file
            close_biblio(fd);
        }
        // wait for 3 seconds before publishing the next set of messages
        sleep(3);
        loop_counter++;
    }

    // Free allocated memory before exit
    free(args);
    pthread_exit(NULL);
    return NULL;
}

void* subscriber_activity(void* void_sub)
{
    subscriber* sub = (subscriber*) void_sub;
    //infinite loop as a subscriber needs to constantly check for new messages in it's subscribed category
    while(1){
        char buffer[1024];
        for(int i = 0; i < sub->nbSubscribedCat; i++){
            char * catName = sub->subscribedCat[i]->name;
            // retrieve file  descriptor of the category
            int fd = open_biblio(catName, O_RDONLY, permission);

            // Only proceed if open was successful
            if (fd != -1) {
                // first we need to retrieve the size of the category message we want to read
                int sizeMsg=sub->subscribedCat[i]->msg.length;
                // read the content of the catgegory file
                int bytes_read = read_biblio(fd, buffer, sizeMsg);
                // if a message was read, print it
                if (bytes_read > 0){
                    printf("Subscriber %d received message (%d bytes) from category %s: %s\n", sub->id, bytes_read, catName, buffer);
                }
                else {
                    printf("Subscriber %d found no message in category %s\n", sub->id, catName);
                }
                // close the file descriptor only if it was opened successfully
                close_biblio(fd);
            } else {
                printf("Subscriber %d Failed to open category %s for reading\n", sub->id, catName);
            }
        }
        sleep(3); // wait for 3 seconds before checking for new messages again
    }
    pthread_exit(NULL);
    return NULL;
}
// Creer les threads pour les publishers et subscribers
// tests sur 5 categories
// 1 publishers, 5 subscribers
int main()
{
    printf("Starting program...\n");

    my_canal = malloc(sizeof(canal));
    if (my_canal == NULL) {
        printf("Error: Failed to allocate my_canal\n");
        return -1;
    }

    my_canal->nb_categories = nb_categorie_canal;
    my_canal->next_free_index = 0;
    my_canal->cat = calloc(my_canal->nb_categories, sizeof(category));  // Use calloc to zero-initialize

    if (my_canal->cat == NULL) {
        printf("Error: Failed to allocate categories\n");
        free(my_canal);
        return -1;
    }

    // Initialize category names
    char* category_names[] = {"Science", "Literature", "History", "Technology", "Art"};
    char* cat_publish1[] = {"Science", "Literature"};
    char* cat_publish2[] = {"History", "Technology", "Art"};
    // Array to store publisher thread IDs
    pthread_t publisher_threads[2];
    int created_publishers = 0;

    // Creating the publishers and thus the categories
    printf("\n\nCreating the publishers/categories...\n");
        publisher* pub=malloc(sizeof(publisher));
        if (pub == NULL) {
            //printf("Error: Failed to allocate publisher for category %s\n", category_names[i]);
            printf("Error: Failed to allocate publisher");
        }
        pub->publishedCats = NULL;
        pub->id = 0;

        // creation of argument structure for the publisher thread
        arg_publisher* args = malloc(sizeof(arg_publisher));
        args->pub = pub;
        args->catNames = cat_publish1;
        args->nbCat = 2;

        int result = pthread_create(&publisher_threads[created_publishers], NULL, publisher_task, (void*) args);
        if (result != 0) {
            printf("Error: Failed to create publisher 1");
        } else {
            created_publishers++;
        }

        publisher* pub2=malloc(sizeof(publisher));
        if (pub2 == NULL) {
            //printf("Error: Failed to allocate publisher for category %s\n", category_names[i]);
            printf("Error: Failed to allocate publisher 2");
        }
        pub2->publishedCats = NULL;
        pub2->id = 1;

        // creation of argument structure for the publisher thread
        arg_publisher* args2 = malloc(sizeof(arg_publisher));
        args2->pub = pub2;
        args2->catNames = cat_publish2;
        args2->nbCat = 3;

        int result2 = pthread_create(&publisher_threads[created_publishers], NULL, publisher_task, (void*) args2);
        if (result2 != 0) {
            printf("Error: Failed to create publisher 2");
        } else {
            created_publishers++;
        }


    // for (int i = 0; i < created_publishers; i++) {
    //     pthread_join(publisher_threads[i], NULL);
    // }
    // printf("Publisher task completed!\n\n");
    sleep(2);

    printf("Creating the subscribers...\n");
    pthread_t subscriber_threads[nb_categorie_canal];
    int created_subscribers = 0;
    // each subscriber is subscribed to categories 0 to i
    for(int i=0; i<nb_categorie_canal; i++){
        printf("Creating subscriber %d\n", i);
        //creation of one sub per category
        subscriber* sub = malloc(sizeof(subscriber));
        if (sub == NULL) {
            printf("Error: Failed to allocate subscriber %d\n", i);
            return -1;
        }
        sub->nbSubscribedCat = i+1;
        sub->id = i;
        // allocating the size of a pointer to a category for each box in the array
        sub->subscribedCat = malloc(sub->nbSubscribedCat * sizeof(category*));
        if (sub->subscribedCat == NULL) {
            printf("Error: Failed to allocate subscriber categories %d\n", i);
            free(sub);
            return -1;
        }

        // Subscribes to the first (i+1) categories
        for (int j = 0; j <= i; j++) {
            sub->subscribedCat[j] = &my_canal->cat[j];
            printf("  Subscriber %d subscribed to category %d: %s\n", i, j, my_canal->cat[j].name);
        }

        if (pthread_create(&subscriber_threads[created_subscribers], NULL, subscriber_activity, (void*) sub) != 0) {
            printf("Error: Failed to create subscriber thread %d\n", i);
            free(sub->subscribedCat);
            free(sub);
            return -1;
        }
        printf("  Subscriber thread %d created\n", i);
        created_subscribers++;
    }
    // wait for all subscribers threads to end before ending program
    for (int i = 0; i < created_subscribers; i++) {
        pthread_join(subscriber_threads[i], NULL);
    }
    printf ("All subscribers completed!\n");
    free(my_canal->cat);
    free(my_canal);
    return 0;
}