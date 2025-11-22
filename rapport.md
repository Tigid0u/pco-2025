# Lab04 - Gestion de ressources partagées

Auteurs : Alberto de Sousa Lopes, Nolan Evard

## Introduction au problème

Nous devons implémenter une simulation de parcours entre deux trains avec une section de leur parcours qui est partagée.

Nous avons à disposition des fichiers qui implémentent déjà le suivi du tracer d'une locomotive avec sa gestion de vitesse et d'inertie lorsqu'on la stop.

Notre objectif est de faire en sorte que les locomotives aient un sens de priorité (laisser le passage) lorsqu'elles veulent passer dans une section du parcours qui est partagé. Cela demande d'implémenter des méthodes dans le fichier `sharedsection.h` comme `access()`, `leave()` et `release()`. Ces fonctions sont utilisés dans le fichier `locomotivebehaviour.cpp` pour implémenter la logique des locomotives. La logique des locomotives peut être implémenter par n'importe qui pour autant qu'ils aient le fichier `sharedsection.h`. Nous devons donc mettre en place un compteur d'erreur d'implémentation dans ce fichier afin d'aider le développeur à implémenter sa logique des locomotives. Ce compteur va vérifier qu'une locomotive ne sorte pas d'une section partagée (`leave()`) alors que cette locomotive n'est jamais rentré dans la section partagée (`access()`) en premier lieu. Une locomotive qui accède à une section partagée (`access()`) ne peut pas en sortir (`leave()`) avec une direction différente du point d'entrée et la deuxième locomotive ne peut pas en sortir à la place de la première. Nous devons aussi mettre un arrêt d'urgence capable d'arrêter toutes les locomotives et de ne pas leur permettre de se redémarrer.

Cette section partagée est une *resource partagée* et donc il faut la faire fonctionner concurentiellement parlant.

## Choix d'implémentation

### Classe `SharedSection`

C'est dans cette classe où l'on va gérer les accès à la ressource critique qui est le trançon partagé par les deux locomotives.

#### Attributs

- `PcoSemaphore mutex{1}`
    - Sert à protéger les resources critiques : free, isAlocoWaiting, waitingLocoDir, emergencyStop, cptErrors, accesssingLocoDir
    
- `PcoSemaphore sync{0}`
    - Sert à bloquer une locomotive qui essaie de rentrer dans la section partagée alors qu'une autre est déjà à l'intérieur
    
- `bool free`
    - Sert à indiquer si la section partagée est libre ou non
    
- `bool isAlocoWaiting`
    - Sert à savoir si une locomotive est en attente devant la section partagée et s'il faudra la `release()`
    
- `Direction waitingLocoDir`
    - La direction vers laquelle la locomotive en attente a pris. Servira à savoir s'il faudra `release()` la locomotive en attente, directement après le `leave()` de la locomotive parcourant la section partagée selon leur direction respective
    
- `bool emergency_stop = false`
    - Nous permet de savoir s'il faut arrêter toute les locomotives pour de bon
    
- `std::map<int, int> locoOrderALR`
    - Conteneur permettant de savoir si l'ordre des appels aux fonctions `access()`, `leave()` et `release()` a bien été respecté.
    
    - Schéma des valeurs a vérifier lors de l'entrée dans l'une des fonctions :
    
                          Access()->Leave()->Release()
            locoOrderALR =   0    ->   1   ->   2

- `int cptErrors`
    - Compteur d'erreurs réalisé par le développeur lors de l'usage des méthodes implémentées dans cette classe

- `std::map<int, Direction> accessingLocoDir`
    - Va être utilisé pour vérifier si la locomotive qui `leave()` va dans la même direction que lorsqu'elle a `access()`
    
#### Méthodes

Si un développeur souhaite implémenter le comportement des locomotives en utilisant nos méthodes, il devra faire en sorte de respecter un ordre d'appel sur les méthodes : `access()` --> `leave()` --> `release()`.

**access()**

Il y a des protections concurrentiels faites pour les ressources partagées : 

