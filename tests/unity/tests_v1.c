#include "unity.h"
#include "driver.h"
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#define _GNU_SOURCE




canal* my_canal;

void setUp(void) {
    my_canal = malloc(sizeof(canal));
    if (my_canal != NULL) {
        my_canal->nb_categories = 0;
       
        my_canal->cat = malloc(30 * sizeof(category));
        if (my_canal->cat != NULL) {
            // Initialiser les catégories à zéro
            memset(my_canal->cat, 0, 30 * sizeof(category));
        }
    }
    errno = 0;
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
    
    int fd_create = open_biblio("Topic_Existing", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close_biblio(fd_create);  

    errno = 0;
    int fd = open_biblio("Topic_Existing", O_WRONLY, 0);

    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E1: Le publisher doit réussir à ouvrir une catégorie existante avec O_WRONLY");

    if (fd >= 0) close_biblio(fd);
    remove("Topic_Existing");

}
void test_v1_e2_subscriber_ouverture_existante(void) {
    
    int fd_create = open_biblio("Topic_Existing", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close_biblio(fd_create); 

    errno = 0;
    int fd = open_biblio("Topic_Existing", O_RDONLY, 0);

    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E1: Le subscriber doit réussir à ouvrir une catégorie existante avec O_RDONLY");

    if (fd >= 0) close_biblio(fd);
    remove("Topic_Existing");
}

void test_v1_e3_limite_max_subscribers(void) {
    // 1. Préparation : Un publisher crée la catégorie
    int fd_pub = open_biblio("Topic_Limit", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if(fd_pub >= 0) close_biblio(fd_pub);

    // 2. On sature le canal avec 4 subscribers 
    int s1 = open_biblio("Topic_Limit", O_RDONLY, 0);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, s1, "Sub 1 devrait réussir");

    int s2 = open_biblio("Topic_Limit", O_RDONLY, 0);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, s2, "Sub 2 devrait réussir");

    int s3 = open_biblio("Topic_Limit", O_RDONLY, 0);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, s3, "Sub 3 devrait réussir");

    int s4 = open_biblio("Topic_Limit", O_RDONLY, 0);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, s4, "Sub 4 devrait réussir (limite atteinte)");

    // 3. Test de l'exigence : Le 5ème doit échouer
    errno = 0;
    int s5 = open_biblio("Topic_Limit", O_RDONLY, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, s5, "V1-E3: Le 5ème subscriber doit être rejeté (-1)");
     
    if(s1 >= 0) close_biblio(s1);
    if(s2 >= 0) close_biblio(s2);
    if(s3 >= 0) close_biblio(s3);
    if(s4 >= 0) close_biblio(s4);
    if(s5 >= 0) close_biblio(s5); 


    remove("Topic_Limit");
}
 




void test_v1_e4_lecture_seulement(void)  {
errno=0;
int fd_create = open_biblio("Topic_interdit", O_CREAT, S_IRUSR | S_IROTH);
close_biblio(fd_create);

TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_create, "V1-E4: open impossible avec seulement des droits en lecture");
TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno ");

}

void test_v1_e4_ecriture_seulement(void)  {
errno=0;
int fd_create = open_biblio("Topic_interdit", O_CREAT, S_IWUSR | S_IWOTH);  
close_biblio(fd_create);

TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_create, "V1-E4: open impossible avec seulement des droits en écriture");
TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno ");

}

void test_v1_e4_aucun_droit(void)  {
errno=0;
int fd_create = open_biblio("Topic_interdit", O_CREAT, 0000);
close_biblio(fd_create);

TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_create, "V1-E4: open impossible avec aucun droit");
TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno ");

}

