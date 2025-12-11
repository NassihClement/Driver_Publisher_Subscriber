#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <driver.h>

 // global definition of the canal we will use for the 1st version
canal* my_canal;
int main()
{
    // attributes of the canal
    my_canal->directory_path = "./canal_files/";
    my_canal->nb_categories = 5;
    my_canal->cat = malloc(my_canal->nb_categories * sizeof(category));


}