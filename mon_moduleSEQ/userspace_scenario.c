#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>

#define NUM_CATEGORIES 5
#define BUFFER_SIZE 1024
#define IOCTL_CREATE_CATEGORY _IOW('k', 1, char*)

typedef struct {
    char* device_path;
    char* category_name;
} CategoryInfo;

int main() {
    CategoryInfo categories[NUM_CATEGORIES] = {
        {"/dev/mon_piloto_0", "Science"},
        {"/dev/mon_piloto_1", "Literature"},
        {"/dev/mon_piloto_2", "History"},
        {"/dev/mon_piloto_3", "Technology"},
        {"/dev/mon_piloto_4", "Art"}
    };
    
    printf("\n========================================\n");
    printf("   USERSPACE SCENARIO STARTING\n");
    printf("========================================\n\n");
    
    // ============================================
    // PHASE 1: PUBLISHER - Créer les catégories
    // ============================================
    printf("=== PHASE 1: Publisher creates categories ===\n\n");
    
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        printf("[Publisher] Creating category '%s' via device %s...\n", 
               categories[i].category_name, categories[i].device_path);
        
        // Utiliser ioctl pour créer la catégorie avec open_biblio(..., O_CREAT, ...)
        int fd = open(categories[i].device_path, O_WRONLY);
        if (fd >= 0) {
            if (ioctl(fd, IOCTL_CREATE_CATEGORY, categories[i].category_name) == 0) {
                printf("[Publisher] ✓ Category '%s' created successfully\n", 
                       categories[i].category_name);
            } else {
                printf("[Publisher] ⚠ Category '%s' creation failed: %s\n", 
                       categories[i].category_name, strerror(errno));
            }
            close(fd);
        } else {
            fprintf(stderr, "[Publisher] ERROR: Could not open %s: %s\n", 
                    categories[i].device_path, strerror(errno));
        }
        
        usleep(100000); // 100ms entre chaque création
    }
    
    printf("\n");
    sleep(1);
    
    // ============================================
    // PHASE 2: PUBLISHER - Écrire des messages
    // ============================================
    printf("=== PHASE 2: Publisher writes messages ===\n\n");
    
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        printf("[Publisher] Opening device %s for writing...\n", categories[i].device_path);
        
        // APPEL SYSTÈME: open() -> déclenche device_open() dans le kernel
        int fd = open(categories[i].device_path, O_WRONLY);
        if (fd < 0) {
            fprintf(stderr, "[Publisher] ERROR: Failed to open %s: %s\n", 
                    categories[i].device_path, strerror(errno));
            continue;
        }
        
        // Préparer le message
        char message[256];
        snprintf(message, sizeof(message), 
                 "Message from publisher for category %s", 
                 categories[i].category_name);
        
        // APPEL SYSTÈME: write() -> déclenche device_write() dans le kernel
        ssize_t bytes_written = write(fd, message, strlen(message));
        if (bytes_written < 0) {
            fprintf(stderr, "[Publisher] ERROR: Failed to write to %s: %s\n", 
                    categories[i].device_path, strerror(errno));
        } else {
            printf("[Publisher] ✓ Wrote %zd bytes to %s: \"%s\"\n", 
                   bytes_written, categories[i].category_name, message);
        }
        
        // APPEL SYSTÈME: close() -> déclenche device_release() dans le kernel
        close(fd);
        printf("[Publisher] Device closed\n\n");
        
        usleep(200000); // 200ms entre chaque écriture
    }
    
    sleep(1);
    
    // ============================================
    // PHASE 3: SUBSCRIBERS - Lire les messages
    // ============================================
    printf("=== PHASE 3: Subscribers read messages ===\n\n");
    
    // Chaque subscriber i est abonné aux catégories 0 à i
    for (int subscriber_id = 0; subscriber_id < NUM_CATEGORIES; subscriber_id++) {
        printf("--- Subscriber %d (subscribed to %d categor%s) ---\n", 
               subscriber_id, 
               subscriber_id + 1,
               subscriber_id == 0 ? "y" : "ies");
        
        // Lire les catégories 0 à subscriber_id
        for (int cat_idx = 0; cat_idx <= subscriber_id; cat_idx++) {
            printf("[Subscriber %d] Opening device %s for reading...\n", 
                   subscriber_id, categories[cat_idx].device_path);
            
            // APPEL SYSTÈME: open() -> déclenche device_open() dans le kernel
            int fd = open(categories[cat_idx].device_path, O_RDONLY);
            if (fd < 0) {
                fprintf(stderr, "[Subscriber %d] ERROR: Failed to open %s: %s\n", 
                        subscriber_id, categories[cat_idx].device_path, strerror(errno));
                continue;
            }
            
            // Buffer pour lire le message
            char buffer[BUFFER_SIZE];
            memset(buffer, 0, BUFFER_SIZE);
            
            // APPEL SYSTÈME: read() -> déclenche device_read() dans le kernel
            ssize_t bytes_read = read(fd, buffer, BUFFER_SIZE - 1);
            if (bytes_read < 0) {
                fprintf(stderr, "[Subscriber %d] ERROR: Failed to read from %s: %s\n", 
                        subscriber_id, categories[cat_idx].device_path, strerror(errno));
            } else if (bytes_read == 0) {
                printf("[Subscriber %d] ⚠ No message in category %s\n", 
                       subscriber_id, categories[cat_idx].category_name);
            } else {
                buffer[bytes_read] = '\0';
                printf("[Subscriber %d] ✓ Received %zd bytes from %s:\n", 
                       subscriber_id, bytes_read, categories[cat_idx].category_name);
                printf("                  \"%s\"\n", buffer);
            }
            
            // APPEL SYSTÈME: close() -> déclenche device_release() dans le kernel
            close(fd);
            
            usleep(1000000); // 1000ms entre chaque lecture
        }
        
        printf("\n");
    }
    
    printf("========================================\n");
    printf("   USERSPACE SCENARIO COMPLETED\n");
    printf("========================================\n");
    printf("\nCheck kernel logs with: dmesg | tail -50\n\n");
    
    return 0;
}