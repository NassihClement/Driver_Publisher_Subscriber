#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/kdev_t.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include "driver.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("VotreNom");
MODULE_DESCRIPTION("Module Publisher/Subscriber - Interactive Driver");

#define NUM_CATEGORIES 5

// Variables globales
canal* my_canal = NULL;
static dev_t ma_dev_t;
static struct cdev mon_cdev;
static struct class *mon_class = NULL;
static struct mutex canal_mutex;  // Protection contre accès concurrents

// ============================================
// FILE OPERATIONS
// ============================================
static int device_open(struct inode *inode, struct file *filp) {
    int minor = MINOR(inode->i_rdev);
    int flags = filp->f_flags & O_ACCMODE;
    int result;
    
    if (minor < 0 || minor >= NUM_CATEGORIES) {
        printk(KERN_ERR "mon_module: Invalid minor number %d\n", minor);
        return -EINVAL;
    }
    
    mutex_lock(&canal_mutex);
    
    // Vérifier si la catégorie existe déjà
    int catIndex = -1;
    if (my_canal->cat[minor].name != NULL) {
        catIndex = minor;
    }
    
    // Si la catégorie n'existe pas et qu'on ouvre en WRONLY, la créer
    if (catIndex < 0 && flags == O_WRONLY) {
        // Créer un nom par défaut basé sur le minor
        char default_name[32];
        snprintf(default_name, sizeof(default_name), "Category_%d", minor);
        
        // Allouer de la mémoire pour le nom
        char* cat_name = kmalloc(strlen(default_name) + 1, GFP_KERNEL);
        if (!cat_name) {
            mutex_unlock(&canal_mutex);
            return -ENOMEM;
        }
        strcpy(cat_name, default_name);
        
        // Créer la catégorie
        set_category(&my_canal->cat[minor], cat_name, permission);
        my_canal->next_free_index = minor + 1;
        
        printk(KERN_INFO "mon_module: Category '%s' created at index %d\n", cat_name, minor);
        catIndex = minor;
    }
    
    // Appeler open_biblio() en fonction du mode d'ouverture
    if (flags == O_RDONLY) {
        if (catIndex < 0) {
            printk(KERN_ERR "mon_module: Category at index %d does not exist\n", minor);
            mutex_unlock(&canal_mutex);
            return -ENOENT;
        }
        result = open_biblio(my_canal->cat[minor].name, O_RDONLY, 0);
        printk(KERN_INFO "mon_module: [OPEN] Device %d (%s) opened for READING\n", 
               minor, my_canal->cat[minor].name);
    } 
    else if (flags == O_WRONLY) {
        result = open_biblio(my_canal->cat[minor].name, O_WRONLY, 0);
        printk(KERN_INFO "mon_module: [OPEN] Device %d (%s) opened for WRITING\n", 
               minor, my_canal->cat[minor].name);
    }
    else {
        printk(KERN_ERR "mon_module: Invalid open mode\n");
        mutex_unlock(&canal_mutex);
        return -EINVAL;
    }
    
    mutex_unlock(&canal_mutex);
    
    if (result < 0) {
        printk(KERN_ERR "mon_module: open_biblio() failed with %d\n", result);
        return result;
    }
    
    filp->private_data = (void*)(long)result;
    return 0;
}

static int device_release(struct inode *inode, struct file *filp) {
    int fd = (long)filp->private_data;
    int result;
    
    mutex_lock(&canal_mutex);
    
    // Appeler close_biblio()
    result = close_biblio(fd);
    
    mutex_unlock(&canal_mutex);
    
    if (result < 0) {
        printk(KERN_ERR "mon_module: close_biblio() failed\n");
        return result;
    }
    
    printk(KERN_INFO "mon_module: [CLOSE] Device closed (category '%s')\n", 
           my_canal->cat[fd].name);
    return 0;
}

static ssize_t device_read(struct file *filp, char __user *buffer, size_t len, loff_t *offset) {
    int fd = (long)filp->private_data;
    char* kernel_buffer;
    int msg_size;
    int bytes_read;
    
    if (fd < 0 || fd >= NUM_CATEGORIES) {
        printk(KERN_ERR "mon_module: Invalid fd %d\n", fd);
        return -EINVAL;
    }
    
    mutex_lock(&canal_mutex);
    
    // Vérifier s'il y a un message à lire
    msg_size = my_canal->cat[fd].msg.length;
    if (msg_size == 0) {
        printk(KERN_INFO "mon_module: [READ] No message in category '%s'\n", 
               my_canal->cat[fd].name);
        mutex_unlock(&canal_mutex);
        return 0;
    }
    
    // Allouer un buffer kernel
    kernel_buffer = kmalloc(msg_size + 1, GFP_KERNEL);
    if (!kernel_buffer) {
        mutex_unlock(&canal_mutex);
        return -ENOMEM;
    }
    
    // Appeler read_biblio()
    bytes_read = read_biblio(fd, kernel_buffer, msg_size);
    
    mutex_unlock(&canal_mutex);
    
    if (bytes_read < 0) {
        printk(KERN_ERR "mon_module: read_biblio() failed with %d\n", bytes_read);
        kfree(kernel_buffer);
        return bytes_read;
    }
    
    // Copier vers userspace
    if (copy_to_user(buffer, kernel_buffer, bytes_read)) {
        kfree(kernel_buffer);
        return -EFAULT;
    }
    
    printk(KERN_INFO "mon_module: [READ] %d bytes read from category '%s': %s\n", 
           bytes_read, my_canal->cat[fd].name, kernel_buffer);
    
    kfree(kernel_buffer);
    return bytes_read;
}

