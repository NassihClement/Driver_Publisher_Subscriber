Projet Driver subscriber/publisher ADC :

Groupe : Ipad kids
- Dihia Amziani : Responsable test et validation
- Alexandre Coute : Responsable intégration
- Reda Lahdoudi : Responsable développement
- Clement Nassih : Responsable de la gestion des versions

Vous pourrez trouver les trois versions du pilote de tests dans les trois branches du repository git. La v1 se trouvant dans la branch main et les deux autres dans leur branche eponyme.

Pour chaque branche/version vous avez deux scripts :
- run_demo.sh : Lance une demo de la version en creant des publishers, des subsccribers et leur faisant s'échanger des messages
- run_tests.sh : permet d'executer les tests nécesaires à la vérification des exigences pour la version