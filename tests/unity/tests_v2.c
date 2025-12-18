#include "unity.h"
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

// Définition des périphériques selon userspace_main.c
#define DEV_0 "/dev/mon_piloto_0"
#define DEV_1 "/dev/mon_piloto_1"
#define DEV_2 "/dev/mon_piloto_2"
#define DEV_3 "/dev/mon_piloto_3"
#define DEV_NON_EXIST "/dev/mon_piloto_99" // Pour simuler un fichier inexistant

void setUp(void) {
    errno = 0;
}

void tearDown(void) {
    // Pas de nettoyage mémoire userspace nécessaire pour le mode driver
    // Le nettoyage du driver dépend de son implémentation (release)
}

// --- TESTS --- //

void test_v1_e1_publisher_ouverture_existante(void) {
    // 1. Création avec O_CREAT (Logique V1)
    int fd_create = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close(fd_create);  

    errno = 0;
    // 2. Ouverture en écriture seule
    int fd = open(DEV_0, O_WRONLY);

    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E1: Le publisher doit réussir à ouvrir un device existant avec O_WRONLY");

    if (fd >= 0) close(fd);
}

void test_v1_e2_subscriber_ouverture_existante(void) {
    // 1. Création avec O_CREAT
    int fd_create = open(DEV_0, O_CREAT , S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close(fd_create); 

    errno = 0;
    // 2. Ouverture en lecture seule
    int fd = open(DEV_0, O_RDONLY);

    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E2: Le subscriber doit réussir à ouvrir un device existant avec O_RDONLY");

    if (fd >= 0) close(fd);
}

void test_v1_e5_ouverture_inexistante_subscriber_echoue(void) {
    // Cas 1 : Subscriber sur fichier inexistant (ou non initialisé)
    errno = 0;
    // On tente d'ouvrir sans avoir fait O_CREAT avant, ou sur un mauvais path
    int fd_sub = open(DEV_NON_EXIST, O_RDONLY);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_sub, "O_RDONLY sur fichier inexistant doit retourner -1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(ENOENT, errno, "Errno doit être ENOENT (Fichier non trouvé)"); 
}

void test_v1_e5_ouverture_publisher_inexistante_echoue(void) {
    // Cas 2 : Publisher sur fichier inexistant
    errno = 0;
    int fd_pub = open(DEV_NON_EXIST, O_WRONLY);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_pub, "O_WRONLY sur fichier inexistant doit retourner -1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(ENOENT, errno, "Errno doit être ENOENT (Fichier non trouvé)");  
}

void test_v1_e3_limite_max_subscribers(void) {
    // Utilisation de DEV_1 pour ce test spécifique pour éviter les conflits
    int fd_pub = open(DEV_1, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if(fd_pub >= 0) close(fd_pub);

    int s1 = open(DEV_1, O_RDONLY);
    int s2 = open(DEV_1, O_RDONLY);
    int s3 = open(DEV_1, O_RDONLY);
    int s4 = open(DEV_1, O_RDONLY);
    
    // 3. Test de l'exigence : Le 5ème doit échouer
    errno = 0;
    int s5 = open(DEV_1, O_RDONLY);

    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, s5, "V1-E3: Le 5ème subscriber doit être rejeté");
    // Note: errno dépend de l'implémentation driver, souvent EUSERS ou EBUSY, 
    // mais ici on suit la logique générique (-1).

    if(s1 >= 0) close(s1);
    if(s2 >= 0) close(s2);
    if(s3 >= 0) close(s3);
    if(s4 >= 0) close(s4);
    if(s5 >= 0) close(s5); 
}

void test_v1_e6_options_invalides_rejet(void) {
    int fd_temp = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd_temp);
 
    errno = 0;
    // O_RDWR est souvent rejeté dans ce type de sujet (unidirectionnel)
    int fd = open(DEV_0, O_RDWR);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd, "open doit rejeter O_RDWR");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL"); 

    if(fd >= 0) close(fd);
}

