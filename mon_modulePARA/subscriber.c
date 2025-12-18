#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#define NUM_CATEGORIES 5
#define BUFFER_SIZE 1024

typedef struct {
    char* device_path;
    char* category_name;
} CategoryInfo;

int main(int argc, char* argv[]) {
    int subscriber_id;
    int num_subscribed_categories;
    
    // Déterminer l'ID du subscriber (passé en argument ou par défaut 0)
    if (argc > 1) {
        subscriber_id = atoi(argv[1]);
        if (subscriber_id < 0 || subscriber_id >= NUM_CATEGORIES) {
            fprintf(stderr, "Invalid subscriber ID. Must be between 0 and %d\n", NUM_CATEGORIES - 1);
            return 1;
        }
    } else {
        subscriber_id = 0;
    }
    
    // Subscriber i est abonné aux catégories 0 à i (comme dans main.c)
    num_subscribed_categories = subscriber_id + 1;
    
    CategoryInfo categories[NUM_CATEGORIES] = {
        {"/dev/mon_piloto_0", "Science"},
        {"/dev/mon_piloto_1", "Literature"},
        {"/dev/mon_piloto_2", "History"},
        {"/dev/mon_piloto_3", "Technology"},
        {"/dev/mon_piloto_4", "Art"}
    };
    
    printf("========================================\n");
    printf("   SUBSCRIBER %d STARTING\n", subscriber_id);
    printf("========================================\n");
    printf("Subscribed to %d categor%s:\n", 
           num_subscribed_categories, 
           num_subscribed_categories > 1 ? "ies" : "y");
    
    for (int i = 0; i < num_subscribed_categories; i++) {
        printf("  - %s (%s)\n", categories[i].category_name, categories[i].device_path);
    }
    printf("\n");
    
    // Attendre un peu pour que le publisher publie
    printf("[Subscriber %d] Waiting for messages...\n", subscriber_id);
    sleep(3);
    
    printf("\n=== PHASE: Reading messages ===\n");
    
    // Lire les messages de chaque catégorie abonnée
    for (int i = 0; i < num_subscribed_categories; i++) {
        printf("\n[Subscriber %d] Opening device %s (category: %s) for reading...\n", 
               subscriber_id, categories[i].device_path, categories[i].category_name);
        
        // Ouvrir le device en lecture
        int fd = open(categories[i].device_path, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "[Subscriber %d] ERROR: Failed to open %s: %s\n", 
                    subscriber_id, categories[i].device_path, strerror(errno));
            continue;
        }
        
        // Lire le message
        char buffer[BUFFER_SIZE];
        memset(buffer, 0, BUFFER_SIZE);
        
        ssize_t bytes_read = read(fd, buffer, BUFFER_SIZE - 1);
        if (bytes_read < 0) {
            fprintf(stderr, "[Subscriber %d] ERROR: Failed to read from %s: %s\n", 
                    subscriber_id, categories[i].device_path, strerror(errno));
        } else if (bytes_read == 0) {
            printf("[Subscriber %d] ⚠ No message in category %s\n", 
                   subscriber_id, categories[i].category_name);
        } else {
            buffer[bytes_read] = '\0';
            printf("[Subscriber %d] ✓ Received %zd bytes from %s:\n", 
                   subscriber_id, bytes_read, categories[i].category_name);
            printf("                 \"%s\"\n", buffer);
        }
        
        // Fermer le device
        close(fd);
        
        // Petit délai entre chaque lecture
        usleep(100000); // 100ms
    }
    
    printf("\n========================================\n");
    printf("   SUBSCRIBER %d COMPLETED\n", subscriber_id);
    printf("========================================\n");
    printf("Check 'dmesg | tail -20' to see kernel logs\n\n");
    
    return 0;
}