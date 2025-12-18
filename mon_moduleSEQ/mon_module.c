#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/kdev_t.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include "driver.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("VotreNom");
MODULE_DESCRIPTION("Module Publisher/Subscriber - Simulated Driver");

#define NUM_CATEGORIES 5

// Variables globales
canal* my_canal = NULL;
static dev_t ma_dev_t;
static struct cdev mon_cdev;
static struct class *mon_class = NULL;

// ============================================
// FILE OPERATIONS (pour interagir avec /dev)
// ============================================

static int device_open(struct inode *inode, struct file *filp) {
    int minor = MINOR(inode->i_rdev);
    if (minor < 0 || minor >= NUM_CATEGORIES)
        return -EINVAL;
    
    printk(KERN_INFO "mon_module: Device /dev/mon_piloto_%d opened (category '%s')\n", 
           minor, my_canal->cat[minor].name);
    filp->private_data = (void*)(long)minor;
    return 0;
}

static int device_release(struct inode *inode, struct file *filp) {
    int minor = MINOR(inode->i_rdev);
    if (minor >= 0 && minor < NUM_CATEGORIES)
        printk(KERN_INFO "mon_module: Device /dev/mon_piloto_%d closed\n", minor);
    return 0;
}

static ssize_t device_read(struct file *filp, char __user *buffer, size_t len, loff_t *offset) {
    int minor = (long)filp->private_data;
    
    if (minor < 0 || minor >= NUM_CATEGORIES)
        return -EINVAL;
    
    category* cat = &my_canal->cat[minor];
    
    // Afficher le contenu de la catégorie (qui a été écrit pendant init)
    if (cat->msg.content && cat->msg.length > 0) {
        printk(KERN_INFO "mon_module: [READ] Category '%s' contains: \"%s\" (%d bytes)\n", 
               cat->name, cat->msg.content, cat->msg.length);
    } else {
        printk(KERN_INFO "mon_module: [READ] Category '%s' is empty\n", cat->name);
    }
    
    return 0;
}

static ssize_t device_write(struct file *filp, const char __user *buffer, size_t len, loff_t *offset) {
    int minor = (long)filp->private_data;
    
    printk(KERN_INFO "mon_module: [WRITE] Attempt to write to /dev/mon_piloto_%d (read-only after init)\n", minor);
    
    // On pourrait permettre d'écraser, mais pour l'instant on refuse
    return -EROFS;  // Read-only file system
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = device_open,
    .read = device_read,
    .write = device_write,
    .release = device_release,
};

// ============================================
// SCÉNARIO AUTOMATIQUE (comme main.c)
// ============================================