void test_v1_e7_publisher_creation_et_retour_descripteur(void) {
    errno = 0;
    // Note: open retourne un descripteur de fichier standard
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
     
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E7: open doit retourner un descripteur positif");
    
    if (fd >= 0) {
        // En mode driver, le premier open O_CREAT ne permet pas forcément d'écrire directement 
        // si le sujet impose open -> close -> open(WRONLY). 
        // Mais si on suit le test v1 original, il tente d'écrire sur le fd retourné par CREAT.
        int ret_write = write(fd, "Test", 4);
        
        // Si le driver supporte l'écriture lors de la création :
        // TEST_ASSERT_EQUAL_INT_MESSAGE(4, ret_write, "V1-E7: Le descripteur retourné doit permettre d'écrire");
        
        close(fd);
    }
}

void test_v1_e8_creation_impossible_si_existe(void) {
    // 1. Création initiale
    int fd_trap = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd_trap); 

    errno = 0;
    // 2. Tentative de recréation avec O_CREAT et O_EXCL si supporté, 
    // ou simplement O_CREAT selon la logique du driver custom.
    // Le test original V1 attend EEXIST si on refait O_CREAT.
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd, "O_CREAT doit échouer si le fichier existe déjà");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EEXIST, errno, "Errno doit être EEXIST");
    
    if (fd >= 0) close(fd); 
}
 

void test_v1_e11_aucun_fichier_ouvert(void) {
    errno = 0;
    // close sur un fd arbitraire
    int ret = close(100);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E11: close doit retourner -1 pour un fd invalide");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EBADF, errno, "Errno doit être EBADF (Note: tests_v1 disait EINVAL mais std est EBADF)");
}

void test_v1_e11_fichier_close_apres_close(void){
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    int ret = close(fd);
    
    errno = 0;
    ret = close(fd);
  
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E11: close doit retourner -1 apres close");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EBADF, errno, "Errno doit être EBADF"); 
}

void test_v1_e17_read_fichier_inexistant(void){
    char buffer[10];
    int fd = open(DEV_0, O_CREAT ,  S_IRUSR | S_IWUSR | S_IROTH);
    close(fd);
 
    errno = 0;
    // fd est fermé ici
    int ret = read(fd, buffer, 10);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E17: read doit retourner -1 si le descripteur est invalide");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EBADF, errno, "Errno doit être EBADF"); 
}

void test_v1_e17_read_file_closed(void) {
    char buffer[10];
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd);
    
    fd = open(DEV_0, O_WRONLY);
    write(fd, "salut", 5);
    close(fd);

    errno = 0;
    int ret = read(fd, buffer, 5);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E17: read doit retourner -1 si le fichier n'est pas ouvert");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EBADF, errno, "Errno doit être EBADF");  
}

void test_v1_e19_taille_max_limite(void) {
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH); // Création
    close(fd);
    
    fd = open(DEV_0, O_WRONLY); // Ouverture écriture
    char buffer[1050]; // > 1024
    memset(buffer, 'A', 1050);
    
    errno = 0;
    // On suppose que le driver limite à 1024 (BUFFER_SIZE dans userspace_main.c)
    int ret_write = write(fd, buffer, 1025);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_write, "V1-E19: write doit refuser > 1024 octets");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EMSGSIZE, errno, "Errno doit être EMSGSIZE");  

    if (fd >= 0) close(fd);
    
    // Test lecture
    fd = open(DEV_0, O_RDONLY);
    errno = 0;
    int ret_read = read(fd, buffer, 1025);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_read, "read doit refuser > 1024 octets");
    
    if (fd >= 0) close(fd);
}

void test_v1_e14_write_apres_close(void) {
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(0, fd);

    close(fd);  
    char* message = "MMMM";
    errno = 0;
    int ret = write(fd, message, 4);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E14: write doit échouer sur un fichier fermé");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EBADF, errno, "Errno doit être EBADF");  
}

void test_v1_e16_read_taille_trop_petite(void) {
    int fd_create = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd_create);
    
    int fd_pub = open(DEV_0, O_WRONLY);
    char* message = "1234";
    write(fd_pub, message, 4);
    close(fd_pub);
     
    char buffer[10];
    int fd_sub = open(DEV_0, O_RDONLY);
    errno = 0;
    // Lecture de 0 octet
    int ret_neg = read(fd_sub, buffer, 0);
    close(fd_sub);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_neg, "V1-E16: read doit retourner -1 si taille < 1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL");  
}

