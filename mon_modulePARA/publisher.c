#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>

#define NUM_CATEGORIES 5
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
    
    printf("========================================\n");
    printf("      PUBLISHER STARTING\n");
    printf("========================================\n\n");
    
    // Phase 0: Créer les catégories via ioctl
    printf("=== PHASE: Creating categories ===\n");
    int control_fd = open("/dev/mon_piloto_0", O_WRONLY);
    if (control_fd < 0) {
        // Si ça échoue, on peut aussi créer implicitement en ouvrant en écriture
        printf("[Publisher] Note: Will create categories on first write\n");
    } else {
        for (int i = 0; i < NUM_CATEGORIES; i++) {
            if (ioctl(control_fd, IOCTL_CREATE_CATEGORY, categories[i].category_name) == 0) {
                printf("[Publisher] ✓ Category '%s' created\n", categories[i].category_name);
            } else {
                printf("[Publisher] ⚠ Category '%s' already exists or error\n", 
                       categories[i].category_name);
            }
        }
        close(control_fd);
    }
    
    printf("\n");
    sleep(3);
    
    // Phase 1: Publier des messages dans chaque catégorie
    printf("=== PHASE: Publishing messages ===\n");
    for (int i = 0; i < NUM_CATEGORIES; i++) {
        printf("\n[Publisher] Opening device %s (category: %s)...\n", 
               categories[i].device_path, categories[i].category_name);
        
        int fd = open(categories[i].device_path, O_WRONLY);
        if (fd < 0) {
            fprintf(stderr, "[Publisher] ERROR: Failed to open %s: %s\n", 
                    categories[i].device_path, strerror(errno));
            continue;
        }
        
        char message[256];
        snprintf(message, sizeof(message), 
                 "Message from publisher for category %s", 
                 categories[i].category_name);
        
        ssize_t bytes_written = write(fd, message, strlen(message));
        if (bytes_written < 0) {
            fprintf(stderr, "[Publisher] ERROR: Failed to write to %s: %s\n", 
                    categories[i].device_path, strerror(errno));
        } else {
            printf("[Publisher] ✓ Wrote %zd bytes to %s: \"%s\"\n", 
                   bytes_written, categories[i].category_name, message);
        }
        
        close(fd);
        usleep(100000);
    }
    
    printf("\n========================================\n");
    printf("      PUBLISHER COMPLETED\n");
    printf("========================================\n\n");
    
    return 0;
}