void test_v1_e5_ouverture_inexistante_subscriber_echoue(void) {
     
    
    errno = 0;
    int fd_sub = open_biblio("Fichier inexistant", O_RDONLY, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_sub, "O_RDONLY sur fichier inexistant doit retourner -1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(ENOENT, errno, "Errno doit être ENOENT "); 

    remove("Fichier_inexistant");
    
}
void test_v1_e5_ouverture_publisher_inexistante_echoue(void) {
     
    
    errno = 0;
    int fd_sub = open_biblio("Fihier inexistant", O_WRONLY, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd_sub, "O_RDONLY sur fichier inexistant doit retourner -1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(ENOENT, errno, "Errno doit être ENOENT  ");  
    remove("Fichier_inexistant");
    
}


void test_v1_e6_options_invalides_rejet(void) {
    

    int fd_temp = open_biblio("Test_Opt_Inv", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd_temp);
 
    errno = 0;
    int fd = open_biblio("Test_Opt_Inv", O_RDWR, 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd, "open doit rejeter O_RDWR");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL"); // Ajout errno

    if(fd >= 0) close_biblio(fd);
    remove("Test_Opt_Inv");
}

void test_v1_e7_publisher_creation_et_retour_descripteur(void) {
    
    errno = 0;
    int fd = open_biblio("Sujet_Descriptor", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);

     
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(0, fd, "V1-E7: open doit retourner un descripteur positif");
    
    
    if (fd >= 0) {
        int ret_write = write_biblio(fd, "Test", 4);
        TEST_ASSERT_EQUAL_INT_MESSAGE(4, ret_write, "V1-E7: Le descripteur retourné doit permettre d'écrire");
        
        
        close_biblio(fd);
    }
    
    
    remove("Sujet_Descriptor");
}



void test_v1_e8_creation_impossible_si_existe(void) {
    

    int fd_trap = open_biblio("Deja_La", O_CREAT , S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd_trap); 

    errno = 0;
    int fd = open_biblio("Deja_La", O_CREAT , S_IRUSR | S_IWUSR | S_IROTH);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, fd, "O_CREAT doit échouer si le fichier existe déjà");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EEXIST, errno, "Errno doit être EEXIST");  
    
    if (fd >= 0) close_biblio(fd); 
    remove("Deja_La");
}

 
void test_v1_e9_ioctl_toujours_echec_fd_invalide(void) {
    
    int ret = ioctl(0, 0, 0); 
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E9: ioctl doit retourner -1 ");
}


void test_v1_e9_ioctl_toujours_echec_descripteur_valide(void){
     
    int fd = open_biblio("Test_Ioctl", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
     
    if (fd < 0) TEST_FAIL_MESSAGE("Setup: Impossible de créer le fichier");

    
    int ret = ioctl(fd, 0, 0);
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E9: ioctl doit retourner -1 même sur un fichier ouvert");

    
    close_biblio(fd); 
}


void test_v1_e10_close_succes_retourne_zero(void) {
    
    int fd = open_biblio("Fichier_Pour_Close", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    int ret = close_biblio(fd);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, ret, "close doit retourner 0 quand tout se passe bien");
  
}


void test_v1_e11_aucun_fichier_ouvert(void) {
    errno = 0;
    int ret = close_biblio(100);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "close doit retourner -1 pour un fd invalide");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL");
}



void test_v1_e11_fichier_close_apres_close(void){

  int fd =open_biblio("test-close",O_CREAT,S_IRUSR | S_IWUSR | S_IROTH);
  int ret = close_biblio(fd);
  errno = 0;
  ret= close_biblio(fd);
  
  TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "close doit retourner -1 apres close");
  TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL"); 


}


void test_v1_e12_write_succes_retourne_taille(void) {
    
    int fd = open_biblio("Topic_Write_OK", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd < 0) TEST_FAIL_MESSAGE("Setup: Impossible d'ouvrir le fichier");

    
    char* message = "Bonjour";
    int taille_reelle = 7;  
    
    errno = 0;
    int ret = write_biblio(fd, message, taille_reelle);

     
    TEST_ASSERT_EQUAL_INT_MESSAGE(taille_reelle, ret, "V1-E12: write doit retourner la taille exacte du message");
    
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, errno, "Errno ne doit pas signaler d'erreur en cas de succès");

    
    close_biblio(fd);
    remove("Topic_Write_OK");
}