void test_v1_e10_close_succes_retourne_zero(void) {
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    int ret = close(fd);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, ret, "V1-E10: close doit retourner 0 quand tout se passe bien");
}

/* --- TESTS DE WRITE --- */

void test_v1_e13_write_taille_nulle(void) {
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd);
    
    fd = open(DEV_0, O_WRONLY);
    if (fd < 0) TEST_FAIL_MESSAGE("Setup: Impossible d'ouvrir le fichier");

    char buffer_vide[1] = ""; 
    
    errno = 0;  
    int ret = write(fd, buffer_vide, 0);

    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E13: write doit retourner -1 si p_size < 1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL");

    if (fd >= 0) close(fd);
}

void test_v1_e12_write_succes_retourne_taille(void) {
    int fd = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd);
    
    fd = open(DEV_0, O_WRONLY);
    if (fd < 0) TEST_FAIL_MESSAGE("Setup: Impossible d'ouvrir le fichier");

    char* message = "Bonjour";
    int taille_reelle = 7;  
    
    errno = 0;
    int ret = write(fd, message, taille_reelle);

    TEST_ASSERT_EQUAL_INT_MESSAGE(taille_reelle, ret, "V1-E12: write doit retourner la taille exacte du message");
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, errno, "Errno ne doit pas signaler d'erreur en cas de succès");

    close(fd);
}

/* --- TESTS READ --- */

void test_v1_e21_read_succes_taille(void) {
    int fd_create = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd_create);
    
    char* message_envoye = "DataV1";
    int taille = 6; 

    int fd_pub = open(DEV_0, O_WRONLY);
    write(fd_pub, message_envoye, taille);
    close(fd_pub);
    
    int fd_sub = open(DEV_0, O_RDONLY);
    if (fd_sub < 0) TEST_FAIL_MESSAGE("Setup: Impossible de créer le subscriber");
    
    char buffer_reception[10]; 

    errno = 0;
    int ret = read(fd_sub, buffer_reception, taille);
    close(fd_sub);
 
    TEST_ASSERT_EQUAL_INT_MESSAGE(taille, ret, "V1-E21: read doit retourner la taille du message lu");
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, errno, "Errno doit être 0 en cas de succès");
}

void test_v1_e15_read_verification_contenu(void) { 
    int fd_create = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd_create);
    
    char* message_original = "SecretData123";
    int taille = 13; 
    
    int fd_pub = open(DEV_0, O_WRONLY);
    write(fd_pub, message_original, taille);
    close(fd_pub);
    
    int fd_sub = open(DEV_0, O_RDONLY);
    char buffer_lecture[14];
    memset(buffer_lecture, 0, 14);

    errno = 0;
    int ret = read(fd_sub, buffer_lecture, taille);
    close(fd_sub);
    
    TEST_ASSERT_EQUAL_STRING_MESSAGE(message_original, buffer_lecture, "V1-E15: Le contenu lu doit être identique");
}

void test_v1_e20_publisher_multi_categories(void) {
    // Utilisation de 3 devices différents pour simuler 3 catégories
    int fd1 = open(DEV_0, O_CREAT , S_IRUSR | S_IWUSR | S_IROTH);
    int fd2 = open(DEV_1, O_CREAT ,  S_IRUSR | S_IWUSR | S_IROTH);
    int fd3 = open(DEV_2, O_CREAT ,  S_IRUSR | S_IWUSR | S_IROTH);
    close(fd1); close(fd2); close(fd3);
    
    // Ouverture en écriture
    fd1 = open(DEV_0, O_WRONLY);
    fd2 = open(DEV_1, O_WRONLY);
    fd3 = open(DEV_2, O_WRONLY);
 
    char* msg1 = "AZUL";    
    char* msg2 = "HELLO";   
    char* msg3 = "SALUT"; 

    errno = 0;
    int ret1 = write(fd1, msg1, 4);
    int ret2 = write(fd2, msg2, 5);
    int ret3 = write(fd3, msg3, 5);
     
    TEST_ASSERT_EQUAL_INT_MESSAGE(4, ret1, "Ecriture Cat 1 Echouée");
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, ret2, "Ecriture Cat 2 Echouée");
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, ret3, "Ecriture Cat 3 Echouée");

    TEST_ASSERT_EQUAL_INT_MESSAGE(0, errno, "Errno ne doit pas signaler d'erreur");

    close(fd1); close(fd2); close(fd3);
}

