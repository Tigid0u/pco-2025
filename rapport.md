# Multiplication matricielle mulithreadée par moniteurs

Auteurs : Nolan Evard, Alberto de Sousa Lopes

## Introduction au problème

Il s'agit, dans ce laboratoire, de réaliser une multiplication matricielle en utilisant des threads et des moniteurs pour gérer la synchronisation entre les threads. Le but est d'optimiser la performance de la multiplication en exploitant le parallélisme offert par les threads tout en assurant la cohérence des données grâce aux moniteurs.

## Choix d'implémentation

### Répartition de la charge de travail entre les threads

Pour répartir la charge entre les threads il y a deux possibilités:

1. Toutes multiplication de deux matrices A et B constitue un job et est donc effectuée par un thread.
2. Le calcul de chaque bloc dans la matrice résultante C est un job et est donc effectué par un thread.

Nous avions dans un premier temps choisi la première option mais nous lancions nbBlocksPerRow jobs en parallèle et attendions que ces jobs soient terminés avant d'additionner les résultats dans la matrice C et de relancer de nouveau nbBlocksPerRow jobs. Cependant, cette approche ne permet pas de profiter pleinement du parallélisme.

Pour y remédier, il faudrait lancer tous les jobs en parallèle et avoir un vecteur de sémaphores pour chaque bloc de la matrice C. Chaque job calculerait son bloc et signalerait le sémaphore correspondant. Cependant le thread principal devrait attendre que tous les sémaphores soient signalés avant de continuer, ce qui complique l'implémentation et n'est finalement pas plus optimal que la deuxième approche.

Nous avons donc opté pour la deuxième approche, où chaque bloc de la matrice résultante C est calculé par un thread distinct. La tâche de chaque thread est donc plis conséquente qu'avec la première approche, mais on peut diminuer la charge de travail des threads en réduisant la taille des blocs.

### Différence d'arrangement des éléments dans les matrices

Les classes `SimpleMatrixMuliplier` et `Matrix` traite les index de la façon suivante: le premier index (`x`) est l'index de la colonne et le deuxième index (`y`) est l'index de la ligne. Dans notre implémentation, notamment lors de la décomposition des matrices en blocs, nous avons fait l'inverse. A la manière d'un tableau bidimensionnel, le premier index est l'index de la ligne et le deuxième index est l'index de la colonne.

Pour que le calcule soit correct, nous avons dû inverser les index lors de l'envoi des jobs au buffer. Ce n'est pas un problème en soi, mais il faut le faire sinon les calculs sont incorrects.

### Méthodes et attributs ajoutés dans `ThreadedMatrixMultiplier`

Nous avons ajouté les attributs suivants:

- `Buffer<T> buf`: buffer de jobs partagé entre les threads d'un même instance de `ThreadedMatrixMultiplier`.
- `std::vector<std::unique_ptr<PcoThread>> threads`: vecteur contenant les threads créés pour effectuer les calculs.

Nous avons ajouté les méthodes utilitaires suivantes:

#### `threadTask()`

C'est la tâche que chaque thread exécute. Elle consiste à récupérer un job dans le buffer, calculer le bloc correspondant de la matrice résultante C (selon la méthode numéro 2 listée au dessus), et répéter jusqu'à ce qu'il n'y ait plus de jobs.

#### `decomposeMatrix(...)`

Permet de décomposer une matrice en blocs de tailles `n/b`. Nécessaire pour la répartition des jobs.

#### `sumMatrices(...)`

Calcule la somme de deux matrices en ajoutant le résultat dans la matrice finale (celle qui va être ajoutée à la matrice C).

### Méthodes et attributs ajoutés dans `Buffer<T>`

Nous avons ajouté les attributs suivants:

- `std::queue<ComputeParameters<T>> jobs`: fifo contenant les jobs à effectuer.
- `Condition waitNotEmpty`: Condition pour bloquer les threads consommateurs lorsque le buffer est vide.
- `int nbWaiting`: Permet de garder le compte du nombre de threads en attente sur le buffer. Utile lors de la terminaison des threads pour relacher tous les threads bloqués.
- `bool stop`: Permet de signaler que la terminaison du buffer a été demandée.

Nous avons ajouté les méthodes suivantes:

#### `requestStop()`

Permet de demander l'arrêt du buffer, qui implique de relâcher tous les threads en attente et ce même sans qu'il ait de jobs à traiter.

### Attributs de `ComputeParameters<T>`

Nous avons les attributs suivants dans computeParameters:

- `std::vector<SquareMatrix<T> *> A`: Contient des pointeurs vers les blocs de la matrice A nécessaires pour le calcul du bloc courant de la matrice C.
- `std::vector<SquareMatrix<T> *> B`: Contient des pointeurs vers les blocs de la matrice B nécessaires pour le calcul du bloc courant de la matrice C.
- `SquareMatrix<T> *C`: Pointeur vers le bloc de la matrice C à calculer.
- `PcoSemaphore *computeSync`: Pointeur vers un sémaphore permettant de synchroniser la fin du calcul du bloc courant.
- `int blockSize`: Taille des blocs. Est passée dans `ComputeParameters` pour éviter de le passer en argument de la tâche des threads.

## Tests effectués

Nous avons effectués / ajoutés les tests suivants en réutilisant la classe de tests fournies initialement:

> **Note**: Les tests initialement présents ne seront pas mentionnés ici. Il est possible que certains d'entre eux ait été renommés pour mieux les différencier des des tests que nous avons rajoutés.

- **Test avec des blocs de taille plus petite avec 4 threads**: Nous avons réduit la taille des blocs de 100 à 50 en augmentant le nombre de blocs par ligne / colonne. Ceci a pour effet de réduire la charge de travail pour chaque job et permet un gain d'environ 10%.
- **Test simple avec 8 threads**: Nous avons modifié le nombre de threads pour effectuer les calculs à 8. On observe alors que le gain est plus élevé qu'avec 4 threads (~350%).
- **Test avec des blocs de taille plus petite avec 8 threads**: Comme pour le tests avec 4 threads, nous avons réduit la taille des blocs. Cependant avec plus de threads, cela semble avoir un impact "négatif" sur les performances. En effet le gain obtenu est plus faible qu'avec 8 threads sans modifier la taille des blocs (test précédent).
- **Test simple avec 12 threads**: Nous avons augmenté le nombre de threads à 12. Malgré le fait que l'un de nos ordinateurs dispose de 16 coeurs, on obtient un gain inférieur qu'avec 8 threads (~250%).
- **Tests avec 4 ré-entrances et 4 threads**: Nous avons modifié le nombre de threads qui appellent la fonction `mutliply` simultanément à 4. Ils partagent donc les 4 la même instances de `ThreadedMatrixMultiplier` et donc le même nombre de thread. On effectue donc 4 multiplication matricielles complète simultanément. Les gains ne sont donc pas significatifs et on observe même que les gains diminuent pour chaque ré-entrance.
- **Test avec une taille de matrice nulle**: Nous avons modifié la taille des matrices à 0. Comme il n'est pas possible (et pas utile) de calculer une multiplication matricielle avec des matrices de taille nulle, ce test doit produire une `InvalidArgumentException`.
- **Test avec un nombre de threads null**: Nous avons modifié le nombre de threads à 0. Ce tests doit également produire une `InvalidArgumentException`.