void test_v1_e12_write_echec_si_taille_incorrecte(void) {
    
    int fd = open_biblio("Topic_Write_BadSize", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd < 0) TEST_FAIL_MESSAGE("Setup: Impossible d'ouvrir le fichier");

    int fpub=open_biblio("Topic_Write_BadSize", O_WRONLY, S_IRUSR | S_IWUSR | S_IROTH);
    char* message = "ABC";  
    int mauvaise_taille = 10;  
    errno = 0;
    int ret = write_biblio(fpub, message, mauvaise_taille);

     
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E12: write doit échouer si p_size != strlen(msg)");
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(EMSGSIZE, errno, "Errno doit être EMSGSIZE (Message too long/Mismatch)");

    
    close_biblio(fd);
    remove("Topic_Write_BadSize");
}

void test_v1_e13_write_taille_nulle(void) {
    
    int fd = open_biblio("Test_Write_Zero", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    
    
    if (fd < 0) TEST_FAIL_MESSAGE("Setup: Impossible de créer le fichier via open_biblio");

    
    char buffer_vide[1] = ""; 
    
    errno = 0;  
    int ret = write_biblio(fd, buffer_vide, 0);

    
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E13: write doit retourner -1 si p_size < 1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL");

    
    if (fd >= 0) close_biblio(fd);
    remove("Test_Write_Zero");  
}

  
void test_v1_e14_write_apres_close(void) {
    

    int fd = open_biblio("Fichier_Ferme", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(0, fd);

    close_biblio(fd);  
    char* message = "MMMM";
    errno = 0;
    int ret = write_biblio(fd, message,4);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "write doit échouer sur un fichier fermé");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EBADF, errno, "Errno doit être EBADF");  

    
}

void test_v1_e15_read_verification_contenu(void) { 
    int fd_create = open_biblio("Topic_Content", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd_create);
    char* message_original = "SecretData123";
    int taille = 13; 
    int fd_pub= open_biblio("Topic_Content", O_WRONLY, S_IRUSR | S_IWUSR | S_IROTH);
    write_biblio(fd_pub, message_original, taille);
    close_biblio(fd_pub);
    
    int fd_sub = open_biblio("Topic_Content", O_RDONLY, S_IRUSR | S_IWUSR | S_IROTH);
    char buffer_lecture[13];
     
    errno = 0;
    int ret = read_biblio(fd_sub, buffer_lecture, taille);
    close_biblio(fd_sub);
    
    TEST_ASSERT_EQUAL_STRING_MESSAGE(message_original, buffer_lecture, "Le contenu lu doit être strictement identique au message écrit");
    
    remove("Topic_Content");
}



void test_v1_e16_read_taille_trop_petite(void) {
   

    int fd_create = open_biblio("Test_Size_Read", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd_create);
    


    int fd_pub = open_biblio("Test_Size_Read", O_WRONLY, 0);
    char* message = "1234";

    int ret= write(fd_pub, message, 4);
    close_biblio(fd_pub);
     

    char buffer[0];
    int fd_sub = open_biblio("Test_Size_Read", O_RDONLY, 0);
    errno = 0;
    int ret_neg = read_biblio(fd_sub, buffer, 0);
    close_biblio(fd_sub);

    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_neg, "read doit retourner -1 si taille inférieure à 1");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EINVAL");  

   
  
}


void test_v1_e17_read_fichier_inexistant(void){
 char buffer[10];
 int fd = open_biblio("inexistant",O_RDONLY, 0);
  errno = 0;
 int ret = read_biblio(fd, buffer, 10);
 

 

 TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "read doit retourner -1 si le descripteur est invalide");
 TEST_ASSERT_EQUAL_INT_MESSAGE(EINVAL, errno, "Errno doit être EBADF"); 

}




void test_v1_e17_read_file_closed(void) {
    char* buffer;
    int fd =open_biblio("testrr",O_CREAT,S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd);
    fd =open_biblio("testrr",O_WRONLY,S_IRUSR | S_IWUSR | S_IROTH);
     write_biblio(fd, "salut", 5);
    close_biblio(fd);


    errno = 0;
    int ret = read_biblio(fd, buffer, 5);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "read doit retourner -1 si le fichier n'est pas ouvert ");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EBADF, errno, "Errno doit être EBADF");  
    remove("testrr");
}