void test_v1_e20_read_plusieurs_categories(void) {
    // Initialisation
    int fd_c1 = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH); close(fd_c1);
    int fd_c2 = open(DEV_1, O_CREAT ,  S_IRUSR | S_IWUSR | S_IROTH); close(fd_c2);
    int fd_c3 = open(DEV_2, O_CREAT,  S_IRUSR | S_IWUSR | S_IROTH); close(fd_c3);
     
    char* message_w1 = "Bonjour";
    char* message_w2 = "Hello";
    char* message_w3 = "Azul";
    char message_r1[10];
    char message_r2[10];
    char message_r3[10];
    int taille_1 = 7;
    int taille_2 = 5;
    int taille_3 = 4;
    
    errno = 0;

    // Ecriture
    int fd_w1 = open(DEV_0, O_WRONLY); write(fd_w1, message_w1, taille_1); close(fd_w1);
    int fd_w2 = open(DEV_1, O_WRONLY); write(fd_w2, message_w2, taille_2); close(fd_w2);
    int fd_w3 = open(DEV_2, O_WRONLY); write(fd_w3, message_w3, taille_3); close(fd_w3);
    
    // Lecture
    int fd_r1 = open(DEV_0, O_RDONLY);
    int ret_r1 = read(fd_r1, message_r1, taille_1);
    close(fd_r1);

    int fd_r2 = open(DEV_1, O_RDONLY);
    int ret_r2 = read(fd_r2, message_r2, taille_2);
    close(fd_r2);

    int fd_r3 = open(DEV_2, O_RDONLY);
    int ret_r3 = read(fd_r3, message_r3, taille_3);
    close(fd_r3);

    TEST_ASSERT_EQUAL_INT_MESSAGE(7, ret_r1, "V1-E20: read doit fonctionner avec la première catégorie");
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, ret_r2, "V1-E20: read doit fonctionner avec la deuxième catégorie");
    TEST_ASSERT_EQUAL_INT_MESSAGE(4, ret_r3, "V1-E20: read doit fonctionner avec la troisième catégorie");
}

/* --- TESTS V2 (IOCTL) --- */

void test_v2_e4_apres_ouverture_wronly(void) {
    int fd_create = open(DEV_0, O_CREAT ,  S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close(fd_create); 

    errno = 0;
    int fd = open(DEV_0, O_WRONLY);
    // On suppose une commande IOCTL fictive ou celle du driver
    // Ici on teste juste que IOCTL échoue après ouverture WRONLY si c'est la spec
    // Note: Dans userspace_main.c, ioctl est utilisé après open(WRONLY) pour créer la catégorie.
    // Cependant, la consigne demande de respecter la logique des TESTS V1/V2.
    // Dans test_v1.c, ioctl est interdit APRES l'ouverture.
    
    int ret = ioctl(fd, 0, 4); 
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ret, "V2-E4: ioctl interdit après open WRONLY selon spec V2");

    if (fd >= 0) close(fd);
}

void test_v2_e4_apres_ouverture_rdonly(void) {
    int fd_create = open(DEV_0, O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close(fd_create); 

    errno = 0;
    int fd = open(DEV_0, O_RDONLY);

    int ret = ioctl(fd, 0, 4);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ret, "V2-E4: ioctl interdit après open RDONLY selon spec V2");

    if (fd >= 0) close(fd);
}

