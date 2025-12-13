#include "unity.h"
#include "driver.h"
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
canal* my_canal;

// --- SETUP : S'exécute AVANT chaque test ---
void setUp(void) {
    my_canal = malloc(sizeof(canal));
    if (my_canal != NULL) {
        my_canal->nb_categories = 0;
        my_canal->cat = NULL;
    }
}

// --- TEARDOWN : S'exécute APRES chaque test ---
void tearDown(void) {
    if (my_canal != NULL) {
        if (my_canal->cat != NULL) {
            free(my_canal->cat);
        }
        free(my_canal);
        my_canal = NULL;
    }
}

// --- TESTS ---//

void test_v1_e1_publisher_ouverture_existante(void) {
    
    int fd_create = open_biblio("Topic_Existing", O_CREAT, 0666);
    if (fd_create >= 0) close_biblio(fd_create); // On ferme après création

   
    int fd = open_biblio("Topic_Existing", O_WRONLY, 0);

    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E1: Le publisher doit réussir à ouvrir une catégorie existante avec O_WRONLY");

    if (fd >= 0) close_biblio(fd);
}
void test_v1_e2_subscriber_ouverture_existante(void) {
    
    int fd_create = open_biblio("Topic_Existing", O_CREAT, 0666);
    if (fd_create >= 0) close_biblio(fd_create); // On ferme après création

   
    int fd = open_biblio("Topic_Existing", O_RDONLY, 0);

    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E1: Le doit réussir à ouvrir une catégorie existante avec O_WRONLY");

    if (fd >= 0) close_biblio(fd);
}


 

void test_v1_e5_ouverture_inexistante_subscriber_echoue(void) {
     
    // Cas 1 : Subscriber
    int fd_sub = open_biblio("Fichier inexistant", O_RDONLY, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_sub, "O_RDONLY sur fichier inexistant doit retourner -1");

    
}
void test_v1_e5_ouverture_publisher_inexistante_echoue(void) {
     
    // Cas 2 : publisher
    int fd_sub = open_biblio("Fihier inexistant", O_WRONLY, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_sub, "O_RDONLY sur fichier inexistant doit retourner -1");

    
}



void test_v1_e6_options_invalides_rejet(void) {
    

    int fd_temp = open_biblio("Test_Opt_Inv", O_CREAT, 0666);
    close(fd_temp);
 
    int fd = open_biblio("Test_Opt_Inv", O_RDWR, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd, "open doit rejeter O_RDWR");

    if(fd >= 0) close_biblio(fd);
   
}

void test_v1_e8_creation_impossible_si_existe(void) {
    

    int fd_trap = open_biblio("Deja_La", O_CREAT , 0666);
    close_biblio(fd_trap); 

    int fd = open_biblio("Deja_La", O_CREAT , 0666);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd, "O_CREAT doit échouer si le fichier existe déjà");
    
    if (fd >= 0) close_biblio(fd); 
    
}

 
void test_v1_e9_ioctl_toujours_echec_fd_invalide(void) {
    
    int ret = ioctl(0, 0, 0); 
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E9: ioctl doit retourner -1 (descripteur arbitraire)");
}


void test_v1_e9_ioctl_toujours_echec_descripteur_valide(void){
     
    int fd = open_biblio("Test_Ioctl", O_CREAT, 0666);
    
    // Vérification de sécurité
    if (fd < 0) TEST_FAIL_MESSAGE("Setup: Impossible de créer le fichier");

    
    int ret = ioctl(fd, 0, 0);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E9: ioctl doit retourner -1 même sur un fichier ouvert");

    
    close_biblio(fd); 
}



void test_v1_e11_aucun_fichier_ouvert(void) {
    int ret = close_biblio(-5);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "close doit retourner -1 pour un fd invalide");
}

void test_v1_e11_fichier_close_apres_close(void){

 int fd =open_biblio("test-close",O_CREAT,0666);
  close_biblio(fd);
  int ret= close_biblio(fd);
  TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "close doit retourner -1 apres close");


}


void test_v1_e17_read_fichier_inexistant(void){
 char buffer[50];
 int fd =open_biblio("test-read",O_CREAT,0666);
 close_biblio(fd);
 int ret=read_biblio(fd,buffer,10);
TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "read doit retourner -1 si le descripteur est invalide");

}




void test_v1_e17_read_file_closed(void) {
    char buffer[50];
    int ret = read_biblio(-1, buffer, 10);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "read doit retourner -1 si le fichier n'est pas ouvert ");
}

void test_v1_e19_taille_max_limite(void) {
    
    int fd = open("Test_Taille_Max", O_CREAT , 0666);
    char buffer[10];  
    
    int ret_write = write_biblio(fd, buffer, 1024);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_write, "write doit refuser 1024 octets");

    int ret_read = read_biblio(fd, buffer, 1024);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_read, "read doit refuser 1024 octets");

    if (fd >= 0) close(fd);
}

void test_v1_e14_write_apres_close(void) {
    

    int fd = open_biblio("Fichier_Ferme", O_CREAT, 0666);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(0, fd);

    close_biblio(fd); 

    char* message = "MMMM";
    int ret = write_biblio(fd, message, 14);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "write doit échouer sur un fichier fermé");

    
}

void test_v1_e16_read_taille_trop_petite(void) {
   

    int fd = open_biblio("Test_Size_Read", O_CREAT, 0666);
    char buffer[10];

    int ret_zero = read_biblio(fd, buffer, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_zero, "read doit retourner -1 si taille 0");

    int ret_neg = read_biblio(fd, buffer, -5);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_neg, "read doit retourner -1 si taille négative");

    if (fd >= 0) close(fd);
  
}
  




void test_v1_e10_close_succes_retourne_zero(void) {
    
    int fd = open_biblio("Fichier_Pour_Close", O_CREAT, 0666);
    int ret = close_biblio(fd);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, ret, "close doit retourner 0 quand tout se passe bien");
  
}
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_v1_e1_publisher_ouverture_existante);
    RUN_TEST(test_v1_e2_subscriber_ouverture_existante);
    RUN_TEST(test_v1_e5_ouverture_inexistante_subscriber_echoue);
    RUN_TEST(test_v1_e5_ouverture_publisher_inexistante_echoue);
    RUN_TEST(test_v1_e6_options_invalides_rejet);
    RUN_TEST(test_v1_e8_creation_impossible_si_existe);
    RUN_TEST(test_v1_e9_ioctl_toujours_echec_descripteur_valide);
    RUN_TEST(test_v1_e9_ioctl_toujours_echec_fd_invalide);
    RUN_TEST(test_v1_e11_aucun_fichier_ouvert);
    RUN_TEST(test_v1_e14_write_apres_close);
    RUN_TEST(test_v1_e17_read_fichier_inexistant);
    RUN_TEST(test_v1_e17_read_file_closed);
    RUN_TEST(test_v1_e19_taille_max_limite);
    RUN_TEST(test_v1_e14_write_apres_close);
    RUN_TEST(test_v1_e16_read_taille_trop_petite);
    RUN_TEST(test_v1_e10_close_succes_retourne_zero);
    return UNITY_END();
}