- cptErrors
- free
- isAlocoWaiting
- waitingLocoDir

Une locomotive ne peut avoir accès au trançon partagé que si elle est libre. Si elle est, alors nous avons exécution normal sinon, la locomotive est mise en attente jusqu'à l'appel d'un `leave()` de la part de l'autre locomotive; elle ne redémarrera pas tout de suite, ceci pour éviter les hauts de coeur aux passagers dans le cas où l'une des locomotives sort au même moment où l'autre rentre dans le trançon, ce qui évite de faire un arrêt et redémarrage de la locomotive en un temps très court.

Au niveau de la gestion des erreurs, on va vérifier que notre compteur d'ordre à bel et bien la bonne valeur, sinon cela signifie qu'on a pas appelé dans le bon ordre les méthodes d'accès à la section partagées (`access()`, `leave()` et `release()`).

**leave()**

Il y a des protections concurrentiels faites pour les ressources partagées : 

- cptErrors
- free
- isAlocoWaiting
- waitingLocoDir

La locomotive quitte le trançon et à trois possibilités :

1. Il n'y a pas de locomotive en attente et donc on va juste indiquer que le trançon est libre.

2. Une locomotive est en attente et **ne va pas** dans la même direction que la locomotive sortante. Dans ce cas, on va appeler la méthode `release()` tout de suite car nous n'avons pas besoin de laisser une marge de distance entre la locomotive sortante et la rentrante.

3. Une locomotive est en attente et **va** dans la même direction que la locomotive sortante. Dans ce cas, aucune action n'est réalisé, nous appelerons la méthode `release()` un peu plus loin dans le code principal pour laisser une marge de distance entre la locomotive entrante et la sortante.

Pour la gestion des erreurs, on va vérifier l'ordre d'appel des méthodes d'accès à la section partagée et en même temps vérifier que la locomotive qui part du trançon va dans la même direction que lorsqu'elle est rentrée dans le trançon.

**release()**

Il y a des protections concurrentiels faites pour les ressources partagées : 

- cptErrors
- isAlocoWaiting

Cette méthode permet de libérer une locomotive en attente et de reset notre conteneur qui nous permet de faire la gestion d'ordre si l'ordre a été respecté jusque là.

Pour les erreurs, on vérifie l'ordre lié aux appels des méthodes d'accès à la section partagée.

**stopAll()**

Il y a une protection concurrentiel faites pour une ressource partagée : 

- emergencyStop

Arrête toutes les locomotives qui essaieraient d'accéder à cette section partagée.

**nbErrors()**

Il y a une protection concurrentiel faites pour une ressource partagée : 

- cptErrors

Retourne le nombre d'erreurs faites lors de l'accès à la section partagée. Par exemple, si le développeur qui implémente la logique des locomotives appel `leave()` avant un `access()`, lorsqu'on appellera cette méthode, la valeur *1* sera retournée.

## Tests effectués

Les trois tests qui nous ont été donné, passent avec brio. Nous avons rajouté de nouveaux tests pour essayer de trouver des cas limites à nos implémentations. Puisque pas mal des tests vérifient si l'on utilise correctement les fonctions `access()`, `leave()` et `release()`, nous ferons référence respectivement à eux via ces acronymes : **A**, **L** et **R**. Des acronymes de directions seront aussi utilisé pour illustrer les sens des locomotives : **D1** et **D2**.

Tous les tests rajouté passent aussi avec brio, voici ce que nous testons en plus :

### TwoDifferentDirection_SerializesCorrectly

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R
    - loco2 : A(D2)-->L(D2)

- Test 2 locomotives de sens opposé qui arrivent à accéder l'un après l'autre à la section partagée correctement.

### SecondLoco_LeaveWrongDirection_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R
    - loco2 : A(D2)-->L(D1)

- Test qu'il y ait une erreur lorsque la 2ème locomotive fasse un `leave()` avec une direction différente de celle lors de l'`access()`

### LeaveWithoutAccess_IsError

- Ordre :
    - loco1 : L(D1)
    