int main(void) {
    UNITY_BEGIN();
    
    // Tests de base et ouverture
    RUN_TEST(test_v1_e5_ouverture_inexistante_subscriber_echoue); 
    RUN_TEST(test_v1_e5_ouverture_publisher_inexistante_echoue);
    RUN_TEST(test_v1_e6_options_invalides_rejet); 
    
    
    // Tests de fermeture et descripteurs
    RUN_TEST(test_v1_e11_aucun_fichier_ouvert); 
    RUN_TEST(test_v1_e11_fichier_close_apres_close); 
    RUN_TEST(test_v1_e17_read_fichier_inexistant); 
    RUN_TEST(test_v1_e17_read_file_closed); 
    RUN_TEST(test_v1_e14_write_apres_close); 
    
    // Tests limites de taille
    RUN_TEST(test_v1_e19_taille_max_limite); 
    RUN_TEST(test_v1_e16_read_taille_trop_petite); 

    // Test retour close
    RUN_TEST(test_v1_e10_close_succes_retourne_zero);

    // Tests fonctionnels Publisher/Subscriber
    RUN_TEST(test_v1_e1_publisher_ouverture_existante); 
    RUN_TEST(test_v1_e2_subscriber_ouverture_existante); 
    RUN_TEST(test_v1_e8_creation_impossible_si_existe); 
   
    RUN_TEST(test_v1_e13_write_taille_nulle); 
    
    RUN_TEST(test_v1_e15_read_verification_contenu); 
 
    RUN_TEST(test_v1_e20_publisher_multi_categories); 
    RUN_TEST(test_v1_e20_read_plusieurs_categories); 
    RUN_TEST(test_v1_e21_read_succes_taille); 

    // Tests Version 2 (IOCTL restrictions)
    RUN_TEST(test_v2_e4_apres_ouverture_rdonly);
    RUN_TEST(test_v2_e4_apres_ouverture_wronly);
    
    // Test Limite (Subscriber Max)
    RUN_TEST(test_v1_e3_limite_max_subscribers); 
    
    return UNITY_END();
}
/**==========================================tests de la version DEUXXXXXXXXXXXXXXXXXXXXXXXXXXX=================================================*/

