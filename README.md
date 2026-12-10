# enseash_NDIAYE_HENNI_2G1TD1TP2_ProgSys

TP de synthèse « Ensea in the Shell » (programmation système, 2A).

**Binôme :** NDIAYE et HENNI (2G1TD1TP2)

## Objectif

Écrire en C un micro-shell, 'enseash', qui exécute des commandes et affiche leur code de retour et leur temps d'exécution.

Un fichier source est créé pour chaque question ('enseash_q1.c', 'enseash_q2.c', ...).

## Question 1 : message d'accueil et prompt

Fichier : 'enseash_q1.c'

### Objectif

Au lancement, le shell affiche un message de bienvenue puis un prompt simple.

### Réalisation

- L'affichage utilise l'appel système 'write' sur la sortie standard ('STDOUT_FILENO'). 'printf' n'est pas utilisé : son tampon se mélange mal avec 'read' et 'write'.
- La fonction 'print_message' regroupe l'affichage, pour éviter de répéter le code.
- La longueur du texte est calculée avec 'strnlen', qui borne la lecture à 'MAX_MESSAGE_LENGTH'.
- Le retour de 'write' est testé : en cas d'erreur ('-1'), 'perror' affiche la cause et le programme s'arrête avec 'EXIT_FAILURE'.
- Les textes et la taille maximale sont des constantes ('#define').

### Compilation et exécution

```sh
gcc -Wall -Wextra enseash_q1.c -o enseash
./enseash
```

### Résultat

```
$ ./enseash
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash % 
```

La compilation ne produit aucun avertissement. À cette étape, le programme se termine juste après le prompt : la lecture des commandes est l'objet de la question 2.