void test_v1_e18_read_echec_taille_incorrecte(void) {
     
    int fd_create = open_biblio("Topic_Read_Size", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create< 0) TEST_FAIL_MESSAGE("Setup: Impossible de créer le publisher");

    int fd_pub=open_biblio("Topic_Read_Size", O_WRONLY, 0);
    write_biblio(fd_pub, "Test", 4);
    
    int fd_sub = open_biblio("Topic_Read_Size", O_RDONLY, 0);
    
    
    char buffer[10];
    errno = 0;
    int ret = read_biblio(fd_sub, buffer, 10);  

    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret, "V1-E18: read doit échouer si p_size != taille message");
     
    TEST_ASSERT_NOT_EQUAL_INT_MESSAGE(0, errno, "Errno doit signaler une erreur");

    close_biblio(fd_pub);
    close_biblio(fd_sub);
    remove("Topic_Read_Size");
}


void test_v1_e19_taille_max_limite_write(void) {
    
    int fd_create = open("Test_Taille_write", O_CREAT , S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd_create);


    int fd_pub=open_biblio("Test_Taille_write", O_WRONLY ,0);
    errno = 0;
    char buffer[10];  
    int ret_write = write_biblio(fd_pub, buffer, 1024);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_write, "write doit refuser 1024 octets");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EMSGSIZE, errno, "Errno doit être EMSGSIZE");  
    if (fd_pub >= 0) close_biblio(fd_pub);
    remove("Test_Taille_write");
}

 

void test_v1_e19_read_taille_max_limite_read(void) {
    
    int fd_create = open_biblio("Test_Read_Max", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd_create);

    
    int fd_sub = open_biblio("Test_Read_Max", O_RDONLY, 0);
    

    char buffer[10]; 

    
    errno = 0;
    int ret_read = read_biblio(fd_sub, buffer, 1024);

   
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, ret_read, "read doit refuser p_size >= 1024");
    TEST_ASSERT_EQUAL_INT_MESSAGE(EMSGSIZE, errno, "Errno doit être EMSGSIZE pour read");

    
    if (fd_sub >= 0) close_biblio(fd_sub);
    remove("Test_Read_Max");
}









 void test_v1_e20_publisher_multi_categories(void) {
     
    int fd1 = open_biblio("Cat_A", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    int fd2 = open_biblio("Cat_B", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    int fd3 = open_biblio("Cat_C", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    close_biblio(fd1);
    close_biblio(fd2);
    close_biblio(fd3);
    
    if (fd1 < 0 || fd2 < 0 || fd3 < 0) {
        TEST_FAIL_MESSAGE("Setup: Impossible de créer les 3 catégories");
    }


    fd1 = open_biblio("Cat_A", O_WRONLY, S_IRUSR | S_IWUSR | S_IROTH);
    fd2 = open_biblio("Cat_B", O_WRONLY, S_IRUSR | S_IWUSR | S_IROTH);
    fd3 = open_biblio("Cat_C", O_WRONLY, S_IRUSR | S_IWUSR | S_IROTH);
 
    char* msg1 = "AZUL";    
    char* msg2 = "HELLO";   
    char* msg3 = "SALUT"; 

    errno = 0;
    int ret1 = write_biblio(fd1, msg1, 4);
    int ret2 = write_biblio(fd2, msg2, 5);
    int ret3 = write_biblio(fd3, msg3, 5);

     
    TEST_ASSERT_EQUAL_INT_MESSAGE(4, ret1, "ECHOUE");
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, ret2, "ECHOUE");
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, ret3, "ECHOUE");

     
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, errno, "Errno ne doit pas signaler d'erreur");

     
    close_biblio(fd1);
    close_biblio(fd2);
    close_biblio(fd3);
    remove("Cat_A");
    remove("Cat_B");
    remove("Cat_C");
}