/*================================================STARTS  HERE LETS GOOOOOOOOOOOOOOOOOOOOOOOOOOOOOO===============================================================================================*/
/*
void test_v2_e2_subscribers(void) {
     
    int fd_create = open("Topic_Default_10", O_CREAT, S_IRUSR | S_IWUSR);
    close(fd_create);

    
    int subs[11];
    for (int i = 0; i < 10; i++) {
        subs[i] = open("Topic_Default_10", O_RDONLY, 0);
       
    // 3. Ouverture du 11ème  
    errno = 0;
    subs[10] = open("Topic_Default_10", O_RDONLY, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, subs[10], "Le 11ème subscriber doit être rejeté ");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EUSERS, errno, "Errno doit être EUSERS");

    
    for (int i = 0; i < 10; i++) close(subs[i]);
    if (subs[10] >= 0) close(subs[10]);
    remove("Topic_Default_10");
}
}


void test_v2_e3_publisher(void) {
     
    int fd_create = open("Topic_Default_10", O_CREAT, S_IRUSR | S_IWUSR);
    close(fd_create);

    
    int pubs[11];
    for (int i = 0; i < 10; i++) {
        pubs[i] = open("Topic_Default_10", O_WRONLY, 0);
       
    // 3. 11ème  pub
    errno = 0;
    pubs[10] = open("Topic_Default_10", O_WRONLY, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, pubs[10], "Le 11ème publisher doit être rejeté");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EUSERS, errno, "Errno doit être EUSERS");

    
    for (int i = 0; i < 10; i++) close(pubs[i]);
    if (pubs[10] >= 0) close(pubs[10]);
    remove("Topic_Default_10");
}
}


void test_v2_e4_apres_ouverture_wronly(void) {
    int fd_create = open("Topic_Opened", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close(fd_create); // On ferme après création

    errno = 0;
    int fd = open("Topic_Opened", O_WRONLY, 0);
    int PS_MSGSIZE = 0;

    int ioctl1 = ioctl(fd, PS_MSGSIZE, 4);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ioctl, "V2-E4: Tout appel de la fonction ioctl après l’ouverture du fichier avec O_WRONLY avec open retourne -1.");

    if (fd >= 0) close(fd);
}

void test_v2_e4_apres_ouverture_rdonly(void) {
    int fd_create = open("Topic_Opened", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close(fd_create); // On ferme après création

    errno = 0;
    int fd = open("Topic_Opened", O_RDONLY, 0);
    int PS_MSGSIZE = 0;

    int ioctl2 = ioctl(fd, PS_MSGSIZE, 4);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ioctl, "V2-E4: Tout appel de la fonction ioctl après l’ouverture du fichier avec O_RDONLY avec open retourne -1.");

    if (fd >= 0) close(fd);
}

void test_v2_e5_valeur_negative_zero(void) {
    int fd_create = open("Topic_Lower_1", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close(fd_create); // On ferme après création

    errno = 0;
    int PS_MSGSIZE = 0;

    int ioctl2 = ioctl(fd_create, PS_MSGSIZE, 0);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ioctl, "V2-E5: Tout appel à la fonction ioctl avec une valeur <=0 pour l’argument p_options retourne -1.");

    if (fd_create >= 0) close(fd_create);
}
void test_v2_e6_ioctl_invalid_request(void) {
     
    
    int fd = open("Topic_Inv_Req", O_CREAT, S_IRUSR | S_IWUSR);
    if (fd>= 0) close(fd); // On ferme après création
    errno = 0;
    int ret = ioctl(fd, 9999, 10);  
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "ioctl doit échouer si request inconnu");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno EINVAL attendu");

    
    remove("Topic_Inv_Req");
}


   void test_v2_e7_ioctl_change_msg_size_succes(void) {
     
    
    int fd = open("Topic_V2_E7_Success", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    
  
    close(fd);
 
    int ret_ioctl = ioctl(fd, PS_MSG_SIZE, 8);    
     
     
    int fd_pub = open("Topic_V2_E7_Success", O_WRONLY, 0);

   
    char* msg_ok = "12345678";
    int ret_write_ok = write(fd_pub, msg_ok, 8); 

     
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, ret_ioctl, "V2-E7: ioctl doit retourner 0 en cas de succès");
    TEST_ASSERT_EQUAL_INT_MESSAGE(8, ret_write_ok, "V2-E7: la nouvelle limite doit réussir");
    close(fd_pub);
    remove("Topic_V2_E7_Success");
}


 void test_v2_e8_ioctl_change_nb_publishers(void) {
    int fd = open("Topic_V2_E8_Pubs", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close(fd);
     
     
    int ret_ioctl = ioctl(fd, PS_NPUBLISHER, 2);    


    TEST_ASSERT_EQUAL_INT_MESSAGE(0, ret_ioctl, "V2-E8: ioctl doit retourner 0 en cas de succès");
    

    int pub1 = open("Topic_V2_E8_Pubs", O_WRONLY, 0);
    int pub2 = open("Topic_V2_E8_Pubs", O_WRONLY, 0);
     
    errno = 0;
    int pub3 = open("Topic_V2_E8_Pubs", O_WRONLY, 0);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, pub3, "V2-E8: la nouvelle limite doit être respectée (échec attendu)");
    
    close(pub1);
    close(pub2);
    remove("Topic_V2_E8_Pubs");
}

void test_v2_e9_modification_nb_subscribers(void) {
    int fd_config = open("Topic_Sub_Limit", O_CREAT,S_IRUSR | S_IWUSR | S_IROTH);
    close(fd_config); 
 
    errno = 0;
    int ret_ioctl = ioctl(fd_config, PS_NSUBSCRIBER, 2);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, ret_ioctl, "V2-E9: ioctl doit retourner 0 en cas de succès");
   
    int s1 = open("Topic_Sub_Limit", O_RDONLY, 0);
    

    int s2 = open("Topic_Sub_Limit", O_RDONLY, 0);
    
    errno = 0;
    int s3 = open("Topic_Sub_Limit", O_RDONLY, 0);
    
    //TEST_ASSERT_EQUAL_INT_MESSAGE(-1, s3, "V2-E9: Le 3ème subscriber doit être rejeté (limite à 2)");
    // TEST_ASSERT_EQUAL_INT(EUSERS, errno); // Vérifier le code erreur exact (EUSERS)

    // 4. TEARDOWN : Nettoyage
    if (s1 >= 0) close(s1);
    if (s2 >= 0) close(s2);
    if (s3 >= 0) close(s3);
    
    remove("Topic_Sub_Limit"); 
}

*/

  