- Test qu'il y ait une erreur lors de l'appel à `leave()` sans `access()` auparavant

### ReleaseWithoutLeave_IsError

- Ordre :
    - loco1 : A(D1)-->R

- Test qu'il y ait une erreur lorsqu'on oublie de mettre un `leave()` entre un `access()` et un `release()`

### ReleaseWithoutAccess_IsError

- Ordre :
    - loco1 : R

- Test qu'il y ait une erreur lorsqu'on fait un `release()` sans aucun appel auparavant

### ConsecutiveLeave_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->L(D1)

- Test qu'il y ait une erreur si 2 `leave()` consécutifs sont réalisés

### LeaveAfterRelease_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R-->L(D1)
    
- Test la cohérence du compteur d'ordre lorsqu'il a fait une boucle (A-->L-->R). Va tester qu'il y ait une erreur même après avoir fait une boucle entière sans soucis

### ConsecutiveRelease_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R-->R

- Test qu'il y ait une erreur si 2 `release()` consécutifs sont réalisés

## Tests sur simulateur

Nous avons fait des tests de cas limites via le simulateur. Ces tests ont bien été réalisé. 

Chaque tests ont été réalisé avec des vitesses de "7" pour chaque locomotive.

### Attente d'une seconde avant de redémarrer la locomotive en attente d'accéder à la section partagée

**Situation départ**

Une locomotive dans la section partagée et l'autre en attente d'y accéder.

**Action à faire**

Démarrer les deux locomotives en même temps.

**Résultat attendu**

La locomotive en attente, attends une seconde après que le release par la locomotive sortante ait été fait.

### Test d'inertie

**Situation départ**

On place deux locomotives à distance égale de leur entrée respective de la section partagée. Les directions des locomotives importe peu.

**Action à faire**

On les démarre en même temps.

**Résultat attendu**

L'une des locomotives s'arrête bien avant de passer son aiguillage.

### Deux locomotives à l'entrée de la section partagée avec directions opposées

**Situation départ**

On place deux locomotives devant l'entrée respective de la section partagée.

**Action à faire**

On les démarre en même temps.

**Résultat attendu**

L'une des locomotives s'arrête et l'autre continue. Donc pas deux locomotives dans la section partagées.


### Deux locomotives à l'entrée de la section partagée avec directions identique

**Situation départ**

On place deux locomotives devant l'entrée respective de la section partagée.

**Action à faire**

On les démarre en même temps.

**Résultat attendu**

L'une des locomotives s'arrête et l'autre continue. Donc pas deux locomotives dans la section partagées. La locomotive en attente n'est pas redémarré à la sortie physique de la section partagée de l'autre locomotive mais un peu plus tard pour laisser de la marge.

### Changement de sens

**Situation départ**

Pas de situation particulière pour ce test car le changement de sens doit se faire dans tous les cas.

**Action à faire**

Fixer dans la structure du tracé le nombre de tour "N" à faire avant le changement de sens et le contact sur lequel le changement doit être fait.

Démarrer les deux locomotives.

**Résultat attendu**

La locomotive fait bien "N" tours avant de changer de sens au contact spécifié dans la structure du tracé.

### Arrêt d'urgence classique

**Situation départ**

Pas de situation particulière mais les locomotives doivent être en fonction.

**Action à faire**

Presser le bouton d'arrêt d'urgence.

**Résultat attendu**

Toutes les locomotives s'arrêtent et il n'est pas possible de les redémarrer.

### Arrêt d'urgence cas limite

**Situation départ**

Une locomotive est proche de sortir de la section partagée.

L'autre est arrêtée en attente de pouvoir rentrer dans la section partagée.

Les deux locomotives sont à l'arrêt.

**Action à faire**

Démarrer les locomotives.

Presser le bouton d'arrêt d'urgence de tel sorte que l'inertie de la locomotive sortante release la locomotive bloquée.

**Résultat attendu**

La locomotive bloquée ne doit pas redémarrer.

L'autre locomotive s'arrête également.

Il n'est pas possible que les locomotives redémarrent.