void test_v1_e20_read_plusieurs_categories(void) {
    
    int fd1 = open_biblio("Topic_1", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd1 < 0) TEST_FAIL_MESSAGE("Setup: Impossible d'ouvrir le fichier");
    close_biblio(fd1);

    int fd2 = open_biblio("Topic_2", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd2 < 0) TEST_FAIL_MESSAGE("Setup: Impossible d'ouvrir le fichier");
    close_biblio(fd2);

    int fd3 = open_biblio("Topic_3", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd3 < 0) TEST_FAIL_MESSAGE("Setup: Impossible d'ouvrir le fichier");
    close_biblio(fd3);
     
    char* message_w1 = "Bonjour";
    char* message_w2 = "Hello";
    char* message_w3 = "Azul";
    char message_r1[7];
    char message_r2[5];
    char message_r3[4];
    int taille_1 = 7;
    int taille_2 = 5;
    int taille_3 = 4;
    
    errno = 0;

    int fd_w1 = open_biblio("Topic_1", O_WRONLY, 0);
    int ret_w1 = write_biblio(fd_w1, message_w1, taille_1);
    close_biblio(fd_w1);
    int fd_w2 = open_biblio("Topic_2", O_WRONLY, 0);
    int ret_w2 = write_biblio(fd_w2, message_w2, taille_2);
    close_biblio(fd_w2);
    int fd_w3 = open_biblio("Topic_3", O_WRONLY, 0);
    int ret_w3 = write_biblio(fd_w3, message_w3, taille_3);
    close_biblio(fd_w3);
    
    int fd_r1 = open_biblio("Topic_1", O_RDONLY, 0);
    int ret_r1 = read_biblio(fd_r1, message_r1, taille_1);
    close_biblio(fd_r1);
    int fd_r2 = open_biblio("Topic_2", O_RDONLY, 0);
    int ret_r2 = read_biblio(fd_r2, message_r2, taille_2);
    close_biblio(fd_r2);
    int fd_r3 = open_biblio("Topic_3", O_RDONLY, 0);
    int ret_r3 = read_biblio(fd_r3, message_r3, taille_3);
    close_biblio(fd_r3);

    TEST_ASSERT_EQUAL_INT_MESSAGE(7, ret_r1, "V1-E20: read doit fonctionner avec la première catégorie");
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, ret_r2, "V1-E20: read doit fonctionner avec la deuxième catégorie");
    TEST_ASSERT_EQUAL_INT_MESSAGE(4, ret_r3, "V1-E20: read doit fonctionner avec la troisième catégorie");

    remove("Topic_1");
    remove("Topic_2");
    remove("Topic_3");
}

void test_v1_e21_read_succes_taille(void) {
     
    int fd_create = open_biblio("Topic_Read_OK", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create< 0) TEST_FAIL_MESSAGE("Setup: Impossible de créer le publisher");
    close_biblio(fd_create);
    char* message_envoye = "DataV1";
    int taille = 6;  

    int fd_pub = open_biblio("Topic_Read_OK", O_WRONLY, 0);
     write_biblio(fd_pub, message_envoye, taille);
    close_biblio(fd_pub);
    int fd_sub = open_biblio("Topic_Read_OK", O_RDONLY, 0);
    if (fd_sub < 0) TEST_FAIL_MESSAGE("Setup: Impossible de créer le subscriber");
    
     
    char buffer_reception[6]; 

    errno = 0;
    int ret = read_biblio(fd_sub, buffer_reception, taille);
    close_biblio(fd_sub);
 
    TEST_ASSERT_EQUAL_INT_MESSAGE(taille, ret, "V1-E21: read doit retourner la taille du message lu");
    
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, errno, "Errno doit être 0 en cas de succès");

    remove("Topic_Read_OK");
}


