struct category
{
    char* name;
    int nbReadMessage;
    int last_message_size;
} typedef category;


struct message
{
    char* content;
    category* cat;
    int length;
} typedef message;


struct canal
{
    // array of categories
    category* cat;
    int nb_categories;
    char * directory_path;
} typedef canal;

canal* my_canal;