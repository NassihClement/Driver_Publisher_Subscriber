Scenario basé sur le main de Clément
Publisher creer les devices(=categorie)
A chaque opération réel sur un fichier device (open, read, write etc), notre API est appelé en fonction du cas.


   make 
      --> Creer le module piloto_module
      --> Creer l'exe publisher
      --> Creer l'exe subscriber

   load le pilote :
      sudo insmod piloto_module.ko

   lancer le publisher :
      sudo ./publisher 

   lancer les subscribers (terminal à part pour chacun) :
      sudo ./subscriber 0
      sudo ./subscriber 1
      sudo ./subscriber 2
      sudo ./subscriber 3

   unload le pilote :
      sudo rmmod piloto_module

   Verifier les logs : 
      sudo dmesg | tail -50