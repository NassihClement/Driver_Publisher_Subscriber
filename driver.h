struct category
{
    char* name;
    int cpt;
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
    category* cat;
    char * directory_path;
} typedef canal;