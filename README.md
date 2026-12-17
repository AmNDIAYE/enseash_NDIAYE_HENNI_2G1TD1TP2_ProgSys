# enseash_NDIAYE_HENNI_2G1TD1TP2_ProgSys

TP de synthèse « Ensea in the Shell » (programmation système, 2A).

**Binôme :** NDIAYE et HENNI (2G1TD1TP2)

## Objectif

Écrire en C un micro-shell, enseash, qui exécute des commandes et affiche leur code de retour et leur temps d'exécution.

Un fichier source est créé pour chaque question (enseash_q1.c, enseash_q2.c, ...).

## Question 1 : message d'accueil et prompt

Fichier : enseash_q1.c

### Objectif

Au lancement, le shell affiche un message de bienvenue puis un prompt simple.

### Réalisation

- L'affichage utilise l'appel système write sur la sortie standard (STDOUT_FILENO). printf n'est pas utilisé : son tampon se mélange mal avec read et write.
- La fonction print_message regroupe l'affichage, pour éviter de répéter le code.
- La longueur du texte est calculée avec strnlen, qui borne la lecture à MAX_MESSAGE_LENGTH.
- Le retour de write est testé : en cas d'erreur (-1), perror affiche la cause et le programme s'arrête avec EXIT_FAILURE.
- Les textes et la taille maximale sont des constantes (#define).

### Compilation et exécution

    gcc -Wall -Wextra enseash_q1.c -o enseash
    ./enseash

### Résultat

    $ ./enseash
    Bienvenue dans le Shell ENSEA.
    Pour quitter, tapez 'exit'.
    enseash % 

La compilation ne produit aucun avertissement. À cette étape, le programme se termine juste après le prompt : la lecture des commandes est l'objet de la question 2.

## Question 2 : exécution d'une commande simple (REPL)

Fichier : enseash_q2.c

### Objectif

Le shell lit une commande sans argument, l'exécute, puis réaffiche le prompt et attend la suivante.

### Réalisation

- read_command lit la ligne tapée avec read sur l'entrée standard et remplace le retour à la ligne final par \0.
- execute_command crée un processus fils avec fork. Le fils remplace son programme par la commande avec execlp, qui la cherche dans le PATH. Le père attend la fin du fils avec wait.
- Le fork est nécessaire : sans lui, execlp remplacerait le shell lui-même, qui disparaîtrait après la première commande.
- run_shell contient la boucle : afficher le prompt, lire, exécuter. Une ligne vide réaffiche simplement le prompt.
- Les retours de read, fork et wait sont testés. Si execlp échoue (commande inconnue), le fils affiche l'erreur avec perror et se termine.

### Compilation et exécution

    gcc -Wall -Wextra enseash_q2.c -o enseash
    ./enseash

### Résultat

    $ ./enseash
    Bienvenue dans le Shell ENSEA.
    Pour quitter, tapez 'exit'.
    enseash % date
    Thu Dec 10 08:52:22 CET 2026
    enseash % fortune
    You have taken yourself too seriously.
    enseash % nosuchcommand
    nosuchcommand: No such file or directory
    enseash % 

La compilation ne produit aucun avertissement.

### Limites à cette étape

- Les arguments ne sont pas gérés (question 6).
- La commande exit et le message de sortie ne sont pas encore gérés (question 3). Ctrl+D quitte le shell sans message.
- Une ligne est limitée à MAX_COMMAND_LENGTH - 1 (127) caractères.

## Question 3 : sortie du shell

Fichier : enseash_q3.c

### Objectif

Quitter le shell avec la commande exit ou avec Ctrl+D, en affichant « Bye bye... ».

### Réalisation

- Ctrl+D correspond à une fin de fichier : read renvoie alors 0.
- La commande exit est reconnue avec strncmp. Elle est traitée par le shell lui-même, sans fork : un processus fils ne pourrait pas faire quitter son père.
- Dans les deux cas, la boucle de run_shell s'arrête et le message d'au revoir est affiché à un seul endroit du code.

### Compilation et exécution

    gcc -Wall -Wextra enseash_q3.c -o enseash
    ./enseash

### Résultat

    $ ./enseash
    Bienvenue dans le Shell ENSEA.
    Pour quitter, tapez 'exit'.
    enseash % exit
    Bye bye...
    $

Avec Ctrl+D à la place de exit, le même message « Bye bye... » est affiché.

## Question 4 : code de retour ou signal dans le prompt

Fichier : enseash_q4.c

### Objectif

Le prompt indique comment la commande précédente s'est terminée : [exit:N] pour un code de retour, [sign:N] pour un signal.

### Réalisation

- wait remplit une variable status, que execute_command renvoie.
- La macro WIFSIGNALED indique si le fils a été tué par un signal : WTERMSIG donne alors son numéro. Sinon, WEXITSTATUS donne le code de retour.
- update_prompt construit le texte du prompt avec snprintf, qui écrit dans un tableau de taille bornée sans rien afficher. L'affichage reste fait avec write.
- Avant la première commande, le prompt est « enseash % ». Une ligne vide conserve le dernier état affiché.

### Compilation et exécution

    gcc -Wall -Wextra enseash_q4.c -o enseash
    ./enseash

### Test du signal

Les arguments n'étant pas encore gérés, un petit script qui se tue lui-même avec le signal 9 est créé avant de lancer le shell :

    printf '#!/bin/sh\nkill -9 $$\n' > /tmp/killself
    chmod +x /tmp/killself

### Résultat

    $ ./enseash
    Bienvenue dans le Shell ENSEA.
    Pour quitter, tapez 'exit'.
    enseash % date
    Thu Dec 10 10:25:04 CET 2026
    enseash [exit:0] % false
    enseash [exit:1] % /tmp/killself
    enseash [sign:9] % exit
    Bye bye...

Une commande inconnue donne [exit:1], car le fils se termine avec EXIT_FAILURE quand execlp échoue.

## Question 5 : temps d'exécution dans le prompt

Fichier : enseash_q5.c

### Objectif

Le prompt indique aussi la durée d'exécution de la commande précédente, en millisecondes : [exit:0|10ms] ou [sign:9|5ms].

### Réalisation

- get_time lit l'horloge avec clock_gettime. L'horloge CLOCK_MONOTONIC est utilisée : elle ne varie pas si l'heure du système est modifiée.
- L'horloge est lue juste avant et juste après execute_command, c'est-à-dire avant le fork et après le wait. La mesure inclut donc le lancement de la commande.
- elapsed_ms convertit la différence en millisecondes : les secondes sont multipliées par 1000 et les nanosecondes divisées par 1 000 000. Ces valeurs sont des constantes (MS_PER_SECOND et NS_PER_MS).
- update_prompt reçoit la durée en plus du statut et la place dans le prompt avec snprintf.
- Le retour de clock_gettime est testé.

### Compilation et exécution

    gcc -Wall -Wextra enseash_q5.c -o enseash
    ./enseash

### Test de la durée

Les arguments n'étant pas encore gérés, un petit script qui attend 0,3 seconde est créé avant de lancer le shell, en plus du script killself de la question 4 :

    printf '#!/bin/sh\nsleep 0.3\n' > /tmp/slow
    chmod +x /tmp/slow

### Résultat

    $ ./enseash
    Bienvenue dans le Shell ENSEA.
    Pour quitter, tapez 'exit'.
    enseash % date
    Thu Dec 17 08:40:27 CET 2026
    enseash [exit:0|10ms] % /tmp/slow
    enseash [exit:0|303ms] % /tmp/killself
    enseash [sign:9|1ms] % false
    enseash [exit:1|6ms] % exit
    Bye bye...

La compilation ne produit aucun avertissement. La durée de /tmp/slow est un peu supérieure à 300 ms, car elle comprend le démarrage du processus.

## Question 6 : commandes avec arguments

Fichier : enseash_q6.c

### Objectif

Le shell exécute aussi les commandes qui prennent des arguments, comme hostname -i ou fortune -s.

### Réalisation

- parse_command découpe la ligne en mots, sur place : chaque espace est remplacé par \0 et un tableau arguments pointe vers le début de chaque mot. Le tableau se termine par NULL, comme l'exige execvp. Plusieurs espaces de suite sont acceptés.
- execute_command utilise execvp à la place d'execlp : elle prend le tableau de mots, le premier étant la commande et les suivants ses arguments. Elle cherche toujours la commande dans le PATH.
- Le nombre de mots est limité par la constante MAX_ARGUMENTS (15 mots, plus le NULL final).
- Une ligne vide ou faite uniquement d'espaces est ignorée, et la commande exit est reconnue même suivie d'espaces, car elle est testée sur le premier mot.
- Le prompt continue d'afficher le code de retour ou le signal, et le temps d'exécution.

### Compilation et exécution

    gcc -Wall -Wextra enseash_q6.c -o enseash
    ./enseash

### Résultat

    $ ./enseash
    Bienvenue dans le Shell ENSEA.
    Pour quitter, tapez 'exit'.
    enseash % hostname -i
    127.0.1.1
    enseash [exit:0|3ms] % fortune -s
    You will have long and healthy life.
    enseash [exit:0|22ms] % ls   -l  /tmp/enseash_q6
    -rwxr-xr-x 1 sidah sidah 16736 Dec 17 09:42 /tmp/enseash_q6
    enseash [exit:0|12ms] % nosuchcommand a b
    nosuchcommand: No such file or directory
    enseash [exit:1|38ms] % exit
    Bye bye...

La compilation ne produit aucun avertissement.

### Limites à cette étape

- Les redirections et les pipes ne sont pas gérés (questions 7 et 8).
- Une commande est limitée à 15 mots.
- Une ligne de plus de 127 caractères est coupée : la suite est lue comme une nouvelle commande.

## Question 7 : redirections vers l'entrée et la sortie standard

Fichier : enseash_q7.c

### Objectif

Le shell gère les redirections : < lit l'entrée standard depuis un fichier, et > écrit la sortie standard dans un fichier.

### Réalisation

- extract_redirections parcourt les mots de la commande. Quand elle trouve < ou >, elle garde le nom de fichier qui suit et retire ces deux mots de la liste : il ne reste que la commande et ses vrais arguments.
- Si le nom de fichier est absent (par exemple ls >), un message d'erreur de syntaxe est affiché et le shell revient au prompt, sans lancer de commande.
- redirect_to_file est appelée dans le processus fils, avant execvp. Elle ouvre le fichier avec open : en lecture seule pour <, et pour > en écriture avec O_CREAT (créer le fichier s'il n'existe pas) et O_TRUNC (vider son contenu s'il existe).
- dup2 fait ensuite remplacer l'entrée standard (STDIN_FILENO) ou la sortie standard (STDOUT_FILENO) par le fichier. Le descripteur de départ, devenu inutile, est fermé avec close.
- La commande lancée par execvp garde ces redirections : elle lit ou écrit dans le fichier sans le savoir.
- La redirection est faite dans le fils pour que le shell conserve son propre terminal.
- Les droits d'un fichier créé par > sont définis par la constante OUTPUT_FILE_MODE : lecture et écriture pour le propriétaire, lecture pour les autres.
- Si l'ouverture échoue (fichier inexistant, droits insuffisants), le fils affiche l'erreur avec perror et se termine : le prompt indique [exit:1].

### Compilation et exécution

    gcc -Wall -Wextra enseash_q7.c -o enseash
    ./enseash

### Résultat

    $ ./enseash
    Bienvenue dans le Shell ENSEA.
    Pour quitter, tapez 'exit'.
    enseash % ls > filelist.txt
    enseash [exit:0|5ms] % wc -l < filelist.txt
    4
    enseash [exit:0|11ms] % cat < filelist.txt > copy.txt
    enseash [exit:0|3ms] % wc -l < nofile
    nofile: No such file or directory
    enseash [exit:1|0ms] % ls >
    enseash: syntax error, a file name is expected after '<' or '>'
    enseash [exit:1|0ms] % exit
    Bye bye...

La compilation ne produit aucun avertissement. Le résultat 4 correspond au dossier de test, qui contenait trois fichiers plus filelist.txt.

### Limites à cette étape

- Les symboles < et > doivent être séparés des autres mots par des espaces : ls > fichier fonctionne, mais pas ls >fichier.
- Les pipes ne sont pas gérés (question 8).