/*
void test_v2_e4_apres_ouverture_wronly(void) {
    int fd_create = open_biblio("Topic_Opened", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close_biblio(fd_create); // On ferme après création

    errno = 0;
    int fd = open_biblio("Topic_Opened", O_WRONLY, 0);
    int PS_MSGSIZE = 0;

    int ioctl = ioctl(fd, PS_MSGSIZE, 4);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ioctl, "V2-E4: Tout appel de la fonction ioctl après l’ouverture du fichier avec O_WRONLY avec open retourne -1.");

    if (fd >= 0) close_biblio(fd);
}

void test_v2_e4_apres_ouverture_rdonly(void) {
    int fd_create = open_biblio("Topic_Opened", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close_biblio(fd_create); // On ferme après création

    errno = 0;
    int fd = open_biblio("Topic_Opened", O_RDONLY, 0);
    int PS_MSGSIZE = 0;

    int ioctl = ioctl(fd, PS_MSGSIZE, 4);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ioctl, "V2-E4: Tout appel de la fonction ioctl après l’ouverture du fichier avec O_RDONLY avec open retourne -1.");

    if (fd >= 0) close_biblio(fd);
}

void test_v2_e5_valeur_negative_zero(void) {
    int fd_create = open_biblio("Topic_Lower_1", O_CREAT, S_IRUSR | S_IWUSR | S_IROTH);
    if (fd_create >= 0) close_biblio(fd_create); // On ferme après création

    errno = 0;
    int PS_MSGSIZE = 0;

    int ioctl = ioctl(fd, PS_MSGSIZE, 0);
    TEST_ASSERT_GREATER_OR_EQUAL_INT_MESSAGE(-1, ioctl, "V2-E5: Tout appel à la fonction ioctl avec une valeur <=0 pour l’argument p_options retourne -1.");

    if (fd >= 0) close_biblio(fd);
}
*/

 int main(void) {
    UNITY_BEGIN();
   
    RUN_TEST(test_v1_e1_publisher_ouverture_existante);/*fonctionne*/
    RUN_TEST(test_v1_e2_subscriber_ouverture_existante);/*fonctionne*/
    RUN_TEST(test_v1_e3_limite_max_subscribers);/*fonctionne*/

     RUN_TEST(test_v1_e4_aucun_droit);/*fonctionne*/
    RUN_TEST(test_v1_e4_ecriture_seulement);/*fonctionne*/
    RUN_TEST(test_v1_e4_lecture_seulement);/*fonctionne*/
    
    RUN_TEST(test_v1_e5_ouverture_inexistante_subscriber_echoue);/*fonctionne*/
    RUN_TEST(test_v1_e5_ouverture_publisher_inexistante_echoue);/*fonctionne*/
    RUN_TEST(test_v1_e6_options_invalides_rejet);/*fonctionne*/
    RUN_TEST(test_v1_e7_publisher_creation_et_retour_descripteur);
    RUN_TEST(test_v1_e8_creation_impossible_si_existe);/*fonctionne*/
    RUN_TEST(test_v1_e9_ioctl_toujours_echec_descripteur_valide);/*fonctionne*/
    RUN_TEST(test_v1_e9_ioctl_toujours_echec_fd_invalide);/*fonctionne*/
    RUN_TEST(test_v1_e10_close_succes_retourne_zero);/*fonctionne*/
    
    RUN_TEST(test_v1_e11_aucun_fichier_ouvert);/*fonctionne*/
    RUN_TEST(test_v1_e11_fichier_close_apres_close);/*fonctionne*/

    RUN_TEST(test_v1_e12_write_echec_si_taille_incorrecte);/*fonctionne*/
    RUN_TEST(test_v1_e12_write_succes_retourne_taille);/*fonctionne*/


    RUN_TEST(test_v1_e13_write_taille_nulle);/*fonctionne*/
    RUN_TEST(test_v1_e14_write_apres_close);/*fonctionne*/
    RUN_TEST(test_v1_e15_read_verification_contenu);/*fonctionne*/
    RUN_TEST(test_v1_e16_read_taille_trop_petite);/*fonctionne*/
    
    RUN_TEST(test_v1_e17_read_fichier_inexistant);/*fonctionne*/
    RUN_TEST(test_v1_e17_read_file_closed);/*fonctionne*/
   
    RUN_TEST(test_v1_e18_read_echec_taille_incorrecte);/*fonctionne*/
    RUN_TEST(test_v1_e19_taille_max_limite_write);/*fonctionne*/
    RUN_TEST(test_v1_e19_read_taille_max_limite_read);/*fonctionne*/
    RUN_TEST(test_v1_e20_publisher_multi_categories);/*fonctionne*/
    RUN_TEST(test_v1_e20_read_plusieurs_categories);/*fonctionne*/     
    RUN_TEST(test_v1_e21_read_succes_taille);/*fonctionne*/
     
    

    return UNITY_END();
}