static ssize_t device_write(struct file *filp, const char __user *buffer, size_t len, loff_t *offset) {
    int fd = (long)filp->private_data;
    char* kernel_buffer;
    int bytes_written;
    
    if (fd < 0 || fd >= NUM_CATEGORIES) {
        printk(KERN_ERR "mon_module: Invalid fd %d\n", fd);
        return -EINVAL;
    }
    
    if (len == 0 || len >= 1024) {
        printk(KERN_ERR "mon_module: Invalid message size %zu\n", len);
        return -EINVAL;
    }
    
    // Allouer buffer kernel
    kernel_buffer = kmalloc(len + 1, GFP_KERNEL);
    if (!kernel_buffer) {
        return -ENOMEM;
    }
    
    // Copier depuis userspace
    if (copy_from_user(kernel_buffer, buffer, len)) {
        kfree(kernel_buffer);
        return -EFAULT;
    }
    kernel_buffer[len] = '\0';
    
    mutex_lock(&canal_mutex);
    
    // Appeler write_biblio()
    bytes_written = write_biblio(fd, kernel_buffer, len);
    
    mutex_unlock(&canal_mutex);
    
    kfree(kernel_buffer);
    
    if (bytes_written < 0) {
        printk(KERN_ERR "mon_module: write_biblio() failed with %d\n", bytes_written);
        return bytes_written;
    }
    
    printk(KERN_INFO "mon_module: [WRITE] %d bytes written to category '%s'\n", 
           bytes_written, my_canal->cat[fd].name);
    
    return bytes_written;
}

// Structure pour ioctl - permet de créer des catégories depuis userspace
#define IOCTL_CREATE_CATEGORY _IOW('k', 1, char*)

static long device_ioctl(struct file *filp, unsigned int cmd, unsigned long arg) {
    char cat_name[256];
    int result;
    
    switch(cmd) {
        case IOCTL_CREATE_CATEGORY:
            if (copy_from_user(cat_name, (char*)arg, sizeof(cat_name))) {
                return -EFAULT;
            }
            
            mutex_lock(&canal_mutex);
            result = open_biblio(cat_name, O_CREAT, permission);
            mutex_unlock(&canal_mutex);
            
            if (result < 0) {
                printk(KERN_ERR "mon_module: Failed to create category '%s'\n", cat_name);
                return result;
            }
            
            printk(KERN_INFO "mon_module: [IOCTL] Category '%s' created (fd=%d)\n", 
                   cat_name, result);
            
            // Fermer immédiatement après création
            mutex_lock(&canal_mutex);
            close_biblio(result);
            mutex_unlock(&canal_mutex);
            
            return 0;
            
        default:
            return -EINVAL;
    }
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = device_open,
    .read = device_read,
    .write = device_write,
    .release = device_release,
    .unlocked_ioctl = device_ioctl,
};

// ============================================
// INITIALISATION DU MODULE
// ============================================

static int __init mon_module_init(void) {
    int result;
    int i;
    char* category_names[] = {"Science", "Literature", "History", "Technology", "Art"};

    printk(KERN_INFO "mon_module: *** Module loading ***\n");
    
    // Initialiser le mutex
    mutex_init(&canal_mutex);
    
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
   
    // Enregistrer le device driver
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
    
    printk(KERN_INFO "\nmon_module: *** Ready for Publisher/Subscriber applications! ***\n");
    printk(KERN_INFO "mon_module: Devices: /dev/mon_piloto_0 to /dev/mon_piloto_4\n\n");

    return 0;
}

static void __exit mon_module_exit(void) {
    int i;
    
    printk(KERN_INFO "mon_module: *** Module unloading ***\n");
    
    // Supprimer les fichiers devices
    for (i = 0; i < NUM_CATEGORIES; i++) {
        device_destroy(mon_class, MKDEV(MAJOR(ma_dev_t), i));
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
    
    printk(KERN_INFO "mon_module: *** Module unloaded ***\n");
}

module_init(mon_module_init);
module_exit(mon_module_exit);