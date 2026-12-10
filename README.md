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