static int execute_scenario(void) {
    int i, j;
    char* category_names[] = {"Science", "Literature", "History", "Technology", "Art"};
    
    printk(KERN_INFO "\n========================================\n");
    printk(KERN_INFO "     DÉBUT DU SCÉNARIO AUTOMATIQUE     \n");
    printk(KERN_INFO "========================================\n\n");
    
    // PHASE 1 : PUBLISHER CRÉE LES CATÉGORIES
    printk(KERN_INFO "=== PHASE 1: Publisher creates categories ===\n");
    
    for (i = 0; i < NUM_CATEGORIES; i++) {
        printk(KERN_INFO "mon_module: Creating category %d: %s\n", i, category_names[i]);
        int fd = open_biblio(category_names[i], O_CREAT, permission);
        if (fd < 0) {
            printk(KERN_ERR "mon_module: Failed to create category %s (error: %d)\n", category_names[i], fd);
            return fd;
        }
        printk(KERN_INFO "mon_module: Category '%s' created (fd=%d)\n", category_names[i], fd);
        close_biblio(fd);
    }
    
    printk(KERN_INFO "\n");
    
    // ==========================================
    // PHASE 2 : PUBLISHER ÉCRIT DANS LES CATÉGORIES
    // ==========================================
    printk(KERN_INFO "=== PHASE 2: Publisher writes messages ===\n");
    
    for (i = 0; i < NUM_CATEGORIES; i++) {
        printk(KERN_INFO "mon_module: Opening category %d for writing: %s\n", i, category_names[i]);
        int fd = open_biblio(category_names[i], O_WRONLY, 0);
        if (fd < 0) {
            printk(KERN_ERR "mon_module: Failed to open category %s for writing (error: %d)\n", category_names[i], fd);
            continue;
        }
        
        // Utiliser des constantes à la place de snprintf qui peut causer des problèmes en kernel
        const char* messages[] = {
            "Message for Science",
            "Message for Literature",
            "Message for History",
            "Message for Technology",
            "Message for Art"
        };
        
        if (i >= NUM_CATEGORIES) {
            printk(KERN_ERR "mon_module: Index out of bounds\n");
            close_biblio(fd);
            continue;
        }
        
        int msg_len = strlen(messages[i]);
        int bytes_written = write_biblio(fd, (char*)messages[i], msg_len);
        if (bytes_written > 0) {
            printk(KERN_INFO "mon_module: Publisher wrote message in category '%s' (%d bytes)\n", 
                   category_names[i], bytes_written);
        } else {
            printk(KERN_ERR "mon_module: Write failed with error %d\n", bytes_written);
        }
        
        close_biblio(fd);
    }
    
    printk(KERN_INFO "\n");
    
    // ==========================================
    // PHASE 3 : SUBSCRIBERS LISENT LES MESSAGES
    // ==========================================
    printk(KERN_INFO "=== PHASE 3: Subscribers read messages ===\n");
    
    // Chaque subscriber i est abonné aux catégories 0 à i (comme dans main.c)
    for (i = 0; i < NUM_CATEGORIES; i++) {
        printk(KERN_INFO "--- Subscriber %d (subscribed to %d categories) ---\n", i, i+1);
        
        for (j = 0; j <= i; j++) {
            if (j >= NUM_CATEGORIES) {
                printk(KERN_ERR "mon_module: Index j out of bounds (%d >= %d)\n", j, NUM_CATEGORIES);
                break;
            }
            
            int fd = open_biblio(category_names[j], O_RDONLY, 0);
            if (fd < 0) {
                printk(KERN_ERR "mon_module: Subscriber %d failed to open category %s (error: %d)\n", 
                       i, category_names[j], fd);
                continue;
            }
            
            // Vérifier les bounds avant d'accéder
            if (fd >= NUM_CATEGORIES) {
                printk(KERN_ERR "mon_module: FD out of bounds\n");
                close_biblio(fd);
                continue;
            }
            
            // Récupérer la taille du message
            int sizeMsg = my_canal->cat[fd].msg.length;
            
            if (sizeMsg > 0 && sizeMsg < 1024) {
                char* buffer = kmalloc(sizeMsg + 1, GFP_KERNEL);
                if (buffer) {
                    int bytes_read = read_biblio(fd, buffer, sizeMsg);
                    if (bytes_read > 0) {
                        printk(KERN_INFO "mon_module: Subscriber %d read message from category '%s' (%d bytes)\n", 
                               i, category_names[j], bytes_read);
                    } else {
                        printk(KERN_ERR "mon_module: Read failed with error %d\n", bytes_read);
                    }
                    kfree(buffer);
                } else {
                    printk(KERN_ERR "mon_module: Failed to allocate buffer\n");
                }
            } else if (sizeMsg == 0) {
                printk(KERN_INFO "mon_module: Subscriber %d: no message in category '%s'\n", 
                       i, category_names[j]);
            } else {
                printk(KERN_ERR "mon_module: Invalid message size %d\n", sizeMsg);
            }
            
            close_biblio(fd);
        }
    }
    
    printk(KERN_INFO "\n========================================\n");
    printk(KERN_INFO "       FIN DU SCÉNARIO AUTOMATIQUE      \n");
    printk(KERN_INFO "========================================\n\n");
    
    return 0;
}

// ============================================
// INITIALISATION ET NETTOYAGE DU MODULE
// ============================================

static int __init mon_module_init(void) {
    int result;
    int i;

    printk(KERN_INFO "mon_module: *** Module chargé ***\n");
    printk(KERN_INFO "mon_module: Initializing canal...\n");
    
    // Allouer le canal
    my_canal = kmalloc(sizeof(canal), GFP_KERNEL);
    if (!my_canal) {
        printk(KERN_ERR "mon_module: Failed to allocate canal\n");
        return -ENOMEM;
    }
    
    my_canal->nb_categories = NUM_CATEGORIES;
    my_canal->next_free_index = 0;
    my_canal->cat = kcalloc(NUM_CATEGORIES, sizeof(category), GFP_KERNEL);
    if (!my_canal->cat) {
        printk(KERN_ERR "mon_module: Failed to allocate categories\n");
        kfree(my_canal);
        return -ENOMEM;
    }
    
    printk(KERN_INFO "mon_module: Canal initialized with %d categories\n", NUM_CATEGORIES);
    
    // EXÉCUTER LE SCÉNARIO AUTOMATIQUEMENT
    result = execute_scenario();
    if (result != 0) {
        printk(KERN_ERR "mon_module: Scenario execution failed\n");
        kfree(my_canal->cat);
        kfree(my_canal);
        return result;
    }
    
    // Enregistrer le device driver
    printk(KERN_INFO "mon_module: Registering device driver...\n");
    
    result = alloc_chrdev_region(&ma_dev_t, 0, NUM_CATEGORIES, "mon_piloto");
    if (result < 0) {
        printk(KERN_ERR "mon_module: Failed to allocate chrdev region\n");
        kfree(my_canal->cat);
        kfree(my_canal);
        return result;
    }

    printk(KERN_INFO "mon_module: Major number = %d\n", MAJOR(ma_dev_t));

    cdev_init(&mon_cdev, &fops);
    mon_cdev.owner = THIS_MODULE;
    result = cdev_add(&mon_cdev, ma_dev_t, NUM_CATEGORIES);
    if (result < 0) {
        printk(KERN_ERR "mon_module: Failed to add cdev\n");
        unregister_chrdev_region(ma_dev_t, NUM_CATEGORIES);
        kfree(my_canal->cat);
        kfree(my_canal);
        return result;
    }

    mon_class = class_create("mon_piloto_class");
    if (IS_ERR(mon_class)) {
        printk(KERN_ERR "mon_module: Failed to create class\n");
        cdev_del(&mon_cdev);
        unregister_chrdev_region(ma_dev_t, NUM_CATEGORIES);
        kfree(my_canal->cat);
        kfree(my_canal);
        return PTR_ERR(mon_class);
    }

    // Créer les fichiers devices
    for (i = 0; i < NUM_CATEGORIES; i++) {
        device_create(mon_class, NULL, MKDEV(MAJOR(ma_dev_t), i), NULL, "mon_piloto_%d", i);
        printk(KERN_INFO "mon_module: Device /dev/mon_piloto_%d created for category '%s'\n", 
               i, my_canal->cat[i].name);
    }
    
    printk(KERN_INFO "\nmon_module: *** Initialization complete! ***\n");
    printk(KERN_INFO "mon_module: Use 'cat /dev/mon_piloto_X' to view category contents\n");
    printk(KERN_INFO "mon_module: Use 'dmesg | tail -100' to see all logs\n\n");

    return 0;
}

static void __exit mon_module_exit(void) {
    int i;
    
    printk(KERN_INFO "mon_module: *** Module unloading ***\n");
    
    // Supprimer les fichiers devices
    for (i = 0; i < NUM_CATEGORIES; i++) {
        device_destroy(mon_class, MKDEV(MAJOR(ma_dev_t), i));
        printk(KERN_INFO "mon_module: Device /dev/mon_piloto_%d destroyed\n", i);
    }

    class_destroy(mon_class);
    cdev_del(&mon_cdev);
    unregister_chrdev_region(ma_dev_t, NUM_CATEGORIES);
    
    // Libérer le canal
    if (my_canal) {
        if (my_canal->cat) {
            for (i = 0; i < NUM_CATEGORIES; i++) {
                if (my_canal->cat[i].msg.content)
                    kfree(my_canal->cat[i].msg.content);
            }
            kfree(my_canal->cat);
        }
        kfree(my_canal);
    }
    
    printk(KERN_INFO "mon_module: *** Module unloaded successfully ***\n");
}

module_init(mon_module_init);
module_exit(mon_module_exit);

